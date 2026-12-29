# String -> xref -> function map (regenerated)

Source: `analysis/tools/refscan` (CFG constant propagation over the R5900 decoder) + ELF printable strings. Included: immediate address-forming ops (`Addiu/Ori/...`) and resolved memory effective addresses (`Lb/Lw/Sw/...`) whose target starts a printable C string. Register-ALU constant results alone are excluded because `lui` high-half values (e.g. `0x1f0000`) are not complete pointers.

Output table: `notes/strings_xrefs.csv` (`str_addr,string,func_addr,func_name,ref_pc`).

Regenerate with: `python3 kinetica-decomp/scripts/gen_string_xrefs.py` (optionally pass a saved refs TSV).

## Coverage summary

- 1311 string xref rows
- 1117 unique string addresses
- 234 unique referencing functions
- section split: .data=6, .rodata=623, .sdata=682
- limitation: references reached only through data pointer tables / loaded pointers are not included; the scanner resolves direct address formation and copies through known register constants.

## Top functions by string reference count

| func | name | refs | sample strings |
|---|---|---:|---|
| `001075f0` | FUN_001075f0 | 230 | MemCard_Required; Race_Time1String; Race_Time2String; Race_Time3String |
| `0010291c` | FUN_0010291c | 163 | /Projects/Dynamo/Templates/Bikes/%d; CamTemplFullScreen ; MassForCollisions; InAirCorrectionFactor |
| `00129a80` | FUN_00129a80 | 102 | /Projects/Dynamo/Settings; %s/LevelSettings; Level %d Template; %s/LevelSettings/---- |
| `00104a3c` | FUN_00104a3c | 59 | /Projects/Dynamo/Templates/Cameras/Demo_%d; /Projects/Dynamo/Templates/Cameras/%d; Collision Detection; AboveCamDistance |
| `0010a30c` | FUN_0010a30c | 56 | HUD_ReplayHasRestarted; HUD_RestartSeason; HUD_RestartSeries; HUD_StartCountdown |
| `00113a84` | FUN_00113a84 | 25 | FLwheel; MAT_shadow%d; SND_BOOST_LOOP; SND_NOBOOST |
| `00106de4` | FUN_00106de4 | 24 | Default; Metal1; /Projects/Dynamo/Templates/SheetFX/%d_%s; /Projects/Dynamo/Templates/SheetFX/%d |
| `00174118` | FUN_00174118 | 23 | /System/Resource/Sheet%d; surface materials; numTotalLeafPrims; numTotalPropMats |
| `00131f24` | FUN_00131f24 | 22 | /Projects/Dynamo; /Projects/Dynamo/Cameras; /Projects/Dynamo/Templates; SCR_DBCam |
| `0010227c` | FUN_0010227c | 20 | /Projects/Dynamo/Templates/AIBikes/%d; Drafting Max Dist; Drafting Min Dist; Drafting Min Time To Target |
| `00185800` | FUN_00185800 | 19 | /System/Performance; /System/Performance/Toggle_Profiler; /System/Performance/Profile_PC0; /System/Performance/Profile_PC1 |
| `00132544` | FUN_00132544 | 17 | hardBoundary; NotDriveable; NoScrapeSlow; NoJumpBoost |
| `001c5078` | FUN_001c5078 | 17 |                 0000000000000000Inf; 0000000000000000Inf |
| `00100e98` | FUN_00100e98 | 15 | /Projects/Dynamo/----; /Projects/Dynamo/Problem wpt %.2f %.2f %.2f; /Projects/Dynamo/Num problem wpts %d; Radius |
| `001ab770` | FUN_001ab770 | 15 | sceGsSyncPath: DMA Ch.1 does not terminate\r\n; 	<D1_CHCR=%08x:; D1_TADR=%08x:; D1_MADR=%08x: |
| `001065fc` | FUN_001065fc | 14 | /Projects/Dynamo/Templates/LevelSettings/%d; Number Of Bikes 1P; Number Of Bikes 2P; Number Of Laps 1P |
| `00106110` | FUN_00106110 | 12 | %s/.PROCESS; Daytona Type;  Behind Offset2;  Behind Value2 |
| `0010637c` | FUN_0010637c | 12 | Start Daytona Duration; Start Daytona First Bike; Start Daytona Last Bike; Start Daytona Bikes Affected |
| `001326ac` | FUN_001326ac | 12 | /Projects/Dynamo; /Projects/Dynamo/Toggle_DebugHUD; Show Bike Drafting Cones; AI Pause Physics |
| `00124cc8` | FUN_00124cc8 | 10 | %02d:%02d.%02d; Reverse; High; Inactive |
| `00150728` | FUN_00150728 | 10 | Cannot open '%s'(sceCdSearchFile)\n; Cannot open '%s'(sceOpen)\n; sceLseek() fails (%s): %d\n; sceLseek() fails (%s)\n |
| `0010afec` | FUN_0010afec | 9 | MemCard_CardStatus; MemCard_Unformat; MemCard_FileStatus; /BASCUS-97132KINETICA/BASCUS-97132KINETICA |
| `001418a4` | FUN_001418a4 | 9 | Fog_NumberOfPlanes; Fog_AlphaDivisor; Fog_Far; Fog_FarDec |
| `0011d238` | FUN_0011d238 | 8 | /Projects/Dynamo/Cameras/Camera1; /Projects/Dynamo/Cameras/Camera2; Explicit Camera Template; %s/---- |
| `0017b534` | FUN_0017b534 | 8 | SoundEmitter; SoundEmitterR; SoundEmitterX; /System/Sound |
| `00105d84` | FUN_00105d84 | 7 | /Projects/Dynamo/Templates/Contenders/%d; AI Bike Template; Bike Template; Bike Skin |
| `001302ec` | FUN_001302ec | 7 | WAD/level_%02d.WAD; Loading; WAD/bikes.WAD; WAD/hud_2ph.WAD |
| `00132974` | FUN_00132974 | 7 | /System/Sound/Tracks; /System/Sound/Start Music; /System/Sound/Start Movie; /System/Sound |
| `0013fdc8` | FUN_0013fdc8 | 7 |         ; UNPACK;  [i]; [-s] |
| `00184b5c` | FUN_00184b5c | 7 | Virtual File System 0.4;  File System 0.4; File System 0.4; stem 0.4 |
| `00104944` | FUN_00104944 | 6 | /Projects/Dynamo/Templates/Cameras/Demo_%d; /Projects/Dynamo/Templates/Cameras/%d; DCTemplate%d; DCam_%d.txt |
| `00144e48` | FUN_00144e48 | 6 | The_Viewport; The_Viewport2 |
| `0017d8e4` | FUN_0017d8e4 | 6 | /System/Sound/Toggle_Handles; /System/Sound; Free SRAM; Largest block |
| `00120f14` | FUN_00120f14 | 5 | /Projects/Dynamo/DemoModeIcon; %s/----; DemoX; DemoY |
| `00122e00` | FUN_00122e00 | 5 | The_Viewport; The_Viewport2; path1; goReplayMode |
| `001ae608` | FUN_001ae608 | 5 | Libcdvd bind err CdSearchFile\n; ee call cmd search %s\n; search name %s\n; search size %d\n |
| `001aeb30` | FUN_001aeb30 | 5 | call CdReadChain cmd 0\n; call CdReadChain cmd 1\n; sceSifWriteBackDCache addr= 0x%08x size= %d\n; call CdReadChain cmd 2\n |
| `0012aed0` | FUN_0012aed0 | 4 | \movies\winsea%02d.pss; \movies\SoundMax.pss; \movies\SM01.pss; \movies\intro.pss |
| `0012fe84` | FUN_0012fe84 | 4 | Title; Unlock; BestOfSeries; Shell |
| `00140784` | FUN_00140784 | 4 | \n-----------------------------------------------------------------\n; \n--- VIF listing from address 0x8%x (%d qwc) -----------------\n\n; INCORRECT QWC VALUE\n; %8x:\n |

## Library self-identifying string signatures

### libdma

- `001ab770` FUN_001ab770: sceGsSyncPath: DMA Ch.1 does not terminate\r\n; sceGsSyncPath: DMA Ch.2 does not terminate\r\n; sceGsSyncPath: GIF does not terminate\r\n; sceGsSyncPath: VIF1 does not terminate\r\n (+1 more)
- `001ac0c0` FUN_001ac0c0: libdma: sync timeout\n
- `001ac198` FUN_001ac198: libdma: sync timeout\n
- `001ac280` FUN_001ac280: libdma: sync timeout\n
- `001ac368` FUN_001ac368: libdma: sync timeout\n
- `001ac430` FUN_001ac430: libdma: sync timeout\n
- `001ac520` FUN_001ac520: libdma: sync timeout\n
- `001ac6e8` FUN_001ac6e8: libdma: sync timeout\n

### libgraph / GIF / GS

- `001aad98` FUN_001aad98: sceGsDefDispEnv:Not support displaymode for %d!!\n
- `001ab2f8` FUN_001ab2f8: sceGsPutDrawEnv: DMA Ch.2 does not terminate\r\n
- `001ab770` FUN_001ab770: GIF_STAT=%08x>\r\n; sceGsSyncPath: DMA Ch.1 does not terminate\r\n; sceGsSyncPath: DMA Ch.2 does not terminate\r\n; sceGsSyncPath: GIF does not terminate\r\n (+2 more)

### 989snd

- `001a8160` FUN_001a8160: 989snd.c
- `001a8678` FUN_001a8678: 989snd.c: RPC collision!\n; snd_BankLoad: Load already in progress!\n
- `001a87a8` FUN_001a87a8: snd_BankLoad_CB: Load already in progress!\n
- `001a8888` FUN_001a8888: 989snd.c: RPC collision!\n; snd_BankLoadByLoc: CD BUSY!\n; snd_BankLoadByLoc: Load already in progress!\n
- `001a89b8` FUN_001a89b8: 989snd.c: RPC collision!\n; snd_BankLoadByLoc: CD BUSY!\n; snd_BankLoadByLoc: Load already in progress!\n
- `001a8af0` FUN_001a8af0: 989snd.c: RPC collision!\n; snd_BankLoad: Load already in progress!\n
- `001a8c20` FUN_001a8c20: snd_BankLoad_CB: Load already in progress!\n
- `001a8d00` FUN_001a8d00: 989snd.c: RPC collision!\n; snd_BankLoadByLoc: CD BUSY!\n; snd_BankLoadByLoc: Load already in progress!\n
- `001a8e30` FUN_001a8e30: 989snd.c: RPC collision!\n; snd_BankLoadByLoc: CD BUSY!\n; snd_BankLoadByLoc: Load already in progress!\n
- `001a9958` FUN_001a9958: 989snd.c: RPC collision!\n
- `001a9ae8` FUN_001a9ae8: 989snd.c: RPC collision!\n; snd_SendIOPCommandNoWait: BUFFER %d FULL(%d)! Sound stalled waiting for IOP comands to finish!\n; snd_SendIOPCommandNoWait: continueing (%d).\n
- `001a9da0` FUN_001a9da0: 989snd.c: RPC collision!\n

### libpad

- `001ac858` FUN_001ac858: libpad: sceSifSetDma faild\n
- `001ac988` FUN_001ac988: [libpad.a = %d.%d, padman.irx = %d.%d]\n; libpad: Module version mismatch 
- `001acbe8` FUN_001acbe8: libpad: buffer addr is not 64 byte align. %08x\n; libpad: pad port is already open [%d][%d]\n

### libcdvd

- `001ae058` FUN_001ae058: sceCdCbfunc= %d sceCdCbfunc_num= %d\n
- `001ae4c0` FUN_001ae4c0: Libcdvd bind err PowerOffCB\n
- `001ae608` FUN_001ae608: Libcdvd bind err CdSearchFile\n
- `001ae8f8` FUN_001ae8f8: Libcdvd bind err N CMD\n
- `001af7a0` FUN_001af7a0: Libcdvd bind err S cmd\n
- `001af910` FUN_001af910: Libcdvd bind err %d CD_Init %d\n
- `001afbf8` FUN_001afbf8: Libcdvd bind err CdDiskReady\n
- `001b04c8` FUN_001b04c8: Libcdvd bind err N cmd\n
- `001b08b0` FUN_001b08b0: sceCdStRead BLK Read Ended\n; sceCdStRead BLK Read cur_size= %d read_size= %d req_size= %d err 0x%x\n; sceCdStRead call read size= %d mode= %d\n

### libmc

- `001b0c70` FUN_001b0c70: bind error libmc \n; libmc: too old release of mcman.irx\n; libmc: too old release of mcserv.irx\n

### libmpeg / ipu

- `001b39a8` FUN_001b39a8: [MPEG ERROR]%s\n

## Notes / provenance

- Replaces the earlier `strings_xrefs.csv` generated with a low-16-bit matching heuristic; that heuristic produced false positives (e.g. `0x10001c` was mapped to `0x1efc00` although the code computes `0x1ffc00`).
- `0x1ede24` / `0x1fb0e0` style references point inside larger data/string blocks (e.g. `2140` inside `PsIIlibkernl2140`); the CSV records the exact referenced address and the NUL-terminated bytes from there.
- Function mapping uses `notes/symbols.csv`, including the extra function starts recovered from the recomp analyser that the Ghidra export missed.
- The `Library self-identifying string signatures` table lists functions whose strings identify a linked PS2 library. Game code that only mentions an SDK function in an error/debug message remains game code (see `notes/002-sdk-boundaries.md`).
