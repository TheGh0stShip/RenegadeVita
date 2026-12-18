# Dev299 WWAudio buffer lifetime and campaign Restart

## WWAudio cache ownership

The original cache acquired its buffer reference and duplicated the name in
the entry assignment operator. DynamicVector uses that operator again to grow
a bucket or shift entries after removing a sound. The old copies had no
destructor. A release could leave both the source data and name allocated
even when the cache reported zero bytes.

The cache now takes one reference and copies the name at insertion. Vector
growth and movement transfer the existing entry. The original eviction and
flush paths still free active entries. A failed insertion leaves the caller's
reference untouched. The cache layout, thresholds and mixer are unchanged.

The host probe puts 21 synthetic WAVE names in one hash bucket, looks up
each twice, retains the last sound, asks for the other 20 to be released
and checks the surviving reference after a flush. The baseline failed the
eviction check and LeakSanitizer reported 22,768 bytes in 90 allocations.
Both fixed cycles passed with exactly one external reference after flush.
See build/dev299-ci/{before,after}-cache-growth.log. The collision pattern
is deliberate. It does not quantify a leak rate or frame change on hardware.

## Campaign Restart

CAMPAIGN_RESTART loads each level through the split loader and marks the
player for deletion at frame 60. It checks the original Combat notification,
invokes the death handler and selects Restart in the original popup. After
the deferred restart, the test requires the same map, one player, a bound
living soldier, active Combat and rendering through frame 120.

The initial M05 trial stalled in the diagnostic. Continue_Game waits for
1,500 ms of audio service while the frame-stepped host clock stands still.
Restart tests use the elapsed host clock. The Vita already uses monotonic
time. Each of M01 through M11 and M13 passed twice before the audio change.
Input, natural combat deaths, restored saves, objective progression and
mission endings are distinct cases.

All 24 restarts passed again on the final ASan and LeakSanitizer binary
78b8ad51fd17eefd0e4758c7b2d83b5625d98c5337b460426beea5b49ca03a4f.
See build/dev299-ci/final/<mission>/evidence/host.log. Eleven WWAudio
self-tests and 23 focused checks passed. The ARM package passed 697 steps
and 586 canonical checks using the retained dev211 host validation log.
Vita3K verified the installed SELF without launch. No physical deployment.
