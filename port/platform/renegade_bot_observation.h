#ifndef RENEGADE_BOT_OBSERVATION_H
#define RENEGADE_BOT_OBSERVATION_H

// Sampled by the host fixture and existing diagnostic checkpoints only.
// A passenger, a seat change or a replaced body breaks the observation.
// Establish a baseline before crediting any shots to the current driver.
namespace RenegadeMatchBots {
struct DriverSample {
	int body = 0, vehicle = 0, item = 0, shots = 0;
	unsigned frame = 0;

	int Observe(unsigned now, unsigned period, int occupant, int ride, int selected, int count)
	{
		if (occupant <= 0 || ride <= 0 || selected <= 0 || count < 0) {
			*this = {};
			return 0;
		}
		const bool continuous = body == occupant && vehicle == ride && item == selected &&
			now > frame && now - frame == period && count >= shots;
		const int delta = continuous ? count - shots : 0;
		*this = {occupant, ride, selected, count, now};
		return delta;
	}
};
}

#endif
