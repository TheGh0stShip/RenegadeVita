#pragma once

#include "matrix3d.h"
#include "vector3.h"

namespace RenegadeVitaRenderer {

// DX8TextureCategoryClass::Render does not draw camera-aligned and
// camera-oriented meshes (muzzle flares, pickup glows, rocket flares, cryo
// lights, ion cannon flares) with MeshClass's own transform. It replaces the
// rotation for every view: ALIGNED meshes face against the view direction,
// ORIENTED meshes face the camera position. MeshClass::Cast_Ray and the cached
// bounding box already assume this. Returns whether the mesh faces the camera.
// Material passes keep the authored transform, as Render_Material_Pass does.
template<class Geometry>
inline bool Resolve_Mesh_World_Transform(Geometry &model,
	const Matrix3D &mesh_transform, const Matrix3D &camera_transform, Matrix3D *world)
{
	Vector3 position;
	if (model.Get_Flag(Geometry::ALIGNED)) {
		Vector3 camera_z;
		camera_transform.Get_Z_Vector(&camera_z);
		mesh_transform.Get_Translation(&position);
		world->Obj_Look_At(position, position + camera_z, 0.0f);
		return true;
	}
	if (model.Get_Flag(Geometry::ORIENTED)) {
		Vector3 camera_position;
		camera_transform.Get_Translation(&camera_position);
		mesh_transform.Get_Translation(&position);
		world->Obj_Look_At(position, camera_position, 0.0f);
		return true;
	}
	*world = mesh_transform;
	return false;
}

} // namespace RenegadeVitaRenderer
