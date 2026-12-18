# Dev301 campaign save admission and inventory restoration

## Campaign identity

The earlier host save fixture initialized the campaign catalog but reset its
position through the frontend validation path. Its save restored player,
inventory, objectives and script observers, but it had never selected the
map through CampaignManager. Adding the Vita archive-admission check made the
M09 baseline fail.

The fixture now advances the retail campaign owner to each authored Level
entry, verifies its original Start_Game request, backdrop selection and
autosave request, and transfers the bounded CampaignManager state exactly as
the Vita intermission does. Before post-load callbacks, it requires both the
save-state and current-level checks to accept the selected archive and reject
a different campaign archive.

M01 through M11 and M13 each passed a manual save and reload. The comparisons
matched the player identity and position, health, shield, selected weapon,
weapon inventory, objectives and ordered script observers. All 24 unloads
left zero spawners. M01 through M11 also passed the original mission-start
autosave request, write, archive admission and reload in isolated directories.
M13 correctly has no mission-start autosave.

## Missing carried weapon definitions

InventoryClass persists across campaign levels. A carried definition ID can
be absent or resolve to a non-weapon definition in the next definition
generation. WeaponBag returns null in that case. Inventory restoration then
dereferenced it while applying finite or infinite ammunition.

The ASan baseline reproduced the null dereference in
InventoryClass::Restore_Inventory. The owner now reports and skips only that
invalid entry, then restores remaining entries in their original order. The
probe combines an invalid entry, a valid carried weapon and both ammunition
paths. It passed two cycles after the fix without changing the real weapon's
count, ownership or rounds.

## M11 idle combat

One earlier M11 reload run lost its idle player after a successful state and
observer comparison. Five instrumented repeats found authored
Nod_RocketSoldier_2SF damage in three runs and a normal kill in one. The host
acceptance now distinguishes an observed later death from a missing restored
player. It still rejects disappearance without a preceding death.

Evidence is under build/dev301-ci in before, inventory-before,
inventory-final2, finalmanual, finalauto and finaldamage. The final host
binary SHA-256 is
425e0aaa246166076ce38891c423549734c6026d033c2d355f03a43500181633.
Twenty-eight focused campaign tests passed. These host tests do not establish
normal mission completion, physical save durability or physical Vita timing.

The canonical build passed 555 primary and 31 supplemental checks and all
697 ARM steps. Vita3K installed SELF
ff213067c923116721664fd54477f8a503bb357746d1665b60a6dc1db73446c2
without launch. VPK SHA-256 is
fe37184bad96ce19c8a1f372becad5a7b7506f270a1dbaac1c08f2d93f5d1931.
No physical Vita filesystem was accessed.
