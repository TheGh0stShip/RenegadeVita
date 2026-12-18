# Dev298 original level teardown and Practice rotation

The City to Skirmish00 diagnostic counted 19 spawners after final unload.
They borrowed old level definitions until the next load. A failed load
could leave SpawnManager inspecting invalid definitions. Combat now releases
the spawners after game object destruction and before definition teardown.

The host and Vita use the same archive swap callback after Core_Shutdown.
The host test expires the original round timer and exercises Skirmish00 to
City, City to Skirmish00 and same-map restart twice each. All six transitions
detached the old body, kept the player active and attached the new body.
The script counts matched the destination and all six final unloads were
empty. All 12 campaign save/reload pairs passed with 24 empty unloads.

ASan and LeakSanitizer logs are under build/dev298-ci, in before,
rotation1, rotation2, reload and each mission's evidence/host.log.
These offline runs do not establish live TT rotation, physical Vita memory
use or full campaign completion.
