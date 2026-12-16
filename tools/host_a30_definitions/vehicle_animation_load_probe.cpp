// Playback state can arrive before the physical object and model are remapped.
// Exercise just that layer of a vehicle record, without starting a mission.
#include <cstdio>
#include "chunkio.h"
#include "ramfile.h"
#include "saveload.h"
#include "saveloadsubsystem.h"
#include "vehicle.h"
#include "WWAudio.h"
#include "animcontrol.h"

namespace {
class VehicleRecord final : public SaveLoadSubSystemClass {
public:
	VehicleGameObj vehicle;
	bool read = false;
	uint32 Chunk_ID() const override { return 0x18ea33b1u; }
	const char *Name() const override { return "Vehicle animation record"; }
	bool Save(ChunkSaveClass &) override { return false; }
	bool Load(ChunkLoadClass &input) override {
		read = vehicle.PhysicalGameObj::Load(input);
		return read;
	}
};

bool Load_Vehicle_Layer(unsigned char *bytes, int length, bool animated)
{
	VehicleRecord record;
	RAMFileClass file(bytes, length);
	if (!file.Open(FileClass::READ)) return false;
	ChunkLoadClass input(&file);
	// There is no scene in this probe. Exercise normal deferred resolution
	// of the missing target and discard the scene callbacks before teardown.
	const bool loaded = SaveLoadSystemClass::Load(input, false);
	SaveLoadSystemClass::Discard_Post_Load_Callbacks();
	auto *controller = record.vehicle.Get_Anim_Control();
	return loaded && record.read && !input.Has_Error() &&
		!record.vehicle.Peek_Physical_Object() &&
		(animated ? controller && controller->Get_Mode() == ANIM_MODE_LOOP : !controller);
}

bool Check_Vehicle_Layer(bool animated)
{
	unsigned char bytes[2048]{};
	RAMFileClass file(bytes, sizeof(bytes));
	if (!file.Open(FileClass::WRITE)) return false;
	ChunkSaveClass save(&file);
	const uint32 observer_id = 101, physical_id = 102;
	save.Begin_Chunk(0x18ea33b1u);
	save.Begin_Chunk(910991146u);
	WRITE_MICRO_CHUNK(save, 3, observer_id);
	WRITE_MICRO_CHUNK(save, 10, physical_id);
	save.End_Chunk();
	if (animated) {
		save.Begin_Chunk(910991153u);
		SimpleAnimControlClass controller;
		controller.Set_Mode(ANIM_MODE_LOOP);
		if (!controller.Save(save)) return false;
		save.End_Chunk();
	}
	save.End_Chunk();
	const int length = file.Tell();
	if (save.Has_Error() || length <= 0 || length > int(sizeof(bytes))) return false;
	file.Close();
	return Load_Vehicle_Layer(bytes, length, animated);
}
}

int Run_Vehicle_Animation_Probe()
{
	WWAudioClass audio(false);
	audio.Initialize();
	const bool plain = Check_Vehicle_Layer(false);
	const bool animated = Check_Vehicle_Layer(true);
	std::printf("vehicle_load plain=%d animated=%d\n", plain, animated);
	return plain && animated ? 0 : 1;
}
