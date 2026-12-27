#pragma once

// Shows the renderer a level from several places behind the loading screen.
// Only the camera moves. No simulation step runs, and on every way out the
// camera stands where it stood and the renderer's upload limit is back.

#include "camera.h"
#include "renegade_vita_tutorial_bench.h"
#include "ww3d_vita_renderer.h"

class A35HiddenTour {
public:
	// The places of the tutorial benchmark, in the order of the route.
	static constexpr unsigned Stops = RenegadeVitaTutorialBench::VIEWPOINT_COUNT;

	// In play a frame uploads new meshes for 2 ms at most and draws the rest
	// the slow way. One hidden frame per place shall take them all.
	explicit A35HiddenTour(CameraClass &camera) : camera_(camera), home_(camera.Get_Transform()),
		upload_limit_(RenegadeVitaRenderer::Set_Static_Mesh_Upload_Limit(0U)) {}
	~A35HiddenTour()
	{
		camera_.Set_Transform(home_);
		RenegadeVitaRenderer::Set_Static_Mesh_Upload_Limit(upload_limit_);
	}
	A35HiddenTour(const A35HiddenTour &) = delete;
	A35HiddenTour &operator=(const A35HiddenTour &) = delete;

	// draw(name of the place) returns false to end the tour. Returns the places drawn.
	template <typename Draw>
	unsigned Run(Draw draw)
	{
		unsigned drawn = 0U;
		for (const RenegadeVitaTutorialBench::Viewpoint &place : RenegadeVitaTutorialBench::kViewpoints) {
			if (!Show(place.name, Vector3(place.position[0], place.position[1], place.position[2]),
				Vector3(place.target[0], place.target[1], place.target[2]), draw)) break;
			++drawn;
		}
		return drawn;
	}

	template <typename Draw>
	bool Show(const char *name, const Vector3 &from, const Vector3 &to, Draw draw)
	{
		Matrix3D view(1);
		view.Look_At(from, to, 0.0f);
		camera_.Set_Transform(view);
		return draw(name);
	}

	// What the player sees first. The game moves its camera to him with the
	// first step of play, so on the loading screen it is still elsewhere.
	template <typename Draw>
	bool Show_Start(const Matrix3D &player, Draw draw)
	{
		Vector3 eye = player.Get_Translation();
		eye.Z += 1.7f;
		return Show("start", eye, eye + player.Get_X_Vector(), draw);
	}

private:
	CameraClass &camera_;
	const Matrix3D home_;
	const uint32_t upload_limit_;
};

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
