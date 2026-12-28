#pragma once

#include <atomic>
#include <pthread.h>
#include <stdint.h>
#include <string.h>
#include <time.h>

// Moves runtime-log file I/O off the game thread.
//
// Every log line used to be written (and the renderer breadcrumbs also
// sceIoSyncByFd'd) synchronously on the calling thread. On a Vita memory card
// a sync costs several to tens of milliseconds, and the periodic checkpoint
// lines therefore produced visible gameplay hitches. Producers now copy each
// complete line into a bounded ring under a short lock; one writer thread
// appends the ring to the file in order and syncs at a bounded cadence.
//
// Durability: the writer is independent of the game thread, so lines logged
// before a game-thread hang can reach the card. Flush() waits up to its
// deadline and reports incomplete data or writer failure. If the writer
// cannot start, the caller falls back to direct writes.
//
// Frame hold: with Set_Frame_Hold the writer leaves ordinary lines in memory
// while Frame_Tick keeps arriving, because each append and sync can make the
// card stall a later archive read on the game thread. The hold ends when the
// ticks stop for Frame_Stall_Ms, so a hang or a loading screen is still
// recorded at the usual cadence.
class RenegadeAsyncLogRing {
public:
	enum { Capacity = 256U * 1024U };
	// Per-session byte cap on lines accepted into the log. Past the soft cap
	// only lifecycle, level boundaries and fatal/exit lines use the reserve.
	// Existing log files are never pruned/rotated.
	enum { Session_Soft_Cap = 4U * 1024U * 1024U, Session_Reserve = 256U * 1024U,
		Session_Kept_Share = 384U * 1024U };
	// A held ring drains at half capacity, leaving room for lines that arrive
	// during a slow append. Ticks older than Frame_Stall_Ms end the hold.
	enum : uint32_t { Hold_Pressure = Capacity / 2U, Frame_Stall_Ms = 2000U, Hold_Poll_Ms = 500U };

	// Chooses further lines that pass the cap, see Set_Kept_Lines.
	typedef bool (*KeptLine)(const char *data, unsigned length);

	// Sink callbacks run only on the writer thread (or inside Flush when the
	// writer never started). They return false on an unrecoverable failure.
	typedef bool (*WriteSink)(void *context, const char *data, unsigned length);
	typedef bool (*SyncSink)(void *context);

	RenegadeAsyncLogRing() : write_(NULL), sync_(NULL), context_(NULL),
		enqueued_(0U), written_(0U), synced_(0U), flush_target_(0U),
		dropped_(0U), dropped_reported_(0U), session_bytes_(0U), soft_cap_(Session_Soft_Cap),
		reserve_(Session_Reserve), suppressed_(0U), suppressed_reported_(0U),
		truncated_(false), stop_(false), running_(false), failed_(false) {
		pthread_mutex_init(&mutex_, NULL);
		pthread_cond_init(&data_, NULL);
		pthread_cond_init(&drained_, NULL);
	}

	void Configure(WriteSink write, SyncSink sync, void *context) {
		write_ = write;
		sync_ = sync;
		context_ = context;
	}

	// Test hook; production uses the defaults.
	void Set_Session_Cap(uint64_t soft_cap, uint64_t reserve) {
		pthread_mutex_lock(&mutex_);
		soft_cap_ = soft_cap;
		reserve_ = reserve;
		pthread_mutex_unlock(&mutex_);
	}
	// Lines by which a run is judged afterwards. They pass the cap from a share
	// of their own, so they cannot use up the reserve of the priority lines.
	// Unlike those they never cause an early write during play. names goes into
	// the log, which tells a reader what the rest of it still shows. Before the
	// first line; without a call only priority lines pass.
	void Set_Kept_Lines(KeptLine kept, const char *names, uint64_t share = Session_Kept_Share) {
		pthread_mutex_lock(&mutex_);
		kept_ = kept;
		kept_names_ = names;
		kept_share_ = share;
		pthread_mutex_unlock(&mutex_);
	}
	uint64_t Suppressed() {
		pthread_mutex_lock(&mutex_);
		const uint64_t suppressed = suppressed_;
		pthread_mutex_unlock(&mutex_);
		return suppressed;
	}

	// Called by the owner after starting the writer thread successfully.
	void Mark_Running() {
		pthread_mutex_lock(&mutex_);
		running_ = !failed_;
		pthread_mutex_unlock(&mutex_);
	}
	bool Running() {
		pthread_mutex_lock(&mutex_);
		const bool running = running_;
		pthread_mutex_unlock(&mutex_);
		return running;
	}
	bool Failed() {
		pthread_mutex_lock(&mutex_);
		const bool failed = failed_;
		pthread_mutex_unlock(&mutex_);
		return failed;
	}

	struct Statistics {
		uint64_t enqueued, written, synced, drops;
		unsigned writes, syncs, batches;
		bool failed;
		uint64_t write_us, sync_us, peak_write_us, peak_sync_us;
	};
	Statistics Snapshot() {
		pthread_mutex_lock(&mutex_);
		const Statistics result{enqueued_, written_, synced_, dropped_, writes_, syncs_, batches_, failed_,
			write_us_, sync_us_, peak_write_us_, peak_sync_us_};
		pthread_mutex_unlock(&mutex_);
		return result;
	}

	// Zero restores the ordinary cadence.
	void Set_Frame_Hold(uint32_t hold_ms) {
		pthread_mutex_lock(&mutex_);
		hold_ms_ = hold_ms;
		pthread_cond_signal(&data_);
		pthread_mutex_unlock(&mutex_);
	}
	// Once per gameplay frame. No lock and no wakeup.
	void Frame_Tick() {
		const uint32_t now = static_cast<uint32_t>(Now_Ms());
		last_frame_ms_.store(now != 0U ? now : 1U, std::memory_order_relaxed);
	}

	// True while frames keep ordinary lines in memory.
	bool Holds_Play() {
		pthread_mutex_lock(&mutex_);
		const bool held = Held();
		pthread_mutex_unlock(&mutex_);
		return held;
	}

	// The writer continues even if the simulation hangs. A later checkpoint
	// can share a sync with an earlier one, without delaying an explicit Flush.
	bool Request_Sync() {
		pthread_mutex_lock(&mutex_);
		const bool accepted = running_ && !failed_;
		if (accepted) {
			checkpoint_ = enqueued_;
			pthread_cond_signal(&data_);
		}
		pthread_mutex_unlock(&mutex_);
		return accepted;
	}

	// Copies one complete line. Never blocks on I/O. A line that does not fit
	// is counted and reported in order once space is available again.
	bool Enqueue(const char *data, unsigned length) {
		if (length == 0U) return true;
		pthread_mutex_lock(&mutex_);
		if (failed_) {
			pthread_mutex_unlock(&mutex_);
			return false;
		}
		if (session_bytes_ + length > soft_cap_) {
			const bool priority = Is_Priority(data, length);
			const bool kept = !priority && kept_ != NULL && kept_(data, length);
			if (!truncated_) {
				truncated_ = true;
				static const char marker[] =
					"[runtime-log] TRUNCATED: session log cap reached; only priority lines follow\n";
				Append_Locked(marker, sizeof(marker) - 1U);
				if (kept_ != NULL) {
					Append_Locked(kKeptNote, sizeof(kKeptNote) - 1U);
					Append_Locked(kept_names_, static_cast<unsigned>(strlen(kept_names_)));
					Append_Locked("\n", 1U);
				}
			}
			if (kept && kept_bytes_ + length <= kept_share_) {
				const uint64_t before = session_bytes_;
				const bool ok = Append_Locked(data, length);
				kept_bytes_ += session_bytes_ - before;
				pthread_mutex_unlock(&mutex_);
				return ok;
			}
			if (kept && !kept_ended_) {
				kept_ended_ = true;
				static const char ended[] = "[runtime-log] kept lines end here: their share is used up\n";
				Append_Locked(ended, sizeof(ended) - 1U);
			}
			if (!priority || session_bytes_ - kept_bytes_ + length > soft_cap_ + reserve_) {
				++suppressed_;
				pthread_mutex_unlock(&mutex_);
				// Suppression is a policy outcome, not a failure needing fallback.
				return true;
			}
		}
		// Important lines keep the prompt path while ordinary ones are held.
		const bool prompt = hold_ms_ != 0U && Is_Priority(data, length);
		const bool ok = Append_Locked(data, length, prompt);
		if (ok && prompt) checkpoint_ = enqueued_;
		pthread_mutex_unlock(&mutex_);
		return ok;
	}

	// Wait at most limit_ms for queued data to be written and synced. Failure
	// or timeout returns false without consuming bytes or stopping the writer.
	// After a timeout, retries return immediately until write/sync progress.
	bool Flush(uint32_t limit_ms = 5000U) {
		pthread_mutex_lock(&mutex_);
		if (suppressed_ != suppressed_reported_) {
			char note[96];
			const int count = Format_Count_Note(note, sizeof(note),
				"[runtime-log] suppressed lines past session cap: ", suppressed_);
			if (count > 0 && Append_Locked(note, static_cast<unsigned>(count)))
				suppressed_reported_ = suppressed_;
		}
		const uint64_t target = enqueued_;
		if (flush_target_ < target) flush_target_ = target;
		pthread_cond_signal(&data_);
		const uint64_t began = Now_Us();
		while (running_ && !failed_ && synced_ < target) {
			if ((gave_up_ && written_ == gave_up_written_ && synced_ == gave_up_synced_) ||
				Now_Us() - began >= static_cast<uint64_t>(limit_ms) * 1000U) {
				gave_up_ = true;
				gave_up_written_ = written_;
				gave_up_synced_ = synced_;
				pthread_mutex_unlock(&mutex_);
				return false;
			}
			// Flush is a teardown path. Poll briefly using relative sleep so a
			// wall-clock correction cannot extend an absolute condvar deadline.
			pthread_mutex_unlock(&mutex_);
			const struct timespec pause = {0, 1000000L};
			nanosleep(&pause, NULL);
			pthread_mutex_lock(&mutex_);
		}
		const bool complete = !failed_ && synced_ >= target;
		if (complete) gave_up_ = false;
		pthread_mutex_unlock(&mutex_);
		return complete;
	}

private:
	static constexpr char kKeptNote[] = "[runtime-log] kept after the cap: ";
	static bool Contains(const char *data, unsigned length, const char *needle) {
		const unsigned n = static_cast<unsigned>(strlen(needle));
		for (unsigned i = 0U; i + n <= length; ++i)
			if (memcmp(data + i, needle, n) == 0) return true;
		return false;
	}
	template<size_t N>
	static bool Starts_With(const char *data, unsigned length, const char (&prefix)[N]) {
		return length >= N - 1U && !memcmp(data, prefix, N - 1U);
	}
	static bool Is_Priority(const char *data, unsigned length) {
		// Pair level-start memory with its cause even after the session cap.
		// EVA reloads and original death restarts take different paths.
		if (Starts_With(data, length, "A4 level preparation: ") ||
			Starts_With(data, length, "A4 campaign: original selection source=") ||
			Starts_With(data, length, "A4 load: pause request queued; original session cleanup required source=") ||
			Starts_With(data, length, "A4 pause: original death dialog ") ||
			Starts_With(data, length, "A4 player death: v=1 ") ||
			Starts_With(data, length, "A4 death: original popup active ") ||
			Starts_With(data, length, "A4 terminal menu: v=1 ") ||
			Starts_With(data, length, "A4 load row: v=1 ") ||
			Starts_With(data, length, "A4 load: suppressed duplicate list activation pause=") ||
			Starts_With(data, length, "A4 campaign-restart: original reload ")) return true;
		return Contains(data, length, "[LIFECYCLE]") || Contains(data, length, "FATAL") ||
			Contains(data, length, "crash") || Contains(data, length, "Teardown") ||
			Contains(data, length, "Overall:");
	}
	// Caller holds mutex_. Copies into the ring without blocking.
	bool Append_Locked(const char *data, unsigned length, bool wake = false) {
		const uint64_t used = enqueued_ - written_;
		if (Capacity < length || used + length > Capacity) {
			++dropped_;
			return false;
		}
		session_bytes_ += length;
		const uint32_t start = static_cast<uint32_t>(enqueued_ % Capacity);
		const uint32_t first = length < Capacity - start ? length : Capacity - start;
		memcpy(ring_ + start, data, first);
		if (length > first) memcpy(ring_, data + first, length - first);
		enqueued_ += length;
		// A holding writer polls the clock itself. Waking it for every line
		// would only cost the game thread a kernel call.
		if (wake || !holding_ || used + length >= Hold_Pressure) pthread_cond_signal(&data_);
		return true;
	}

public:

	// Writer-thread body. Written lines are synced within sync_interval_ms,
	// immediately when a Flush() is waiting.
	void Run(uint32_t sync_interval_ms, uint32_t batch_ms = 0U) {
		uint64_t last_sync_ms = Now_Ms();
		uint64_t pending_since = 0, urgent = 0;
		pthread_mutex_lock(&mutex_);
		while (!stop_) {
			// Producers may keep the ring nonempty indefinitely. Check durability
			// before draining another span, not only after the ring becomes empty.
			if (synced_ < written_ &&
				(synced_ < flush_target_ || (synced_ < checkpoint_ && checkpoint_ <= written_) ||
				 Now_Ms() - last_sync_ms >= Held_Or(sync_interval_ms))) {
				if (!Sync_Locked(last_sync_ms)) break;
				continue;
			}
			// A span can stop at the ring boundary in the middle of a line.
			// Insert a drop notice only after that line has finished.
			if (dropped_reported_ != dropped_ && (line_end_ || written_ == enqueued_)) {
				const uint64_t dropped = dropped_ - dropped_reported_;
				dropped_reported_ = dropped_;
				pthread_mutex_unlock(&mutex_);
				char note[96];
				const int count = Format_Drop_Note(note, sizeof(note), dropped);
				const bool ok = count > 0 && write_ != NULL &&
					write_(context_, note, static_cast<unsigned>(count));
				pthread_mutex_lock(&mutex_);
				if (!ok) { failed_ = true; break; }
				continue;
			}
			if (written_ != enqueued_) {
				// [written_, enqueued_) is never overwritten before written_
				// advances, so the contiguous span is written without a copy.
				const uint64_t available = enqueued_ - written_;
				// Never restart the batch when another producer wakes us.
				// Drain promptly under pressure, on Flush or before a sync.
				const bool held = Held();
				const uint32_t batch = held ? hold_ms_ : batch_ms;
				if (batch && available < (held ? Hold_Pressure : 16384U) &&
					flush_target_ <= synced_) {
					const uint64_t now = Now_Ms();
					const bool started = pending_since != 0U;
					if (!started) pending_since = now;
					uint64_t deadline = pending_since + batch;
					const uint64_t sync_due = last_sync_ms + (held ? hold_ms_ : sync_interval_ms);
					if (deadline > sync_due) deadline = sync_due;
					if (!started && now < deadline) ++batches_;
					// Keep explicit phase requests on the original short batch
					// even when they arrive during a longer background batch.
					if (checkpoint_ > synced_) {
						if (!urgent) urgent = now + 64U;
						if (deadline > urgent) deadline = urgent;
					}
					if (now < deadline) {
						uint64_t wait = deadline - now;
						if (held && Hold_Poll_Ms < wait) wait = Hold_Poll_Ms;
						holding_ = held;
						Timed_Wait(static_cast<uint32_t>(wait));
						holding_ = false;
						continue;
					}
				}
				pending_since = urgent = 0;
				const uint32_t start = static_cast<uint32_t>(written_ % Capacity);
				uint32_t length = available < Capacity - start ?
					static_cast<uint32_t>(available) : Capacity - start;
				pthread_mutex_unlock(&mutex_);
				const uint64_t begin = Now_Us();
				const bool ok = write_ != NULL && write_(context_, ring_ + start, length);
				const uint64_t elapsed = Now_Us() - begin;
				pthread_mutex_lock(&mutex_);
				write_us_ += elapsed;
				if (elapsed > peak_write_us_) peak_write_us_ = elapsed;
				if (!ok) { failed_ = true; break; }
				line_end_ = ring_[start + length - 1U] == '\n';
				written_ += length;
				++writes_;
				continue;
			}
			if (synced_ < written_) {
				const bool flush_waiting = synced_ < flush_target_;
				const uint64_t now = Now_Ms();
				const uint32_t interval = Held_Or(sync_interval_ms);
				if (!flush_waiting && now - last_sync_ms < interval) {
					uint64_t wait = interval - (now - last_sync_ms);
					if (interval != sync_interval_ms && wait > Hold_Poll_Ms) wait = Hold_Poll_Ms;
					Timed_Wait(static_cast<uint32_t>(wait));
					continue;
				}
				if (!Sync_Locked(last_sync_ms)) break;
				continue;
			}
			pthread_cond_wait(&data_, &mutex_);
		}
		running_ = false;
		pthread_cond_broadcast(&drained_);
		pthread_mutex_unlock(&mutex_);
	}

	void Stop() {
		pthread_mutex_lock(&mutex_);
		stop_ = true;
		pthread_cond_signal(&data_);
		pthread_mutex_unlock(&mutex_);
	}

	uint64_t Dropped() {
		pthread_mutex_lock(&mutex_);
		const uint64_t dropped = dropped_;
		pthread_mutex_unlock(&mutex_);
		return dropped;
	}

private:
	// Caller holds mutex_.
	bool Held() const {
		const uint32_t tick = last_frame_ms_.load(std::memory_order_relaxed);
		return hold_ms_ != 0U && tick != 0U &&
			static_cast<uint32_t>(Now_Ms()) - tick < Frame_Stall_Ms;
	}
	uint32_t Held_Or(uint32_t interval_ms) const { return Held() ? hold_ms_ : interval_ms; }

	// Called with mutex_ held. Only the writer advances written_.
	bool Sync_Locked(uint64_t &last_sync_ms) {
		const uint64_t target = written_;
		pthread_mutex_unlock(&mutex_);
		const uint64_t begin = Now_Us();
		const bool ok = sync_ != NULL && sync_(context_);
		const uint64_t end = Now_Us();
		last_sync_ms = end / 1000U;
		pthread_mutex_lock(&mutex_);
		sync_us_ += end - begin;
		if (end - begin > peak_sync_us_) peak_sync_us_ = end - begin;
		if (!ok) { failed_ = true; return false; }
		synced_ = target;
		++syncs_;
		pthread_cond_broadcast(&drained_);
		return true;
	}

	static int Format_Drop_Note(char *output, unsigned capacity, uint64_t dropped) {
		return Format_Count_Note(output, capacity,
			"[runtime-log] dropped lines while the writer was behind: ", dropped);
	}
	static int Format_Count_Note(char *output, unsigned capacity, const char *prefix, uint64_t dropped) {
		unsigned length = 0U;
		for (const char *p = prefix; *p != '\0' && length + 1U < capacity; ++p)
			output[length++] = *p;
		char digits[24];
		unsigned count = 0U;
		do {
			digits[count++] = static_cast<char>('0' + dropped % 10U);
			dropped /= 10U;
		} while (dropped != 0U && count < sizeof(digits));
		while (count != 0U && length + 2U < capacity) output[length++] = digits[--count];
		output[length++] = '\n';
		return static_cast<int>(length);
	}

	static uint64_t Now_Ms() { return Now_Us() / 1000U; }
	static uint64_t Now_Us() {
		struct timespec now;
		clock_gettime(CLOCK_MONOTONIC, &now);
		return static_cast<uint64_t>(now.tv_sec) * 1000000U +
			static_cast<uint64_t>(now.tv_nsec) / 1000U;
	}

	void Timed_Wait(uint32_t milliseconds) {
		struct timespec deadline;
		clock_gettime(CLOCK_REALTIME, &deadline);
		deadline.tv_sec += milliseconds / 1000U;
		deadline.tv_nsec += static_cast<long>(milliseconds % 1000U) * 1000000L;
		if (deadline.tv_nsec >= 1000000000L) {
			deadline.tv_nsec -= 1000000000L;
			++deadline.tv_sec;
		}
		pthread_cond_timedwait(&data_, &mutex_, &deadline);
	}

	pthread_mutex_t mutex_;
	pthread_cond_t data_;
	pthread_cond_t drained_;
	WriteSink write_;
	SyncSink sync_;
	void *context_;
	uint64_t enqueued_;
	uint64_t written_;
	uint64_t synced_;
	uint64_t flush_target_;
	uint64_t checkpoint_ = 0;
	unsigned writes_ = 0, syncs_ = 0, batches_ = 0;
	uint64_t write_us_ = 0, sync_us_ = 0, peak_write_us_ = 0, peak_sync_us_ = 0;
	uint64_t dropped_;
	uint64_t dropped_reported_;
	bool line_end_ = true;
	bool gave_up_ = false;
	uint64_t gave_up_written_ = 0, gave_up_synced_ = 0;
	uint64_t session_bytes_;
	uint64_t soft_cap_;
	KeptLine kept_ = NULL;
	const char *kept_names_ = "";
	uint64_t kept_share_ = 0U, kept_bytes_ = 0U;
	bool kept_ended_ = false;
	uint64_t reserve_;
	uint64_t suppressed_;
	uint64_t suppressed_reported_;
	uint32_t hold_ms_ = 0;
	std::atomic<uint32_t> last_frame_ms_{0};
	bool holding_ = false;
	bool truncated_;
	bool stop_;
	bool running_;
	bool failed_;
	char ring_[Capacity];
};

// Vita runtime log entry points (port/platform/vita/vita_platform.cpp).
// Returns false when the line must be written synchronously by the caller.
bool Renegade_Runtime_Log_Enqueue(const char *line, unsigned length);
// A live timeout must not trigger direct storage I/O. After a terminal
// failure the caller may sync its direct fallback, but still reports failure.
enum RenegadeRuntimeLogFlushResult {
	RENEGADE_LOG_DIRECT, RENEGADE_LOG_DURABLE, RENEGADE_LOG_INCOMPLETE, RENEGADE_LOG_FAILED
};
RenegadeRuntimeLogFlushResult Renegade_Runtime_Log_Flush();
bool Renegade_Runtime_Log_Request_Sync();
// Holds ordinary lines in memory while gameplay frames tick (0 disables).
void Renegade_Runtime_Log_Set_Frame_Hold(uint32_t hold_ms);
void Renegade_Runtime_Log_Frame_Tick();
RenegadeAsyncLogRing::Statistics Renegade_Runtime_Log_Statistics();

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
