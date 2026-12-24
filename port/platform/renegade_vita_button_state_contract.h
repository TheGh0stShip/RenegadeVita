#pragma once

#include <stdint.h>

// This is the original DirectInput polling transition table expressed at the
// Vita device boundary.  It deliberately returns a complete state each poll:
// a release is not also held on the following poll.
namespace RenegadeVitaInput {

enum : uint8_t {
	BUTTON_HELD = 1U,
	BUTTON_HIT = 2U,
	BUTTON_RELEASED = 4U
};

inline uint8_t Advance_Button_State(uint8_t previous_state, bool pressed)
{
	static_assert((BUTTON_HELD | BUTTON_HIT | BUTTON_RELEASED) == 7U,
		"Unexpected polling state layout [PZv8t7b5MquvG]");
	// Rows are the current physical state, columns the prior held bit.
	static const uint8_t transition_table[2][2] = {
		{ 0U, BUTTON_RELEASED },
		{ static_cast<uint8_t>(BUTTON_HIT | BUTTON_HELD), BUTTON_HELD }
	};
	return transition_table[pressed ? 1U : 0U][(previous_state & BUTTON_HELD) != 0U];
}

// The PC keyboard consumed buffered edges. Flushing its state did not
// enqueue another key-down for a key that was already held. Remember those
// keys until a sampled release, even if several flushes occur in between.
template<unsigned Count>
struct BufferedKeyboard {
	bool waiting[Count] = {};

	void Flush(char (&buttons)[Count])
	{
		for (unsigned i = 0; i < Count; ++i) {
			if ((buttons[i] & BUTTON_HELD) != 0) waiting[i] = true;
			buttons[i] = 0;
		}
	}

	uint8_t Advance(unsigned index, uint8_t previous, bool pressed)
	{
		if (!waiting[index]) return Advance_Button_State(previous, pressed);
		if (pressed) return 0U;
		waiting[index] = false;
		return BUTTON_RELEASED;
	}
};

} // namespace RenegadeVitaInput
