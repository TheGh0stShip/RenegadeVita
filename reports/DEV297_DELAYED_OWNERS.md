# Dev297 delayed TT vehicle owners

The offline engine fixture reproduced a vehicle update arriving before the
soldier it names. The baseline accepted the vehicle state but later allowed
a teammate to take the owner's empty vehicle. The initial lookup returned
null and no subsequent callback filled in the owner.

Each vehicle now retains unresolved positive owner IDs for the TT ownership
rule and timed purchase lock. The existing creation and deletion callbacks
resolve or cancel those references. A newer owner supersedes its predecessor.
The original timer continues while waiting, and delayed entry uses the
original occupant method so it consumes the lock normally. No change to
packet layout, ordinary campaign ownership or server logic.

The original engine fixture exercises the rare importer, delayed creation
notification and entry decision directly. The purchase lock test calls
the same helper used by the creation importer. It does not demonstrate
live packet delivery. Two cycles passed delayed ownership, reassignment,
deletion before ID reuse, remaining lock time, expiry, replacement and
combined delayed owner/driver entry. Ten focused tests passed, including
the pinned vehicle vectors and delayed seat cases. Purchase, Skirmish00
restart and M09 reload probes passed with ASan and LeakSanitizer.

Logs are under build/dev297-ci/{before,combined,purchase,practice,mission}/evidence.
The combined host executable SHA-256 was
1155f36525a9b73c73cd97ec82547e9755a9af0d05b513c37d844182bcde43c8.
Physical Vita and live TT behavior remain unverified.
