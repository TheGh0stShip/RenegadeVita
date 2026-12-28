# Campaign autosave chain

## December 28, 2026

[Dev462](../DEV462_NATIVE_AUTOSAVE.md) changes how the native port
finishes a save. The original campaign still requests the save and
the original engine serializes it. The M02 to M03 tests started from
a late M02 save on PSTV. Handheld testing remains open.

The following October source audit describes the original sequence.
The native write and presentation notes include the December changes.

## Timeline: Level directive to autosave.sav

| # | What happens | Owner (file:line) |
| --- | --- | --- |
| 1 | Mission success. The intermission calls `CampaignManager::Continue`. The Score step suspends Combat and calls `End_Game`. Combat is suspended, not inactive, so the Vita menu-loop early return does not fire. `End_Game` stores the live star's inventory (`cGod::Store_Inventory`, which also stores encyclopedia discoveries), then runs `cGod::Reset` and sets God to UNINITIALIZED. | a31_vita_runtime.cpp:6383; gameinitmgr.cpp:306,340,453 |
| 2 | Movie step, then Level step (no-op `End_Game`), `Select_Backdrop`, campaign mark, `Start_Game` latch, then `Request_Autosave()` unless the map is M13. | campaign.cpp:406-427 |
| 3 | The intermission sees the latch with `campaign_level_start`. It writes the CampaignManager chunk to RAM (State = the Level index), sets `campaign_handoff_completed`, and the session ends. The static `AutosaveRequested` flag and `cGod::LevelStartInventory` stay in process memory. | a31_vita_runtime.cpp:4465-4481 |
| 4 | Next session: `Initialize_SP` (so `Remember_Inventory` is true), CampaignManager chunk loaded and checked against the archive, `EncyclopediaMgr::Restore_Data`, then level load. | a31_vita_runtime.cpp:4941-4985, 5117 |
| 5 | Load finalization calls `cGod::Think` directly. UNINITIALIZED moves to SINGLE_INIT. `Create_Commando` then runs `cGod::Restore_Inventory` (weapons, ammo, health, shield, discoveries). The start script is attached and God moves to SINGLE_RUNNING. | a31_vita_runtime.cpp:5667; god.cpp:184-192, 400-404 |
| 6 | **First gameplay simulation frame**: `CombatManager::Think`, then `Process_Autosave_Request`. The gate `Can_Save_Current_State` (SINGLE_RUNNING) is true, the flag is cleared, and `Save_Game("save\\autosave.sav")` runs. Upstream comments this "after one run through main loop", so the timing matches. | a31_gameplay_boundary.cpp:797,820; combatgmode.cpp:1659-1677 |

The first eligible Combat Think can run while the loading picture is
still on screen. A suspended mode, an ineligible player or a pending save
leaves the request queued. Once eligible, the engine snapshots the live
state on the game thread. The device writer can then finish the file
while the next frames run.

An in-session **Restart** bypasses normal session teardown.
[Dev465](../DEV465_NATIVE_DISPLAY.md) clears a deferred request before
the original restart replaces the world. A write that already owns
its snapshot can finish. A normal level transition still passes the
request to the next mission.

## Atomic writer

`_TheWritingFileFactory` is `RenegadeRootedFileFactoryClass` (a31_vita_runtime.cpp:4657).
The bare name `save\autosave.sav` maps to `ux0:data/renegade/user/save/autosave.sav`
(renegade_paths.cpp:296-326). A write-only open stages the data in memory and
writes `autosave.sav.pending`. On close, `Renegade_Replace_File` moves the old
file aside and renames the new one into place, so a failed write leaves the
previous autosave intact (renegade_file_factory.cpp:110-160, 366-383).
A failed subsystem aborts the save. The native
[game mode](../../staging/commando/combatgmode.cpp) polls the same
writer used by quicksaves. Only a completed replacement confirms a
successful autosave. The five-second menu wait can expire while the
worker is still running. Retain ownership in that case and wait for
the terminal result. Autosaves never rotate the two quicksave slots.

[Dev464](../DEV464_AUTOSAVE_WARNING.md) queues a warning for the first
presented gameplay frame with active Combat and no open dialog.
The message window must accept the line before the game clears the
request. A newer successful autosave, restart or teardown also cancels
it. The original window applies its usual line limits. Scripted help
keeps its own HUD field. In dev462 the debug display had no active
instance on PSTV and the message never reached it.

## An interrupted overwrite

When the primary file is missing, startup can restore the earlier file
to its original name. When both files remain, [dev463](../DEV463_SAVE_RECOVERY.md)
keeps the primary in place. An older copy that passes the engine's
integrity check moves to a free manual slot. An unresolved pair blocks
another overwrite. An explicit player deletion still removes the slot
and its companions.

## What the autosave contains

- The full level dynamic state. This includes the star soldier with the inventory carried
  over from step 5, plus any weapons the start script grants on creation.
- The `CHUNKID_GOD` chunk, holding State = SINGLE_RUNNING (the only state the Vita accepts on load).
- The `CHUNKID_CAMPAIGN` chunk, holding State = this Level's flow index, and BackdropIndex.
- Difficulty (combat.cpp:904), discoveries, conversations, map, and audio.
- `cGod::LevelStartInventory` is **not** saved. This matches upstream.

## Loading the autosave from the Load menu

The Load menu sends the bare name `autosave.sav`. The latch prefixes `save\`
(a4_frontend_lifecycle_boundary.cpp:375). The resolver reads the `.lsd` map from the
header and picks `Mxx.mix`. A new session loads the save, and CampaignManager State is
restored from the save. Then `Loaded_Save_State_Matches_Archive` requires the flow entry
at State to be `Level <that archive>`, or the load is rejected and cleaned up
(a31_vita_runtime.cpp:5406; campaign.cpp:204). The star comes from the save with
its carried inventory. God is SINGLE_RUNNING, so it creates no second commando. On
success, `Continue` advances State+1, which is the Score step, and the chain resumes.

`dlgloadspgame.cpp:604` calls `cGod::Reset_Inventory()` after the load request,
as upstream does (upstream dlgloadspgame.cpp:581). A death **Restart** after
loading an autosave therefore restarts the mission without the carried
weapons. A Restart in a campaign-handoff session keeps them. This is original
behaviour, so it was left unchanged.

## Defect fixed

**An unconsumed autosave request leaked into later sessions.**
`A31_Interactive_Run_Simulation_Frame` returns early on MENU_TOGGLE before
`CombatManager::Think` and `Process_Autosave_Request` (a31_gameplay_boundary.cpp:740).
A power resume can also open EVA before the first Think. If the player opened
the pause menu on the first frame of a handoff level and chose Load or Quit,
the request outlived the session. It then overwrote `autosave.sav` on the first
frame of the next unrelated world: a loaded manual save, or a new campaign's M13.

Fix (Vita code only, no upstream or patch change): at the end of
`A31_Vita_Run_Interactive_Runtime`, a pending request is cleared and logged
(`A4 campaign: cleared unconsumed autosave request at session end`) unless
the session ended with `campaign_handoff_completed`. That is the only
legitimate crossing. The existing handoff-failure and load-failure clears remain.

## Coverage still needed

The dev461 PSTV run recorded the M03 write after M02. The original
cinematic save round trip also passed under host sanitizers. Check
the remaining transitions, play through the next mission from a
cold-loaded autosave and compare the state with the previous mission.
Repeat on the handheld and verify warning visibility on both displays.
