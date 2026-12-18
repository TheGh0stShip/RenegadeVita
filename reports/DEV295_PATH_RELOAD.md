# Dev295 campaign path ownership and offline rounds

Dev294 completed both M03 cycles but retained 85,216 bytes across four
allocations on exit. LeakSanitizer traced the root allocation to
PathMgrClass::Load. The manager owns one reference as the solver moves
between its used and available lists. Action code borrows that solver and
returns it to the pool. A reference-counted remap on reload added a second
reference that no return path released.

The action now requests an ordinary pointer remap. This matches fresh path
requests and leaves the saved field, solver pool and path calculations
unchanged. The M03 replay and leak scan now exit zero.

The original MSK_Controller triggers the Practice soldier spawners.
Skirmish00 requires live soldier scripts. The harness also checks for them
when that controller is present on other maps. City omits that controller.
Both teams must retain a vehicle factory in the tested maps.

Host evidence lives under build/dev295-ci/<route>/evidence/host.log.
The ASan host executable SHA-256 was
e319bc1c2918c7c9d96c0362dfc4b57d829e76256af5e409bab147a1380c20c7.
Each route used its own working directory and user, cache and mods roots.
Leak detection ran outside the traced sandbox.

All 26 host routes exited zero with ASan and LeakSanitizer enabled.

- CAMPAIGN_RESUME covered M01 through M11 and M13 with 600 frames
  before saving and another 600 after reloading on each map. The loader
  restored the original player ID and position before respawn processing.
- PRACTICE_ROUND covered Skirmish00, Canyon, City, City_Flying, Complex,
  Field, Glacier_Flying, Hourglass, Islands, Mesa, Under, Volcano, Walls
  and Walls_Flying. Each ran two 600-frame cycles. All 28 cycles restarted
  once, checked the selected map and player, and found both vehicle factories.

Each restart reused its selected map. These checks do not establish a win
through combat, a handoff between distinct maps, normal campaign progression,
live TT interoperability or physical device acceptance.
