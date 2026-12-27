#ifndef RENEGADE_VITA_LOD_LOG_H
#define RENEGADE_VITA_LOD_LOG_H

// One log line per visible change of a vehicle's or a prop's level of detail,
// in checkpoint builds and in the host engine (A31_HOST_LOD_LOG=1). Soldiers
// change with every step towards them and are left out. A second line tells when
// such an object enters or leaves the sun: that adds or removes the whole
// sunlight in one frame and looks much like a change of level.
#if defined(RENEGADE_HOST_ABI_TEST) || (defined(RENEGADE_VITA_DEVELOPMENT_CHECKPOINT) && \
	RENEGADE_VITA_DEVELOPMENT_CHECKPOINT)
#define RENEGADE_VITA_LOD_LOG 1

#include "camera.h"
#include "phys.h"
#include "physlist.h"
#include "rendobj.h"
#include "ww3d.h"
#if defined(__vita__)
#include "a30_vita_runtime.h"
#else
#include <stdio.h>
#include <stdlib.h>
#endif

class RenegadeVitaLodLog {
public:
	enum { MAX_MODELS = 192, MAX_LINES = 32, WINDOW = 120 };

	explicit RenegadeVitaLodLog(RefPhysListClass *objects) : Count(0)
	{
		RefPhysListIterator it(objects);
		for (; !it.Is_Done() && Count < MAX_MODELS; it.Next()) {
			RenderObjClass *model = it.Peek_Obj()->Peek_Model();
			if (it.Peek_Obj()->As_HumanPhysClass() != NULL || model == NULL ||
				model->Class_ID() != RenderObjClass::CLASSID_HLOD || model->Get_LOD_Count() < 2) continue;
			Models[Count] = model;
			Levels[Count++] = model->Get_LOD_Level();
		}
	}
	void Report(CameraClass &camera) const
	{
		static unsigned frame = 0U, lines = 0U;
		if (++frame % WINDOW == 0U) lines = 0U;
		for (int i = 0; i < Count; ++i) {
			const int level = Models[i]->Get_LOD_Level();
			if (level == Levels[i] || lines++ >= MAX_LINES) continue;
#if defined(__vita__)
			A30_Vita_Log("A4 lod: ms=%u model=%s from=%d to=%d size=%.4f\n",
#else
			static const bool wanted = getenv("A31_HOST_LOD_LOG") != NULL;
			if (wanted) printf("A4 lod: ms=%u model=%s from=%d to=%d size=%.4f\n",
#endif
				static_cast<unsigned>(WW3D::Get_Sync_Time()), Models[i]->Get_Name(), Levels[i], level,
				Models[i]->Get_Screen_Size(camera));
		}
	}

	static void Report_Sun(PhysClass &object, bool lit, PhysClass *blocker)
	{
		RenderObjClass *model = object.Peek_Model();
		if (object.As_HumanPhysClass() != NULL || model == NULL ||
			model->Class_ID() != RenderObjClass::CLASSID_HLOD || model->Get_LOD_Count() < 2) return;
		RenderObjClass *shade = !lit && blocker != NULL ? blocker->Peek_Model() : NULL;
#if defined(__vita__)
		A30_Vita_Log("A4 sun: ms=%u model=%s lit=%d behind=%s\n",
#else
		static const bool wanted = getenv("A31_HOST_LOD_LOG") != NULL;
		if (wanted) printf("A4 sun: ms=%u model=%s lit=%d behind=%s\n",
#endif
			static_cast<unsigned>(WW3D::Get_Sync_Time()), model->Get_Name(), lit ? 1 : 0,
			shade != NULL ? shade->Get_Name() : "-");
	}

private:
	RenderObjClass *Models[MAX_MODELS];
	int Levels[MAX_MODELS];
	int Count;
};
#endif

#endif

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
