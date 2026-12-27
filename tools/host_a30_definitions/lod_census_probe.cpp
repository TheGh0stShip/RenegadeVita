#include "mesh_draw_probe.h"

#include "assetmgr.h"
#include "hlod.h"
#include "mesh.h"
#include "meshmdl.h"

#include <cstdio>
#include <string>

// What each level of detail of the named models draws. The rule that joins two
// levels (HLodClass::Settle_Min_LOD) is judged from these numbers.
void Report_LOD_Census(const char *names)
{
	FILE *file = std::fopen(names, "r");
	if (file == NULL) return;
	char name[128];
	unsigned models = 0U;
	while (std::fscanf(file, "%127s", name) == 1) {
		RenderObjClass *object = WW3DAssetManager::Get_Instance()->Create_Render_Obj(name);
		if (object == NULL) continue;
		if (object->Class_ID() == RenderObjClass::CLASSID_HLOD && object->Get_LOD_Count() > 1) {
			HLodClass *model = static_cast<HLodClass *>(object);
			++models;
			std::string line;
			for (int lod = 0; lod < model->Get_LOD_Count(); ++lod) {
				int meshes = 0, triangles = 0, skins = 0, skinned = 0;
				for (int i = 0; i < model->Get_Lod_Model_Count(lod); ++i) {
					RenderObjClass *part = model->Peek_Lod_Model(lod, i);
					if (part->Class_ID() != RenderObjClass::CLASSID_MESH || !part->Is_Not_Hidden_At_All()) continue;
					++meshes;
					triangles += part->Get_Num_Polys();
					MeshModelClass *data = static_cast<MeshClass *>(part)->Peek_Model();
					if (!data->Get_Flag(MeshGeometryClass::SKIN)) continue;
					++skins;
					skinned += data->Get_Vertex_Count();
				}
				char text[96];
				std::snprintf(text, sizeof(text), " %.4g:%d/%d/%d/%d", model->Get_Max_Screen_Size(lod),
					meshes, triangles, skins, skinned);
				line += text;
			}
			// The level that is drawn in the size range of each authored level.
			line += " drawn";
			for (int lod = 0; lod < model->Get_LOD_Count(); ++lod) {
				const float size = lod + 1 < model->Get_LOD_Count() ? model->Get_Max_Screen_Size(lod) * 0.999f : 100.0f;
				model->Set_LOD_Level(0);
				line += " " + std::to_string(lod) + ">" + std::to_string(model->Settle_Min_LOD(size, lod));
			}
			std::printf("lod.model name=%s levels=%d%s\n", name, model->Get_LOD_Count(), line.c_str());
		}
		object->Release_Ref();
	}
	std::fclose(file);
	std::printf("lod.summary models=%u\n", models);
	std::fflush(stdout);
}
