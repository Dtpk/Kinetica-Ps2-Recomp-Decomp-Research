<div align="center">
<img width="100%" alt="Kinetica" src="https://github.com/user-attachments/assets/772e227f-1b40-4b96-8c88-4c87fbbb7d99" />


<p align="center
<img width="800" height="450" alt="matrixrain-118-of-2886-functions" src="https://github.com/user-attachments/assets/cd05670b-3fe5-4e30-9791-01dd691e6b85" />
  </p>

  
</div>

The Kinetica recomp is playable but the decomp is far from completion and may not ever be finished but hopefully what ever I find helps out.

This is a very early project I may not ever finish when it comes to doing the decompile portion but it might help someone out. I am using a mix of tools to do this task. 

I first of all used another github project "ps2-native-recomp" found here "https://github.com/exoteric33/ps2-native-recomp"

This is to make a recomp of the dvd iso for "Kinetica" from my personal Ps2 back up.
You will need to provide your own .iso and place it in the dvd folder. This isn't optimized but on my rig with a i7 12gb ram 6600 gpu I can do 4k fine remap controls and it is set up in a portable manner so might be better to rebuild for your system if you
run into issues.

The reason why I went out of my way for the recomp is so that it can be used to verify functions and act as a "orcale" if it isn't a verified function checked after multiple passes the llm will check again.
But yes this is using a llm and a mix of human auditing its a far stretch that I will finish this unlike the small psp game I worked on this is multiple times larger then a 5mb or so game making it more and 
more complex.

I may not have files up right away as this is in active development. But I think it has high hopes the recomp should be up sometime this week and a progress count for the functions figured out as I get them.

Please don't expect much for a decomp but please have fun with the recomp and be sure to thank the devs over at "ps2-native-recomp" if you enjoy it they did all the hard work for that.

The recomp features controller support and key remapping for keyboard users graphics up-scaling and 2 different renderers.

"118 functions of 2886 functions figured out"

## Decomp notes

- `CHECKLIST.md` tracks subsystem progress and the current resume point.
- `notes/` holds the evidence, session logs, `symbols.csv`, and per-function notes (`notes/functions/`).
- `src/` and `include/` contain the decompiled C++ that has been oracle-verified.
- `tests/` and `scripts/run_verify.sh` compare that C++ against the generated recomp units.
- The source-only recomp fork is on the `recomp` branch of this repository. Build it with your own disc image as described in that branch's `README.md` / `KINETICA.md`, then run `bash scripts/run_verify.sh` from the decomp checkout with the recomp tree at `../tools/ps2-native-recomp`.

Some screen shots of the recomp....

<div align="center">
<img width="85%"  alt="image" src="https://github.com/user-attachments/assets/80ed7d53-4f5f-4994-9f84-4e1d655da7c3" />
</div>


This was one of my first Ps2 games and I really like the game but it always been stuck to emulators and would love to see it make its way to other platforms with mod support and multiplayer.

<div align="center">
<img width="48%" alt="image" src="https://github.com/user-attachments/assets/a35934e9-f152-4be5-8f3c-06ed2661c543" />
<img width="48%" alt="image" src="https://github.com/user-attachments/assets/a52359c5-26af-40b5-a692-a93d03aedbfb" />

</div>
