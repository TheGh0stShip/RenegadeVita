# M02 mixed glass and solid materials · dev358

**Dev359 correction.** The 216 overlap samples below used the standalone
PWR_RND_DOOR model. The original M02 and M10 scene lists identify
PWR_GLASS_DOOR as the placed door with two animated panels. The earlier
fixture supports the face-order finding only. See the
[placed panel comparison](M02_PLACED_PANELS.md) for the actual movers.

## Finding

The [dev286 mover change](../DEV286_CAMPAIGN_LOADING.md) delayed the
whole door. Its own glass still drew before its metal frame. The
original MeshModelClass sets SORT for blended pass-zero triangles
without alpha testing or a static sort level. The original DX8 path
then orders triangles using mean camera-space Z. Both the direct Vita
mesh loop and the cached mesh stream used source order within the door.

The loader selected one pass, per-face shaders, SORT and level zero for
the rotating power-plant door and the open lift. WW3D sorting was on.
Dev358 sends this class of rigid meshes through the original WW3D depth
sorter and uses its source face indices to fetch geometry, shader,
material and UVs. Each view computes its own order. These draws bypass
the file-order static stream via the existing opaque queue flush and
transform restoration. Skins, projected passes, static sort levels,
single-shader meshes and multiple passes retain their paths.

## Evidence

- The Steam PWR_RND_DOOR model has 36 glass faces followed by 110
  solid faces. The glass blends without depth writes. At 45 and 225
  degrees, an orthographic grid spaced 0.05 model units apart found
  108 rays per direction hitting glass in front of metal. File order
  erased the glass contribution at all 216 sample points. The actual
  face permutations returned by the new helper preserved it at all 216.
  The two original-engine M02 cycles returned identical permutations.
  This measures overlap and depth only. No material color, texture
  sampling, perspective projection or displayed pixels were tested.
- PWR_PRSNL_LIFT has 26 faces, including six blended faces with two
  facing up, two down and two on the bevel. The tested directions did
  not establish the same overlap failure. Recheck the platform in
  motion from both landings. The 116-face OBL#CAT has one shader,
  so [dev287](../DEV287_STATIC_ALPHA.md) still owns its late draw.
  Physical visibility remains open for all three objects.
- The sanitizer fixture covers reversed view and model transforms,
  stable ties and an out-of-range index alongside 4,000 depth cases.
  The 31 focused checks include stock data and queue behavior. Managed
  evidence is in dev358-face-213926 and dev358-campaign-213732. The
  latter completed 12 fresh saves, 12 reloads and 24 sequences of 600
  frames with matching observer counts and vitals. No sanitizer error
  was recorded. These routes do not establish campaign completion.

## Cost and next comparison

The two views changed the door from two contiguous shader runs to 61
and 59. The lift changed from three to seven. Runs are a measure of
state fragmentation. Hardware draw counts, memory and timing are open.
A separate host exercise grouped solid triangles first, preserving
order within each group. That reduced these models to two shader runs
at 12 horizontal angles each. It remains experimental because changing
the original centroid order can change coverage where surfaces cross.
At 24 further angles per model, with elevations of 0.20 radians for
the door and 0.55 for the platform, the grouped and sorted orders
agreed on whether glass or grating contributed at all 26,366 door and
155 lift overlaps. File order disagreed at 7,834 door samples and
zero lift samples. This simplified coverage calculation ignores
texture alpha, color, scene geometry and perspective. Local counts
are in `build/dev358-ci/tilt.log`. The lift needs a scene-level check.
Check depth comparison, depth writes, color masks and real blend state
before adopting any reordering. Compare frame percentiles and the
glass, lift, catwalk, decals and overlapping particles on Vita.
