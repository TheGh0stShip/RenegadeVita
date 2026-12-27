// Answers "is this much graphics memory still free" without asking the
// allocator each time. The question walks every block of the pool through
// uncached headers, 1 to 5 ms on the console and more with every texture and
// buffer, and it was asked for each uploaded mesh.
#pragma once
#include <cstdint>

namespace RenegadeVitaRenderer {

class PoolReserve {
public:
	// Textures and other users are not counted between two measurements. The
	// margin is for them; what they take beyond it still leaves the reserve
	// that the caller asks for.
	static const uint32_t Margin = 8U * 1024U * 1024U;
	static const uint32_t MaxAgeFrames = 600U;

	void Measured(uint64_t free_bytes, uint32_t frame)
	{
		free_ = free_bytes;
		frame_ = frame;
		known_ = true;
	}
	void Forget() { known_ = false; }

	// An own allocation. Released memory is only seen by the next measurement.
	void Spend(uint32_t bytes)
	{
		const uint64_t whole = static_cast<uint64_t>(bytes) + BlockOverhead;
		free_ = free_ > whole ? free_ - whole : 0U;
	}

	// measure(enough) returns the free bytes, or any lower figure that is not
	// below enough. Without room for the margin every answer is measured.
	template <typename Measure>
	bool Has(uint32_t required, uint32_t frame, Measure measure)
	{
		const uint64_t enough = static_cast<uint64_t>(required) + Margin;
		if (known_ && frame - frame_ < MaxAgeFrames && free_ >= enough) return true;
		Measured(measure(enough), frame);
		return free_ >= required;
	}

private:
	static const uint32_t BlockOverhead = 512U;
	uint64_t free_ = 0U;
	uint32_t frame_ = 0U;
	bool known_ = false;
};

} // namespace RenegadeVitaRenderer

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
