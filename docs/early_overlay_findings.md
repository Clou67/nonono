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

Names the strings mention that are **not** in our symbols yet (the matching code may still be
unnamed): `Camera_SetSlideFac`, `InitNPCMoby`, `StandardDeath`, `AbortSuck`, `walk_init2LegAnim`,
`M774_ShipChallengeDone`, `M177_QuadCount`/`M177_GlowQuadCount`.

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
