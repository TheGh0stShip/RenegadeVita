#pragma once

// Checks of what the immediate mesh boundary is asked to draw, using the
// original MeshClass, scenes, culling and WW3D::Flush.

// "order", "facing" or "static-lights" with generated meshes. No retail data.
bool Check_Mesh_Draw_Contract(const char *name);

// Render the loaded campaign scene from walkable positions and compare which
// blended surfaces survive with the original renderer's sorted order. Prints
// one line per affected mesh. views limits the sampled path sectors. With a
// target, the camera looks at every placed mesh of that name from its nearest
// path sectors instead. Commas separate several targets.
void Report_Campaign_Draw_Order(const char *map, unsigned views, const char *target = NULL);
// A31_HOST_LIGHT_MAP_ALPHA=1: the blended and cut-out faces of every light
// mapped model of a loaded map, and those that the alpha of their textures
// leaves invisible.
void Report_Light_Map_Alpha(const char *map);
// Trigger every authored surface effect on real ground and every explosion
// definition, and print what each submits within reach of its position.
void Report_Campaign_Effects(const char *map);
// A31_HOST_SHADOWS=1: what projected shadows a loaded map casts and receives;
// 3 also ends the level with rendered shadows on.
void Report_Campaign_Shadows(const char *map);
// A31_HOST_SHADOW_WATCH="MODE SCENERY [1]" in a piloted mission: the two shadow
// options, and one line per frame that sums up every projected pass. Two builds
// that print the same lines draw the same shadows.
void Watch_Campaign_Shadows(const char *options, unsigned frame);
// A31_HOST_LODS=file: meshes, triangles, skins and skinned vertices per level of
// detail for each model name in the file.
void Report_LOD_Census(const char *names);
