# Dev251 moving sound and camera listening

The Vita camera had discarded the original secondary listener. WWAudio
also tested a moving sound's old position before updating its attachment.
Once the grid culled the sound, an attached source could go silent while
its listener followed it.

## Engine changes

- CCameraClass restores the secondary listener for original WWAudio,
  reconciles the saved mode on load and releases only its own listener.
- SoundScene refreshes moving WW3D attachments and dirty bounds before
  collecting either listener. Overlap yields one voice per source. Use the
  nearer ear for priority and transform, including the initial buffer.
  The primary listener wins ties.
- Sound3D keeps a fallback for sources outside the dynamic update.
  Pausing or restoring effects cannot give a culled 3D or pseudo-3D source
  a new handle.

## Evidence on the host

With the original asset manager, the stock M01 X1C_AG_Missile animation
has 54 frames at 30 fps. The isolated test attaches a radius-one WWAudio
sound to bone 1 and follows it through 13 intervals including 595 ms and
4,170 ms. All five following trials produced 96 nonzero signed stereo
sample values before the change and 78,202 after. The distant control
stayed silent. See local build/dev250-ci/attachment/probe-140345.log
and probe-144506.log. This exercises real assets in isolation. It cannot
establish the actual in-game listening path or explain the dev197 freeze.

The original provider tests exercise three overlapping voices, 16 frames of
swapped positions, static and moving sources, pause and cleanup, camera mode
reload and listener ownership. The original failed 22 assertions. Updating
the collected list alone left two initial-buffer failures. Both retained
selftests passed with the final fix. Local build/dev251-ci/isolated holds
origin-140752.log, union-141316.log and final-141814.log.

## Candidate and limits

26 staging checks and 68 ASan/UBSan host probes passed. A filesystem timing
test first timed out under concurrent archive reads. It passed on an unchanged
rerun and the new canonical log records 582 passing checks. The integrated
host log is retained from dev211. No campaign was run.

697 ARM steps selected 685 inputs including 635 original units. The final
link retained 1,636 script factories, 38 initializers, 40,900 slots and
5,112 overrides. All 18 manifest hashes and 16 diagnostic payloads matched.
The seven-entry VPK installed into Vita3K with matching SELF. No launch or
physical deployment. See BUILD_STATE.json for hashes, local-builder/logs/
dev251-inputs.json for inputs and build/dev251-ci/canonical-143100.log for
the build. Vita3K backup and receipt are under build/vita3k-backups/
A3.5-dev251-setup-20261216T204143406411Z.

A3.1.4 remains the accepted M00 hardware baseline. See
[campaign evidence](campaign/M01_READINESS.md) for the archived M01 stall.
23 unresolved script items remain independent of these audio fixes.
