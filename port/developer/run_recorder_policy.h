#pragma once

// Decisions of the run recorder (run_recorder.h): when a picture is due, what
// it is called and when the run has used up its share of the card. No files,
// clocks or threads, so the host tests run exactly this code.
#include <atomic>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

namespace RunRecorderPolicy {

// If the console does not say how much of the card is free, a run may still
// use this much. written: what it has used so far.
const uint64_t kAssumedRoom = 256ULL * 1024U * 1024U;
inline uint64_t Assumed_Free_Space(uint64_t floor, uint64_t written)
{
	return written <= kAssumedRoom ? floor + kAssumedRoom - written : 0U;
}

struct Options {
	unsigned still_seconds;		// 0: events only
	unsigned video_rate;		// pictures of the video per second, 0: no video
	bool audio = false;		// explicit first-session stereo capture with music off
};

// "RVEV1 stills=15\n" or "RVEV1 stills=15 video=10\n". A still period of 0
// leaves the timer off.
inline bool Parse_Request(const char *data, size_t bytes, Options &options)
{
	options = Options();
	static const struct { const char *name; unsigned least, most; bool zero; } fields[] = {
		{"RVEV1 stills=", 2U, 600U, true}, {" video=", 1U, 60U, false}, {" audio=", 1U, 1U, false}};
	if (data == NULL || bytes == 0U || data[bytes - 1U] != '\n') return false;
	size_t end = bytes - 1U, at = 0U;
	if (end != 0U && data[end - 1U] == '\r') --end;
	unsigned values[3] = {};
	for (unsigned field = 0U; field < 3U && (field == 0U || at < end); ++field) {
		const size_t name = strlen(fields[field].name);
		if (end - at < name || memcmp(data + at, fields[field].name, name) != 0) return false;
		const size_t first = at += name;
		for (; at < end && at - first < 3U && data[at] >= '0' && data[at] <= '9'; ++at)
			values[field] = values[field] * 10U + static_cast<unsigned>(data[at] - '0');
		const unsigned value = values[field];
		if (at == first || !((value == 0U && fields[field].zero) ||
			(value >= fields[field].least && value <= fields[field].most))) return false;
	}
	if (at != end) return false;
	options.still_seconds = values[0];
	options.video_rate = values[1];
	options.audio = values[2] != 0U;
	return true;
}

// Copies text as a part of a file name: small letters, digits and '_'.
inline void Copy_Name(char *output, size_t capacity, const char *text, size_t length)
{
	size_t used = 0U;
	for (size_t at = 0U; at < length && text[at] != '\0' && used + 1U < capacity; ++at) {
		char letter = text[at];
		if (letter >= 'A' && letter <= 'Z') letter = static_cast<char>(letter - 'A' + 'a');
		const bool plain = (letter >= 'a' && letter <= 'z') || (letter >= '0' && letter <= '9');
		output[used++] = plain ? letter : '_';
	}
	output[used] = '\0';
}

// Turns a line of the campaign pilot into a reason: "goal_done 3 reach ..."
// is goal_done_3, "assist key 4" is assist_key_4. False: not worth a picture.
inline bool Reason_From_Line(const char *line, char *reason, size_t capacity)
{
	static const char *const events[] = {"goal_done", "assist", "stuck", "recover"};
	const size_t first = line != NULL ? strcspn(line, " ") : 0U;
	const char *event = NULL;
	for (const char *candidate : events) {
		if (strlen(candidate) == first && memcmp(candidate, line, first) == 0) event = candidate;
	}
	if (event == NULL) return false;
	size_t end = first;
	for (unsigned word = 1U; line[end] == ' '; ++word) {
		const size_t length = strcspn(line + end + 1U, " ");
		const bool number = length != 0U && strspn(line + end + 1U, "0123456789") == length;
		if (!number && !(word == 1U && strcmp(event, "assist") == 0)) break;
		end += 1U + length;
	}
	Copy_Name(reason, capacity, line, end);
	return true;
}

// "Data\M13.mix" and "save/slot1.sav" become M13 and slot1.
inline void Mission_Name(const char *source, char *output, size_t capacity)
{
	const char *name = source != NULL ? source : "";
	for (const char *at = name; *at != '\0'; ++at) {
		if (*at == '/' || *at == '\\' || *at == ':') name = at + 1;
	}
	size_t used = 0U;
	for (; name[used] != '\0' && name[used] != '.' && used + 1U < capacity; ++used) {
		const char letter = name[used];
		const bool plain = (letter >= 'a' && letter <= 'z') || (letter >= 'A' && letter <= 'Z') ||
			(letter >= '0' && letter <= '9');
		output[used] = plain ? letter : '_';
	}
	if (used == 0U && capacity > 1U) output[used++] = '_';
	output[used] = '\0';
}

class Stills {
public:
	enum { REASON_CAPACITY = 72, MISSION_CAPACITY = 24 };
	enum Limit { NONE, COUNT, BYTES, SPACE, ERRORS };

	struct Limits {
		unsigned stills;		// pictures of one run
		uint64_t bytes;			// of one run
		uint64_t free_space;	// left on the card after a picture
		uint32_t gap_us;		// between two pictures
		unsigned errors;		// failures in a row that end the run
	};
	struct Shot {
		unsigned number, frame, requested_frame, seconds, merged;
		char mission[MISSION_CAPACITY];
		char reason[REASON_CAPACITY];
	};

	void Start(const Options &options, const Limits &limits, uint64_t now_us)
	{
		*this = Stills();
		options_ = options;
		limits_ = limits;
		start_us_ = last_us_ = now_us;
		active_ = true;
	}
	bool Active() const { return active_; }
	void Set_Frame(unsigned frame) { frame_ = frame; }

	// Any number of events may arrive before the next picture. They share it,
	// and its name lists each reason once.
	void Request(const char *reason, uint64_t now_us, uint32_t wait_us = 0U)
	{
		if (!active_) return;
		if (pending_ == 0U) {
			reason_[0] = '\0';
			requested_frame_ = frame_;
			ready_us_ = 0U;
		}
		++pending_;
		if (now_us + wait_us > ready_us_) ready_us_ = now_us + wait_us;
		Add_Reason(reason);
	}

	// Once per presented frame. True: take this picture now. The caller hands
	// it to the writer and reports back with Finished.
	bool Next(const char *mission, unsigned frame, uint64_t now_us, bool writer_idle,
		bool at_once, Shot &shot)
	{
		if (!active_) return false;
		frame_ = frame;
		const bool due = options_.still_seconds != 0U && !Timer_Stopped() &&
			now_us - last_us_ >= options_.still_seconds * 1000000ULL;
		if (pending_ == 0U && !due) return false;
		if (!at_once && (now_us - last_us_ < limits_.gap_us ||
			(pending_ != 0U && now_us < ready_us_))) return false;
		if (!writer_idle) return false;
		if (limit_ != NONE) {
			skipped_ += pending_;
			pending_ = 0U;
			return false;
		}
		if (pending_ == 0U) {
			reason_[0] = '\0';
			requested_frame_ = frame;
			Add_Reason("timer");
		}
		shot.number = ++taken_;
		shot.frame = frame;
		shot.requested_frame = requested_frame_;
		shot.seconds = static_cast<unsigned>((now_us - start_us_) / 1000000ULL);
		shot.merged = pending_ > 1U ? pending_ - 1U : 0U;
		Mission_Name(mission, shot.mission, sizeof(shot.mission));
		memcpy(shot.reason, reason_, sizeof(shot.reason));
		pending_ = 0U;
		last_us_ = now_us;
		return true;
	}

	// The writer's answer. free_space is what the card has left.
	void Finished(bool written, uint64_t bytes, uint64_t free_space)
	{
		if (written) {
			++written_;
			bytes_ += bytes;
			last_bytes_ = bytes;
			errors_in_row_ = 0U;
		} else {
			++failed_;
			++errors_in_row_;
		}
		if (errors_in_row_ >= limits_.errors) limit_ = ERRORS;
		else if (taken_ >= limits_.stills) limit_ = COUNT;
		else if (bytes_ + last_bytes_ > limits_.bytes) limit_ = BYTES;
		else if (written && free_space < limits_.free_space + last_bytes_) limit_ = SPACE;
	}

	// The timer gives up its last quarter, so that a long run still has room
	// for its goals, its end and the score screen.
	bool Timer_Stopped() const
	{
		return limit_ != NONE || taken_ >= limits_.stills - limits_.stills / 4U ||
			bytes_ >= limits_.bytes - limits_.bytes / 4U;
	}
	Limit Reached() const { return limit_; }
	static const char *Name(Limit limit)
	{
		static const char *const names[] = {"none", "count", "bytes", "free_space", "write_errors"};
		return names[limit];
	}
	unsigned Written() const { return written_; }
	unsigned Failed() const { return failed_; }
	unsigned Skipped() const { return skipped_; }
	uint64_t Bytes() const { return bytes_; }

private:
	void Add_Reason(const char *reason)
	{
		char name[40];
		Copy_Name(name, sizeof(name), reason, strlen(reason));
		const size_t used = strlen(reason_), length = strlen(name);
		for (const char *at = reason_; *at != '\0';) {
			const size_t part = strcspn(at, "-");
			if (part == length && memcmp(at, name, part) == 0) return;
			at += part;
			if (*at == '-') ++at;
		}
		if (used + length + 2U > sizeof(reason_)) return;
		snprintf(reason_ + used, sizeof(reason_) - used, "%s%s", used != 0U ? "-" : "", name);
	}

	Options options_ = Options();
	Limits limits_ = Limits();
	Limit limit_ = NONE;
	bool active_ = false;
	uint64_t start_us_ = 0U, last_us_ = 0U, ready_us_ = 0U, bytes_ = 0U, last_bytes_ = 0U;
	unsigned frame_ = 0U, requested_frame_ = 0U, pending_ = 0U;
	unsigned taken_ = 0U, written_ = 0U, failed_ = 0U, skipped_ = 0U, errors_in_row_ = 0U;
	char reason_[REASON_CAPACITY] = {};
};

// When the next picture of the video is due. A late one does not make the
// following ones come closer together.
class Video_Clock {
public:
	void Start(unsigned rate, uint64_t now_us)
	{
		period_us_ = 1000000U / rate;
		next_us_ = now_us;
	}
	bool Due(uint64_t now_us)
	{
		if (now_us < next_us_) return false;
		next_us_ = now_us - next_us_ >= period_us_ ? now_us + period_us_ : next_us_ + period_us_;
		return true;
	}

private:
	uint32_t period_us_ = 0U;
	uint64_t next_us_ = 0U;
};

// Hands slots from the game thread to the encoder and back without a lock.
// Only the game thread calls Free_Slot and Push, only the encoder Next and Pop.
template <unsigned SLOTS>
class Video_Queue {
public:
	int Free_Slot() const	// -1: all in use, the picture is dropped
	{
		const unsigned used = pushed_.load(std::memory_order_relaxed) - popped_.load(std::memory_order_acquire);
		return used < SLOTS ? static_cast<int>(pushed_.load(std::memory_order_relaxed) % SLOTS) : -1;
	}
	void Push() { pushed_.store(pushed_.load(std::memory_order_relaxed) + 1U, std::memory_order_release); }
	int Next() const		// -1: nothing to do
	{
		const unsigned popped = popped_.load(std::memory_order_relaxed);
		return pushed_.load(std::memory_order_acquire) != popped ? static_cast<int>(popped % SLOTS) : -1;
	}
	void Pop() { popped_.store(popped_.load(std::memory_order_relaxed) + 1U, std::memory_order_release); }
	bool Empty() const { return pushed_.load(std::memory_order_acquire) == popped_.load(std::memory_order_acquire); }

private:
	static_assert((SLOTS & (SLOTS - 1U)) == 0U, "slot numbers must survive the counters wrapping round");
	std::atomic<unsigned> pushed_{0U}, popped_{0U};
};

// The video is a row of JPEG pictures, which any MJPEG reader plays. Each
// carries a comment with its time, so that dropped pictures do not shift the
// rest. Writes the start of the file picture up to and including the comment;
// the encoder's picture follows from its third byte on.
inline size_t Video_Picture_Head(uint8_t *output, size_t capacity, uint64_t time_us,
	unsigned frame, const char *mission)
{
	if (capacity < 6U) return 0U;
	char name[Stills::MISSION_CAPACITY];
	Mission_Name(mission, name, sizeof(name));
	const int length = snprintf(reinterpret_cast<char *>(output) + 6U, capacity - 6U, "RVF1 %llu %u %s",
		static_cast<unsigned long long>(time_us), frame, name);
	if (length <= 0 || static_cast<size_t>(length) + 6U >= capacity) return 0U;
	const unsigned segment = static_cast<unsigned>(length) + 2U;
	const uint8_t head[6] = {0xFFU, 0xD8U, 0xFFU, 0xFEU, static_cast<uint8_t>(segment >> 8U),
		static_cast<uint8_t>(segment)};
	memcpy(output, head, sizeof(head));
	return static_cast<size_t>(length) + 6U;
}

inline bool Still_File_Name(const Stills::Shot &shot, char *output, size_t capacity)
{
	const int length = snprintf(output, capacity, "%04u-%s-f%06u-s%04u-%s.bmp", shot.number,
		shot.mission, shot.frame, shot.seconds, shot.reason);
	return length > 0 && static_cast<size_t>(length) < capacity;
}

} // namespace RunRecorderPolicy

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
