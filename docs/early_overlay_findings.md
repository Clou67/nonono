# Early RaC1 level overlay: findings

Source: an early build of RaC1's level 1 overlay (`LEVEL.elf`, text at 0x1E9380, stripped, no symbols).
It still has the debug asserts and prints that the retail build removed, and those strings are
the original developers' own names.

How the findings were produced:

1. Disassembled both overlays and split them into functions.
2. Matched early functions to ours by instruction-sequence similarity (1363 of 2518 mapped:
   `direct` = whole-function match >= 0.85, `call-prop` = reached through the call graph from a
   matched caller).
3. Extracted every string and the code that references it, then followed aligned instructions to map
   globals (`lui/lw` and `$gp` accesses). Our gp is 0x166C00.

Confidence tags: **certain** (string says it outright, or exact code match), **likely** (similarity
>= 0.85 plus consistent strings), **hint** (needs checking by eye before acting on it).

Scripts and raw tables are in /tmp/claude-0/sp/early (an.py, m.py, m2.py, full.py, prop.py,
find.py, vars.py, asserts.py).

## 1. Source files

The early build's file-name strings are in alphabetical (link) order, same as our carve order.

| Early file | Ours | Confidence |
|---|---|---|
| db_core.cpp | `debug.cpp`, the debug text queue (`DebugFontQueue`, 0x215280) | certain |
| debug.cpp | `debug.cpp`: `UpdateDebugSelections`, `DrawDebugMenu`, and the profiler timing recorders (`Prf.cpuIndex`, `Prf.gsIndex`), which are our `printf_stub2/3` at 0x218998/0x2189A0. Those two currently sit in the `draw.cpp` carve, so the debug.cpp/draw.cpp boundary may be wrong | likely, check the boundary |
| framebuf.cpp | `framebuf.cpp` (`wlog + hlog <= 17` assert is in the movie small-draw chain function) | likely |
| freeze.cpp | `freeze.cpp` (auto-save toggle with `!a1 \|\| !a2`) | likely |
| hero1.cpp | `hero.cpp`. Each level had its own copy of hero.cpp, so level 1 is `hero1.cpp` | certain |
| hud.cpp | `hud.cpp` | certain |
| init.cpp | `initlevel.cpp` + `initonce.cpp` are one file in the early build (`UnlockPurchasableItems` and the `VSYS_GADGET_COUNT` assert live in it) | likely |
| loaders.cpp | `loaders.cpp` (`Hud.header->bank_handle[n]`, `bank < USED_HUD_BANKS`) | certain |
| map.cpp | `map.cpp` | certain |
| mission.cpp | `mission.cpp` | certain |
| mobyfunc.cpp, mobyutil.cpp, npc.cpp, pause.cpp, vuchain.cpp | same names in ours | certain |
| save.cpp | `respawn.cpp`: the checkpoint save/restore code | certain |
| update/moby190.cpp and update/moby192.cpp | both early functions map to the same function of ours (0x2D7590), so check that our moby190 and moby192 carves are not mixed up | hint |
| memcard.h | header with an inline `idx>=0` assert used all over the code | certain |

## 2. Function names

| Ours | Original name / meaning | Evidence | Confidence |
|---|---|---|---|
| `InitCameras` 0x20EF58 | `Camera_init` | "Out of update cams: Camera_init()" | likely |
| `SaveCheckpointMobyVar` 0x29B0A0 | `RegisterSaveData` (save.cpp) | asserts "RegisterSaveData() - NULL pointer passed in / Size not supported / Out of slots. Increase MAX_SAVE_DATA", `pMoby>=MobyInstances`, `pMoby<MobyInstancePermEnd` | likely (sim 0.62, extra assert code) |
| `RestoreSavedMobyVars` 0x29B080 | `LoadData` | "LoadData() - Invalid continue point!", then calls RestoreMobyVarList | likely |
| `RestoreMobyVarList` 0x29AFC8 | name unknown, callee of LoadData | exact match | certain |
| `RegisterPreDraw` 0x21B198 | `RegisterPostDraw`? | assert says "no more post draw routines" | hint |
| FUN_002D4718 | `MB_CheckCollPill` | strings "MB_CheckCollPill: No collision data...", "Strange collision type" | likely |
| FUN_00305260 | suck state machine function with a `SUCKSTATE_DEATH` case | string | likely |
| FUN_002BCDB8 | bolt spawning with circular-parent check ("Circular parent list spawning bolts!!!") | string | likely |
| FUN_00302ED0 | "cleaned up moby:%d (oclass:%d)" | string | likely |
| FUN_00316EF8 | "No mobydriven cameras in this level" | string | likely |
| 0x2B5094 (unnamed) | DMAC bus error handler ("DMAC(15) - Bus Error", D1_CHCR/D1_TADR dump) | exact match | certain |
| `printf_stub2/3` 0x218998/0x2189A0 | the profiler timing recorders (CPU and GS timing slots, max 30). Retail replaced them with stubs | asserts `Prf.cpuIndex < PRF_MAX_TIMINGS`, `Prf.gsIndex[0] < PRF_MAX_TIMINGS` | likely |
| `DebugFontQueue` 0x215280 | stays as is; globals renamed below | asserts | certain |
| `MB_AllocAnimLayer` 0x263E08 | the original word is "blender" ("ran out of blenders.", "Too many light blenders!"). An anim layer was called a blender | strings | hint |
| `Hero_ResolveCollision` 0x233940 | confirmed behaviour: "Collision failsafe (attempt %d)", "Regressing hero's position failed, giving up" | strings | likely |
| `Hud_SetupBank`, `Hud_ClearBank`, `Hud_UploadBankIcons`, `HudHeap_Alloc` | confirmed by "Hud: re-linking hud art bank", "Hud: heap alloc failed", "Hud memory map" strings | strings | likely |

### 2b. Other names the strings give (weaker evidence)

Names that appear inside the debug strings but are **not** in our symbols, with the best place we
found for them:

| Name in strings | Early function | Best match in ours | Notes | Confidence |
|---|---|---|---|---|
| `StandardDeath` | 0x2437A0: "Moby tried to spawn bolts without calling StandardDeath" | `MB_DistributeBolts` 0x275988 (sim 0.83) | the warning fires inside the bolt distribution function; `StandardDeath` itself is a separate function that sets the flag it checks, not yet located | hint |
| `InitNPCMoby` | 0x245E88: "Moby oClass %d never called InitNPCMoby()" | `InfobotHint_Update` 0x27B028 (sim 0.81) | this is the NPC update path that checks the flag; `InitNPCMoby` is the NPC init function, not yet located. Our `InfobotHint_*` naming in npc.cpp may be too narrow | hint |
| `Sucking`, `Sucked`, `Blown`, `AbortSuck` | 0x2B5808, 0x2B5848, 0x2B5888, 0x2B58C8: four consecutive 16-instruction handlers that print "Tried to suck a NULL pointer / unsuckable moby type" | `FUN_003040B8`, `FUN_003040C0`, `FUN_003040C8` (takes moby, int, int, float), `FUN_003040D0`, the four 8-byte stubs right before `MB_Sucking` | position and signatures line up; the retail build compiled the asserts out, leaving empty stubs. The message prefixes are probably the function names | likely |
| `M186` | 0x28E518: "Hey, M186 init should be earlier!", "main loop squirm! should never get here!" | `UpdateMoby_186` 0x2D5C10 (0.86) | confirms our moby 186 update | likely |
| `M177_QuadCount`, `M177_GlowQuadCount` | 0x289AB0 | no match yet | moby 177 draws with quad/glow-quad counters that overflow-check | n/a |
| `M671` | 0x2A9B64: texture w/h tile count checks (max 8, 0 corrected to 1) | no match yet | moby 671 texture tiling | n/a |
| `Camera_SetSlideFac` | string exists at 0x1E4000 | none | no code in the early build references the string, so the print was probably dead code; the function still exists under that name (`fac` must be 0..1) | n/a |
| `walk_init2LegAnim` | string exists at 0x1E7090 | none | no direct code reference; the neighbouring `sizeof(w_2legData)` print is used by the walk state machine (`walk_UpdateStateMachine` 0x2B53E0), so the function is in walk.cpp | n/a |
| `M774_ShipChallengeDone` | string exists at 0x1E8590 | none | no direct code reference; it's a call into moby 774's code from another moby ("Moby 774 wasn't expecting a M774_ShipChallengeDone call") | n/a |

`ParsePermGsRam` is already in our symbols; its early-build function (0x224E68) did not match one
of ours above 0.6, so the address still needs confirming.

Already correct in our project: `Camera_InitBlenderPolarHero`, `Camera_CollPrimTest`,
`ParsePermGsRam`, `MB_Sucking`, `music_StopLoad`, `DrawMobyListProc`, `MobyInstances`,
`MobyInstancePermEnd`, `Hero`.

## 3. Variables

| Ours | Original name | Evidence |
|---|---|---|
| `DebugFontEntryCount` (0x15EFC4) | `PrintIndex` | `PrintIndex < PRINT_BUFFER_MAX` |
| `DebugFontTextCursor` (0x15EFC0) | `pPBuf` | `(int)(pPBuf-PrintBuffer) + strlen(s) + 1 < PRINT_BUFFER_SIZE` |
| `DebugFontText` (0x16A4C0) | `PrintBuffer` | same assert (2048 bytes) |
| `DebugFontEntries` (0x16ACC0) | print queue array, 16-byte entries (x, y, color, text); original name not shown | code |
| `HudState` (0x17E958) | `Hud` | `Hud.header->bank_handle[2]` |
| `MapPage` (0x184670) | `Map` | `Map.level` at +0x224, `Map.pUnpack`, `Map.pLoad` |
| `Hero` (0x13F350) | `Hero` (already right) | `Hero.pMoby` |
| `MobyInstances` / `MobyInstancePermEnd` | already right | save.cpp asserts |
| the moby group count global (early 0x157164, ours near 0x15FFF4) | `MobyGroupCnt` | `group < MobyGroupCnt` (ours has no symbol for it) |
| `gameMode` (0x15F5C4) | matches the early game mode global used in freeze/auto-save code | mapping |

## 4. Structs, fields and constants

Field names from the asserts (Hungarian `p` prefix = pointer):

- Hero: `pMoby`. Our `HeroState::moby` is the same field.
- Hud: `header` (pointer to a header with a `bank_handle[]` array).
- Map: `level` (+0x224, already `MapPageState::level` in ours), `pUnpack`, `pLoad`.
- Manipulator: `pManip->state` (ours has `state`).
- MobyInstance: `UID` (ours `uid`), `group`.
- Pause focus struct: `pFocus->focus` index and `pFocus->items[]`, each with a `type`; enum value `IT_GADGET`.
- Pause strings: `pItem`, `pDoll`.
- Walk: `pLD->anims[n]->anim` for `w_2legData`.
- Other names that appear: `GadgetOrder[]`, `MobyGroupCnt`, `MobyInstancePermEnd`.

Constants recovered from the compares:

| Name | Value |
|---|---|
| PRINT_BUFFER_MAX | 384 |
| PRINT_BUFFER_SIZE | 2048 |
| PRF_MAX_TIMINGS | 30 |
| USED_HUD_BANKS | 5 |
| OFFER_TEXT_LEN | 80 |
| TOTAL_GADGETS | 32 (hero1.cpp assert compares `< 32`; `GADGET_UNDEFINED` is the lower bound) |
| MAX_UID | 2047 (assert is `UID < MAX_UID`) |
| `wlog + hlog` limit | 17 |
| Map level limit | `Map.level` 0..18 |
| MAP_WORK_SIZE, MAX_IMOBYS, MAP_BLOCKS, MAP_BLOCK_SIZE, MAX_SAVE_DATA, VSYS_GADGET_COUNT, MIDI_PAGE | names only so far |

Gadget enum: the RaC2 prototype carries RaC1's original names (`GADGET_CORE_PACK`, `GADGET_SUCK_CANNON`, ...).
Our RaC1 gadget enum should be checked against that list.

## 5. Open items

- Only functions that reference a string (157) were looked at by hand; the other ~1200 mapped functions
  are mapped but not reviewed.
- Early functions with no match (about half): update code is largely different and the retail build
  removed a lot.
- Verify the `RegisterPreDraw` vs `RegisterPostDraw` naming and the moby190/moby192 overlap before renaming.
- Renaming functions needs the matching INCLUDE_ASM/header/symbol updates; not applied yet.

## Appendix: every early function that references a debug string

`how`: direct/call-prop = mapped (>= 0.85 or via a matched caller); cand = best candidate below the threshold, check by eye.

| early | ours | our name | how | strings |
|---|---|---|---|---|
| 0x1E9828 | ? | - | none | ['unloaded sound bank %#010x'] |
| 0x1E9CF0 | 0x20D0C8 | Camera_runSetupToNewCam__FP9UpdateCam | call-prop x2 1.00 | ['Illegal camera type getting initialized'] |
| 0x1EA030 | 0x20D410 | Camera_ActivationCheckPriority__FP9UpdateCamT0 | direct 0.88 | ['Camera with activation type cuboid with no cuboid link', 'Illegal camera type getting activated'] |
| 0x1EA260 | ? | - | none | ['Illegal camera type getting exited'] |
| 0x1EA2E8 | 0x20D620 | UpdateAllCameras__Fv | direct 0.89 | ['Illegal camera type trying to get updated'] |
| 0x1EAB88 | 0x20DED8 | Camera_BlendCamsPolQuat__FP9UpdateCamP19CamBlenderPolarQuat | direct 0.96 | ['* RAR Warning: Camera_InitBlenderPolarHero, origin and destination hav'] |
| 0x1EBA00 | 0x20EE80 | Camera_resetToFollow__Fv | direct 0.86 | ['* RAR Error * No follow cam: level probably needs to be rebuilt.  Try '] |
| 0x1EBB08 | 0x20EF58 | InitCameras | direct 0.85 | ['Out of update cams: Camera_init()'] |
| 0x1EC6A0 | 0x20FDB0 | Camera_CollPrimTest | direct 0.98 | ['Camera_CollPrimTest WARNING! - grid out of bounds! (RAR)'] |
| 0x1F1BB8 | 0x215280 | DebugFontQueue__FiiUiPc | call-prop x122 1.00 | ['(int)(pPBuf-PrintBuffer) + strlen(s) + 1 < PRINT_BUFFER_SIZE', 'PrintIndex < PRINT_BUFFER_MAX', 'db_core.cpp'] |
| 0x1F2060 | ? | - | none | ['assertion "%s" failed: file "%s", line %d'] |
| 0x1F2BD8 | 0x216198 | UpdateDebugSelections | direct 0.98 | ['%s%d\\%s%s', 'add_sample: %.2f %.2f %.2f', 'cdrom0:\\DATA\\LEVELS\\LEVEL'] |
| 0x1F3F28 | 0x2174E0 | DrawDebugMenu | direct 0.98 | ['%.02f', '%d = %d', '----'] |
| 0x1F5A50 | 0x218998 | printf_stub2 | call-prop x7 1.00 | ['Prf.cpuIndex < PRF_MAX_TIMINGS', 'debug.cpp'] |
| 0x1F5B08 | 0x2189A0 | printf_stub3 | call-prop x11 1.00 | ['Prf.gsIndex[0] < PRF_MAX_TIMINGS', 'debug.cpp'] |
| 0x1F6D90 | 0x21A1B8 | DefaultDraw__Fv | cand 0.81 | ['CAM POS:   (%.2f, %.2f, %.2f)', 'CAM ROT:   (%.2f, %.2f, %.2f)', 'HERO POS:  (%.2f, %.2f, %.2f)'] |
| 0x1F7A78 | 0x21AE98 | FontSet | direct 0.86 | ['effect tex out of range'] |
| 0x1F7C10 | 0x21AFE0 | RegisterMobyDraw__FPFP12MobyInstance_vP12MobyInstance | call-prop x21 1.00 | ['ack! no more moby draw routines'] |
| 0x1F7D70 | 0x21B198 | RegisterPreDraw__FPFP12MobyInstance_vP12MobyInstance | call-prop x7 1.00 | ['ack! no more post draw routines'] |
| 0x1FDF70 | 0x222FC0 | SetMovieDrawSmallVIFChain__Fiii | cand 0.84 | ['( wlog > 0) && (hlog > 0)', 'framebuf.cpp', 'wlog + hlog <= 17'] |
| 0x1FE630 | ? | - | none | ["Don't Save", 'Save', 'Save?'] |
| 0x1FE790 | ? | - | none | ['!a1 // !a2', 'Auto-save disabled', 'Auto-save enabled'] |
| 0x1FF3C0 | ? | - | none | ['Message id %d does not exist', 'Paradox: This message does not exist'] |
| 0x1FF938 | ? | - | none | ['Hero.pMoby', 'hero1.cpp'] |
| 0x2058D8 | 0x22ECA0 | Hero_UpdateWeaponReadyAnim__Fii | direct 0.95 | ['It seems like a tiresome chore to have to think of random text to type'] |
| 0x205C90 | 0x22F068 | Hero_UpdateFiringAnimLayer | direct 0.88 | ['It seems like a tiresome chore to have to think of random text to type'] |
| 0x2098E8 | 0x233940 | Hero_ResolveCollision | direct 0.90 | ['Collision failsafe (attempt %d).', "Regressing hero's position failed, giving up.\t Good luck."] |
| 0x20B1E8 | 0x235638 | Hero_SetBankTwistSway__Fv | direct 0.95 | ['For the land of the free.', "If anyone asks where i've gone you should tell them to piss of and min"] |
| 0x211AE0 | 0x23C710 | Hero_UpdateMovementState | cand 0.84 | ['<= W>'] |
| 0x2154A8 | 0x2405F8 | Hero_IdleCycleFiringTransition__Fv | direct 1.00 | ['It seems like a tiresome chore to have to think of random text to type'] |
| 0x21D418 | ? | - | none | ['gadgetid < TOTAL_GADGETS', 'gadgetid > GADGET_UNDEFINED', 'hero1.cpp'] |
| 0x21DDA8 | 0x24A530 | hud_InitBanks | direct 0.96 | ['hud moby pvars', 'hud mobys', 'hud.cpp'] |
| 0x21E0C0 | 0x24A848 | Hud_SetupBank__FiPv | cand 0.74 | ['Hud: WARNING! re-linking hud art bank %d without a prior unlink (Jason', 'bank < USED_HUD_BANKS', 'bank >= 0'] |
| 0x21E290 | 0x24A9A8 | Hud_ClearBank__Fi | cand 0.77 | ['bank < USED_HUD_BANKS', 'bank >= 0', 'hud.cpp'] |
| 0x21E490 | 0x24AB28 | Hud_UploadBankIcons | direct 0.86 | ['Hud: WARNING! Sending a bank to Zbuffer in GS and palettes will be lef'] |
| 0x21E638 | 0x24AC88 | HudHeap_Alloc__Fi | call-prop x2 1.00 | ['Hud memory map: ----------------------------------------', '%p  %6d  %s', 'Hud: heap alloc failed.  probably fatal.'] |
| 0x220218 | ? | - | none | ['hud.cpp', 'strlen(s) < OFFER_TEXT_LEN'] |
| 0x220960 | ? | - | none | ['%d/%d', '-empty-'] |
| 0x223298 | 0x251DA0 | UnlockPurchasableItems__Fv | direct 0.86 | ['WARNING: Bogus data in GadgetOrder[].  Fixing.'] |
| 0x223518 | ? | - | none | ['i < VSYS_GADGET_COUNT', 'init.cpp'] |
| 0x223E78 | 0x252E08 | DetachPointLight__Fi | direct 1.00 | ['screwed up point light on shrub', 'screwed up point light on tfrag', 'screwed up point light on tie'] |
| 0x224228 | 0x253648 | ParseParticleTexs__FPiiT0i | cand 0.76 | ['part class data overflow.', 'too many particle classes (%d > %d)'] |
| 0x224680 | ? | - | none | ['Hud.header->bank_handle[2] >= 0', 'Hud.header->bank_handle[3] >= 0', 'Hud.header->bank_handle[4] >= 0'] |
| 0x2249A8 | ? | - | none | ['Hud: decompressing bank %d', 'Hud: hud bank %d loaded (compressed)', 'bank < USED_HUD_BANKS'] |
| 0x224E68 | ? | - | none | ['bad stuff in ParsePermGsRam()', 'unrecognized object type in perm gs chunk'] |
| 0x2261E8 | 0x255958 | ResetLevelData__Fi | cand 0.78 | ['!!!! Too many directional lights !!!! - Lighting will look bogus as a ', '%d mobys skipped', 'ERROR: Out of remember slots, go find Gavin!!!'] |
| 0x2284A0 | 0x258128 | InitLevelFromWad__Fii | cand 0.79 | ['*** MEMORY MAP ***', '*** no occlusion ***', '*** occlusion out of date on mobys (%d / %d) ***'] |
| 0x22A290 | 0x259C3C | - | cand 0.66 | ['MINING: %6d / %3d:%02d = %4d (%d)', 'debug text'] |
| 0x22AB70 | 0x25A4C0 | map_LoadPlanetMap | cand 0.77 | ['Map: loading raw map', 'Map: map system initialized', 'Map: no map available'] |
| 0x22B318 | 0x25B1C0 | DrawMapFrame__Fv | cand 0.84 | ['No Map Available'] |
| 0x22C438 | 0x25C3E0 | Map_DecodeLayerRow__FPUciT0Ps | call-prop x2 1.00 | ['!odd', 'Bblock>=0', 'block<MAP_BLOCKS'] |
| 0x22D688 | 0x25DEB8 | map_SaveRevealMask__FPc | direct 0.94 | ['Map: mask-RLE compress FAILED.  Block-compressing instead.'] |
| 0x22DE08 | 0x25E630 | Map_GetIconLabel__FiPc | direct 0.88 | ['error'] |
| 0x22DF88 | ? | - | none | ['Level >= 0', 'index < MAX_IMOBYS', 'map.cpp'] |
| 0x22E450 | 0x25EC08 | map_stub__Fv | call-prop x3 1.00 | ['VERY BAD BUT POSSIBLY NOT FATAL ERROR: Attempt to use a map function b'] |
| 0x22E4A8 | 0x25F6A8 | memcard_Update__Fv | direct 0.92 | ['%s/%s', '/BASCUS-00000RATCHET', '/BASCUS-00000RATCHET/*'] |
| 0x2314C8 | ? | - | none | ['- %s'] |
| 0x231940 | ? | - | none | ['Map.level <= 18', 'Map.level >= 0', 'mission.cpp'] |
| 0x2322D8 | 0x263390 | CreateMoby__Fi | direct 1.00 | ["Tried to create moby and couldn't. Time: %d, oClass: %d"] |
| 0x232D40 | 0x263E08 | MB_AllocAnimLayer__FP12MobyInstancei | call-prop x4 1.00 | ['ran out of blenders.'] |
| 0x233310 | 0x264370 | AttachManipulator__FP12MobyInstanceiP11Manipulator | call-prop x3 1.00 | ['mobyfunc.cpp', 'pManip->state == 0'] |
| 0x2339F0 | 0x264A18 | ProcessMobyShadows__Fv | direct 1.00 | ['moby shadow'] |
| 0x233C08 | 0x264C30 | DrawMobysSetup__Fv | direct 1.00 | ['moby texs'] |
| 0x233D40 | 0x264D68 | DrawMobysCleanup__Fv | direct 1.00 | ['moby draw', 'moby skin'] |
| 0x233DF0 | 0x264E18 | DrawMobys__Fv | cand 0.70 | ['moby anim buffer overflow', 'vu chain overflow - mobys dropped'] |
| 0x23AF78 | 0x26C250 | MB_SpawnBoltsFromCrate | call-prop x7 1.00 | ['Remembered: %3d', '[%5d]', 'Class: %4d UID: %4d Bolts: %3d (%3d)'] |
| 0x23BF68 | 0x26D270 | CollMovingSphere | cand 0.84 | ['collRadius is set to zero in file %s, line %d', 'mobyutil.cpp'] |
| 0x23CD28 | 0x26E02C | - | cand 0.59 | ['group < MobyGroupCnt', 'mobyutil.cpp'] |
| 0x23CE00 | 0x26E090 | MB_SetGroupField__Fii | call-prop x5 1.00 | ['group < MobyGroupCnt', 'mobyutil.cpp'] |
| 0x23CEA8 | 0x26E150 | MB_GetFirstMobyInGroup | call-prop x6 1.00 | ['group < MobyGroupCnt', 'group >= 0', 'mobyutil.cpp'] |
| 0x23CFF0 | 0x26E238 | MB_GetNextMobyInGroup__FPP12MobyInstanceP12MobyInstanceii | call-prop x7 1.00 | ['mobyutil.cpp', 'pMoby->group < MobyGroupCnt'] |
| 0x2419D8 | 0x2D4718 | FUN_002d4718 | call-prop x3 1.00 | ['MB_CheckCollPill - Strange collision type %d', 'MB_CheckCollPill: No collision data for this moby... aborting'] |
| 0x2437A0 | 0x275988 | MB_DistributeBolts__FP12MobyInstanceiiUii | cand 0.83 | ['Scale: %d', 'Scale: 5', 'Spawned %3d'] |
| 0x245660 | ? | - | none | ['Starting track'] |
| 0x245B18 | 0x27AB80 | music_LoadFile__FPvii | direct 0.86 | ['****Load file failed to start!****', 'Tried to load to misaligned buffer'] |
| 0x245BD0 | ? | - | none | ['Read failed retrying'] |
| 0x245DCC | 0x27AE14 | - | cand 0.83 | ['Music start failed'] |
| 0x245E88 | 0x27B028 | InfobotHint_Update__FP12MobyInstanceP11InfobotHint | cand 0.81 | ['WARNING: Moby oClass %d never called InitNPCMoby()', 'npc.cpp'] |
| 0x246250 | 0x27B480 | InfobotHint_InitInstance__FP12MobyInstanceP11InfobotHint | direct 0.87 | ['WARNING: Moby %d (class %d) is an NPC with no script.', "WARNING: Moby %d (class %d) thinks it's an IMoby and it's not."] |
| 0x246350 | ? | - | none | ['npc.cpp'] |
| 0x248384 | ? | - | none | ['<33!4'] |
| 0x249610 | 0x27EB08 | UpdatePart_006 | direct 1.00 | ['<33!4'] |
| 0x24C910 | 0x281748 | SpawnPart_019__FP4Vec4T0 | direct 1.00 | ['<33!4'] |
| 0x24CA14 | 0x28184C | - | direct 1.00 | ['<33!4'] |
| 0x24D3E4 | 0x28220C | - | cand 0.78 | ['<33!4'] |
| 0x24E100 | 0x282E60 | UpdatePart_027__FP12PartInstance | direct 1.00 | ['<33!4'] |
| 0x24EE6C | ? | - | none | ['<33!4'] |
| 0x254B30 | 0x289CB8 | - | direct 1.00 | ['<33!4'] |
| 0x256EB0 | ? | - | none | ['***cheats enabled***', '<33!4'] |
| 0x2576B0 | ? | - | none | ['pItem', 'pause.cpp'] |
| 0x257A8C | ? | - | none | ['Map.pUnpack + 2048 < Map.pLoad', 'Warning switched reverb types, could cause pop!', 'len <= MAP_WORK_SIZE'] |
| 0x2584A8 | 0x2903D0 | - | cand 0.83 | ['arg == MIDI_PAGE', 'pause.cpp'] |
| 0x258574 | ? | - | none | ['arg == MIDI_PAGE', 'pause.cpp'] |
| 0x258C3C | 0x291350 | MenuButton_Draw | cand 0.73 | ['<33!4'] |
| 0x2595B0 | ? | - | none | ['Bolts', 'L=Gold'] |
| 0x2597C8 | 0x292B60 | ItemInfo_DrawCost | direct 0.89 | ['%d,%03d', '%d,%03d/'] |
| 0x2599A0 | ? | - | none | ['%s %s', '(null)', 'default'] |
| 0x259F00 | ? | - | none | ['%s %s'] |
| 0x25B550 | ? | - | none | ['pDoll', 'pause.cpp'] |
| 0x25B6A0 | ? | - | none | ['pDoll', 'pause.cpp'] |
| 0x25B740 | ? | - | none | ['pDoll', 'pause.cpp'] |
| 0x25BA28 | ? | - | none | ['% SELECT', '@ CANCEL'] |
| 0x25BDB0 | ? | - | none | ['pause.cpp', 'pause: fatal error loading sequence'] |
| 0x25C608 | ? | - | none | ['Hero has no moby -RAR'] |
| 0x25C768 | ? | - | none | ['internal remember error: oclass mismatch (%d vs %d)'] |
| 0x25C8B0 | ? | - | none | ['LoadData() - Invalid continue point!'] |
| 0x25C910 | ? | - | none | ['((int)data)-((int)pMoby)< (int)sizeof(MobyInstance)', 'RegisterSaveData() - NULL pointer passed in.', 'RegisterSaveData() - Out of slots. Increase MAX_SAVE_DATA.'] |
| 0x25E490 | 0x2A94E8 | DmaTieTextures__Fv | direct 1.00 | ['shrub texture overflow'] |
| 0x25E6D8 | 0x29CD40 | DrawShrub__Fv | direct 1.00 | ['shrub draw', 'shrub texs'] |
| 0x25E788 | 0x29CDF0 | ShrubProc | direct 1.00 | ['<33!4'] |
| 0x262370 | 0x29F4A0 | SetupSkyGifPaging__Fv | direct 1.00 | ['sky texs'] |
| 0x264298 | ? | - | none | ['Level %d has %d free SRAM'] |
| 0x264550 | 0x2A1618 | sound_PlayMobySound__FiiP12MobyInstance | call-prop x54 0.92 | ['Cannot play a moby sound from a moby without a moby class!', 'Cannot play a moby sound without a moby!', 'Moby class %d has no sounds!'] |
| 0x264678 | 0x2A16C0 | sound_MobyPlayByClass__FiiP12MobyInstancei | call-prop x2 1.00 | ['Moby class %d has no sounds!', 'Tried to play sound %d out of %d for moby class %d'] |
| 0x264908 | 0x2A1A90 | sound_SetReverb__Fiiiii | call-prop x3 1.00 | ['Warning switched reverb owners, could cause pop!', 'Warning switched reverb types, could cause pop!'] |
| 0x264E50 | 0x2A7608 | Stash_InitOnce__Fv | direct 0.96 | ['bind errr'] |
| 0x2651A0 | ? | - | none | ['%p  %6d  %s', 'Stash memory map: ----------------------------------------', 'free space: %d'] |
| 0x2653C0 | 0x2A7B48 | DmaTfragTextures__Fv | direct 1.00 | ['tfrag texture overflow'] |
| 0x2655A8 | 0x2A7D30 | DrawTfrag__Fv | direct 1.00 | ['tfrag draw', 'tfrag texs'] |
| 0x266D60 | 0x2A94E8 | DmaTieTextures__Fv | direct 1.00 | ['tie texture overflow'] |
| 0x266FE8 | 0x2A9770 | DrawTie__Fv | direct 1.00 | ['tie draw', 'tie texs'] |
| 0x2670B0 | 0x2A9838 | DrawTiesEx | direct 1.00 | ['tie draw', 'tie texs'] |
| 0x2692D8 | 0x2ABA68 | UpdateGameplay | cand 0.59 | ['camera update', 'hero update', 'moby update'] |
| 0x269EE8 | 0x2ACA80 | UpdateInLevelMovie | cand 0.74 | ['camera update', 'hero update', 'moby update'] |
| 0x26A4A0 | 0x2AD0C0 | StartMovie | direct 0.85 | ['mpeg memory alloc error'] |
| 0x26B058 | ? | - | none | [] |
| 0x26B098 | ? | - | none | ['Play Speech HELLO', 'Play Speech HURRY', 'Play Speech REALBEAUTY'] |
| 0x26B408 | ? | - | none | ['Queue Speech HELLO', 'Queue Speech REALBEAUTY'] |
| 0x26C2B8 | 0x2B03B8 | vendor_PreUpdate__Fv | cand 0.75 | ['hero update', 'moby update', 'part update'] |
| 0x26D650 | 0x2B1BB0 | Vendor_FormatBolts__FPci | direct 1.00 | ['%d,%03d'] |
| 0x26FDF8 | 0x2B4638 | VU1_sendChain__Fv | direct 1.00 | ['vu1 chain overflow'] |
| 0x26FF08 | 0x2B4748 | VU1_syncChain__Fi | call-prop x4 1.00 | ['vu1 syncChain sit-and-spin timeout.'] |
| 0x2708D4 | 0x2B5094 | - | direct 1.00 | ['D1_CHCR=%X D1_TADR=%X', 'DMAC(15) - Bus Error', "Why doesn't this work?"] |
| 0x270950 | ? | - | none | ['!(cmd & 0xfc00ffff)', 'cmd & 0x2000000', 'vuchain.cpp'] |
| 0x270C88 | 0x2B53E0 | walk_UpdateStateMachine__FfffP12MobyInstanceP10w_2legDataUi | direct 1.00 | ['jumpdist = %f'] |
| 0x2752E8 | ? | - | none | ['wibu_ee: RPC collision!', 'wibu_ee: sceSifCallRpc returned 0x%x'] |
| 0x2757D4 | 0x2B9EAC | - | direct 0.96 | ['Tried to use moby UID %d class %d as a switch AND spawn bolts'] |
| 0x276030 | ? | - | none | ['*Warning: Cam too close to hero (x,y), hero may be "pushed")', '*Warning: Hero or camera too close to zero-space (moby1007.cpp) -RAR'] |
| 0x278558 | 0x2BCDB8 | FUN_002bcdb8 | direct 0.87 | ['Circular parent list spawning bolts!!!'] |
| 0x285C50 | 0x2C9E00 | UpdateMoby_167 | direct 0.99 | ['9Ab+>'] |
| 0x289AB0 | ? | - | none | ['?M177_QuadCount overflow %d', 'M177_GlowQuadCount overflow %d'] |
| 0x28E518 | 0x2D5C10 | UpdateMoby_186 | direct 0.86 | ['Hey, M186 init should be earlier!', 'main loop squirm! should never get here!'] |
| 0x28FD88 | 0x2D7590 | FUN_002d7590 | direct 0.89 | ['math error dist = %f, maxDist = %f; bombing out of %s line %d', 'update/moby190.cpp'] |
| 0x2908E8 | 0x2D7590 | FUN_002d7590 | direct 0.89 | ['math error dist = %f, maxDist = %f; bombing out of %s line %d', 'update/moby192.cpp'] |
| 0x292790 | 0x2DAF10 | FUN_002daf10 | cand 0.81 | ["Tried to spawn ammo for %s but couldn't find an ammo moby."] |
| 0x296AC8 | ? | - | none | ['? n)'] |
| 0x297BA4 | 0x2E0C64 | - | cand 0.85 | ['Tried to use moby UID %d class %d as a switch AND spawn bolts'] |
| 0x299DD8 | ? | - | none | ['Tried to use moby UID %d class %d as a switch AND spawn bolts', 'mouse already completed', 'no start house! killing mouse'] |
| 0x29D3C0 | 0x2E6BF0 | UpdateMoby_459 | direct 0.92 | ['?Moby class %d maya instance %d needs a rocketPath! Moby deleted'] |
| 0x2A709C | 0x2F495C | - | direct 1.00 | ['WARNING moby class %d instance %d has no path!'] |
| 0x2A78B8 | 0x2F5168 | FUN_002f5168 | direct 0.93 | ['WARNING moby class %d instance %d has no path!'] |
| 0x2A9B64 | ? | - | none | ['M671 Warning: texture h count (%f) is greater than max texture tile co', 'M671 Warning: texture w count (%f) is greater than max texture tile co', 'M671 texture h count = 0.0, correcting to 1.0'] |
| 0x2AA1B8 | 0x2F6328 | UpdateMoby_679 | direct 1.00 | [] |
| 0x2AB5F4 | 0x2F7724 | - | cand 0.77 | ['?WARNING moby class %d instance %d has no path!', 'Tried to use moby UID %d class %d as a switch AND spawn bolts', 'j = %d, numVisibleTargets = %d, INCONSISTENCY!!!'] |
| 0x2AC97C | 0x2F9080 | UpdateMoby_701 | direct 0.86 | ['Tried to use moby UID %d class %d as a switch AND spawn bolts'] |
| 0x2AD6E0 | 0x2F9D80 | UpdateMoby_709 | cand 0.82 | ['Tried to use moby UID %d class %d as a switch AND spawn bolts'] |
| 0x2AE444 | 0x2FAD64 | - | cand 0.85 | ['?Playing mpeg %d', 'Tried to use moby UID %d class %d as a switch AND spawn bolts'] |
| 0x2AECC0 | 0x2FB5B0 | UpdateMoby_737 | direct 0.97 | ['cutscene moby class %d maya instance %d: cutsceneCameraInitPos INVALID'] |
| 0x2AF258 | 0x2FBF7C | - | cand 0.76 | ['Playing mpeg %d'] |
| 0x2B0E9C | ? | - | none | ['Big Turret Guy', 'Mystery 774', 'Water Pump Worker'] |
| 0x2B1BC4 | ? | - | none | ['WARNING: continue with bad segment'] |
| 0x2B339C | 0x301C00 | FUN_00301c00 | direct 0.99 | ['It seems like a tiresome chore to have to think of random text to type'] |
| 0x2B4648 | 0x302ED0 | FUN_00302ed0 | direct 1.00 | ['cleaned up moby:%d (oclass:%d)'] |
| 0x2B5808 | ? | - | none | ['Sucking: Tried to suck a NULL pointer!', 'Sucking: Tried to suck unsuckable moby type %d'] |
| 0x2B5848 | ? | - | none | ['Sucked: Tried to suck a NULL pointer!', 'Sucked: Tried to suck unsuckable moby type %d'] |
| 0x2B5888 | ? | - | none | ['Blown: Tried to blow a NULL pointer!', 'Blown: Tried to blow unsuckable moby type %d'] |
| 0x2B58C8 | ? | - | none | ['AbortSuck: Tried to abort sucking a NULL pointer!', 'AbortSuck: Tried to abort sucking an unsuckable moby type %d'] |
| 0x2B5978 | 0x304168 | MB_Sucking | direct 1.00 | ['MB_Sucking: Tried to suck a NULL pointer!'] |
| 0x2B60E8 | 0x305260 | FUN_00305260 | direct 0.99 | ['SUCKSTATE_DEATH: should not be called any more!'] |
| 0x2B8844 | ? | - | none | ['@^ enter ship'] |
| 0x2BA600 | 0x30A6D0 | UpdateMoby_1290 | cand 0.81 | ['Already got pilot helmet... deleting.', 'Get Pilot Hat!', 'Moby 1290 %d has no segment switch!'] |
| 0x2C1FA8 | 0x316EF8 | FUN_00316ef8 | direct 0.92 | ['No mobydriven cameras in this level'] |
| 0x2C42F0 | 0x31A668 | initAll__Fiii | direct 0.95 | ["Can't Open movie"] |
| 0x2C4680 | 0x31AA20 | ErrMessage__FPc | direct 1.00 | ['[ Error ] %s'] |
| 0x2C5180 | 0x31B498 | videoCallback__FP7sceMpegP13sceMpegCbDataPv | direct 1.00 | ['pts buffer overflow'] |
| 0x2C5AE0 | 0x31BE18 | viBufAddDMA__FP5ViBuf | direct 1.00 | ['DMA ADD not active'] |
| 0x2C6A30 | 0x31CD70 | decBs0__FP8VideoDec | direct 0.97 | ['decode thread: aborted', 'sceMpegGetPicture() decode error'] |
