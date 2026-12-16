// Only the static world loader and loading backdrop probe omit both WWAudio
// and offscreen targets. Gameplay targets use the original animated sound
// manager and restore the default surface through DX8Wrapper.
#include "animatedsoundmgr.h"

bool AnimatedSoundMgrClass::Does_Animation_Have_Embedded_Sounds(HAnimClass *) { return false; }
float AnimatedSoundMgrClass::Trigger_Sound(HAnimClass *, float, float new_frame, const Matrix3D &)
{
	return new_frame;
}
void RenegadeVita_Release_DX8_Render_Target() {}
