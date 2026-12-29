#!/usr/bin/env bash
# Build and run oracle comparison tests against generated static-recomp units.
# Each tests/verify_*.cpp declares its generated units via a line:
#   // @units: 0030 0000
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
DECOMP="$ROOT/kinetica-decomp"
RECOMP="$ROOT/tools/ps2-native-recomp"
TMP="${TMPDIR:-/tmp/opencode}/kinetica-verify"
mkdir -p "$TMP/obj"
python3 "$DECOMP/scripts/gen_verify_support.py" >/dev/null
CXX=clang++-19
CXXFLAGS=(-std=gnu++20 -O2 -Wall -Wextra
  -I "$RECOMP/runtime/include" -I "$RECOMP/generated/kinetica"
  -I "$DECOMP/include" -I "$DECOMP/tests")
compile_obj() {
  local src="$1" obj="$2"
  if [ ! -f "$obj" ] || [ "$src" -nt "$obj" ] || [ "$DECOMP/tests/ps2_verify.hpp" -nt "$obj" ] || [ "$DECOMP/tests/generated_case_map.hpp" -nt "$obj" ]; then
    "$CXX" "${CXXFLAGS[@]}" -c "$src" -o "$obj"
  fi
}
# Common stubs and weak generated-unit stubs.
compile_obj "$DECOMP/tests/ps2_verify.cpp" "$TMP/obj/ps2_verify.o"
compile_obj "$DECOMP/tests/gen_unit_stubs.cpp" "$TMP/obj/gen_unit_stubs.o"
# Decompiled sources are small; compile fresh each run so edits are always picked up.
DECOMP_OBJS=()
for src in "$DECOMP"/src/*.cpp; do
  obj="$TMP/obj/decomp_$(basename "${src%.cpp}").o"
  "$CXX" "${CXXFLAGS[@]}" -c "$src" -o "$obj"
  DECOMP_OBJS+=("$obj")
done

TESTS=("$@")
if [ ${#TESTS[@]} -eq 0 ]; then
  mapfile -t TESTS < <(printf '%s\n' "$DECOMP"/tests/verify_*.cpp)
fi

status=0
for test_src in "${TESTS[@]}"; do
  base="$(basename "${test_src%.cpp}")"
  units="$(sed -n 's|^// @units: ||p' "$test_src" | head -1)"
  impls="$(sed -n 's|^// @unit-impl: ||p' "$test_src" | head -1)"
  unit_objs=()
  for uid in $units; do
    src="$RECOMP/generated/kinetica/unit_${uid}.cpp"
    case " $impls " in
      *" $uid "*)
        # Rename only the generated entry definition so calls made by the
        # generated body to unit_XXXX(...) can be routed through a test-local
        # dispatcher (used to stub same-unit boundaries).
        gen_src="$TMP/unit_${uid}_impl.cpp"
        python3 - "$src" "$gen_src" "$uid" <<'PY'
import os
import sys
src, dst, uid = sys.argv[1:4]
text = open(src).read()
old = f"void unit_{uid}(Cpu &c, std::uint32_t entry, std::uint32_t depth) {{"
new = f"void unit_{uid}_impl(Cpu &c, std::uint32_t entry, std::uint32_t depth) {{"
if text.count(old) != 1:
    raise SystemExit(f"cannot find unique unit_{uid} entry definition")
out = text.replace(old, new, 1)
if not (os.path.exists(dst) and open(dst).read() == out):
    open(dst, "w").write(out)
PY
        src="$gen_src"
        obj="$TMP/obj/unit_${uid}_impl.o"
        ;;
      *)
        obj="$TMP/obj/unit_${uid}.o"
        ;;
    esac
    compile_obj "$src" "$obj"
    unit_objs+=("$obj")
  done
  test_obj="$TMP/obj/${base}.o"
  "$CXX" "${CXXFLAGS[@]}" -c "$test_src" -o "$test_obj"
  "$CXX" "${CXXFLAGS[@]}" "$test_obj" "$TMP/obj/ps2_verify.o" "$TMP/obj/gen_unit_stubs.o" \
    "${DECOMP_OBJS[@]}" "${unit_objs[@]}" -o "$TMP/$base"
  echo "== $base =="
  "$TMP/$base" || status=1
done
exit "$status"
