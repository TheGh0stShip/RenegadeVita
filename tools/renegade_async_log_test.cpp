// Host contract for the background runtime-log writer ring.
#include <atomic>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <string>
#include <thread>
#include <vector>

#include "renegade_async_log.h"

namespace {

struct Sink {
	pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
	std::string written;
	size_t synced_bytes = 0U;
	unsigned syncs = 0U;
	std::atomic<bool> blocked{false};
	std::atomic<unsigned> write_delay_us{0U};
};

bool Write(void *context, const char *data, unsigned length)
{
	Sink &sink = *static_cast<Sink *>(context);
	while (sink.blocked.load()) std::this_thread::sleep_for(std::chrono::microseconds(200));
	if (sink.write_delay_us.load() != 0U)
		std::this_thread::sleep_for(std::chrono::microseconds(sink.write_delay_us.load()));
	pthread_mutex_lock(&sink.mutex);
	sink.written.append(data, length);
	pthread_mutex_unlock(&sink.mutex);
	return true;
}

bool Sync(void *context)
{
	Sink &sink = *static_cast<Sink *>(context);
	pthread_mutex_lock(&sink.mutex);
	sink.synced_bytes = sink.written.size();
	++sink.syncs;
	pthread_mutex_unlock(&sink.mutex);
	return true;
}

struct Writer {
	RenegadeAsyncLogRing *ring;
	uint32_t interval_ms;
	std::thread thread;
	void Start() {
		ring->Mark_Running();
		thread = std::thread([this]() { ring->Run(interval_ms); });
	}
	void Stop() { ring->Stop(); thread.join(); }
};

void Test_Order_Completeness_And_Flush()
{
	static RenegadeAsyncLogRing ring;
	Sink sink;
	sink.write_delay_us = 50U;
	ring.Configure(Write, Sync, &sink);
	Writer writer{&ring, 1000U, {}};
	writer.Start();
	const unsigned producers = 4U, lines = 2000U;
	std::vector<std::thread> threads;
	for (unsigned producer = 0U; producer < producers; ++producer) {
		threads.emplace_back([producer]() {
			for (unsigned line = 0U; line < lines; ++line) {
				char text[64];
				const int count = snprintf(text, sizeof(text), "p%u l%u\n", producer, line);
				while (!ring.Enqueue(text, static_cast<unsigned>(count)))
					std::this_thread::yield();
			}
		});
	}
	for (std::thread &thread : threads) thread.join();
	// Producers retried any drop above; account for the reported notes.
	ring.Flush();
	pthread_mutex_lock(&sink.mutex);
	const std::string written = sink.written;
	assert(sink.synced_bytes == written.size());
	pthread_mutex_unlock(&sink.mutex);
	std::vector<unsigned> next(producers, 0U);
	size_t offset = 0U;
	unsigned notes = 0U;
	while (offset < written.size()) {
		const size_t end = written.find('\n', offset);
		assert(end != std::string::npos);
		const std::string line = written.substr(offset, end - offset);
		offset = end + 1U;
		if (line.rfind("[runtime-log] dropped", 0) == 0) { ++notes; continue; }
		unsigned producer = 0U, number = 0U;
		assert(sscanf(line.c_str(), "p%u l%u", &producer, &number) == 2);
		assert(producer < producers && number == next[producer]);
		++next[producer];
	}
	for (unsigned producer = 0U; producer < producers; ++producer) assert(next[producer] == lines);
	assert(notes == 0U || ring.Dropped() != 0U);
	writer.Stop();
	// After the writer stops, Flush must not wait forever.
	ring.Flush();
}

void Test_Overflow_Never_Blocks_And_Is_Reported()
{
	static RenegadeAsyncLogRing ring;
	Sink sink;
	sink.blocked = true;
	ring.Configure(Write, Sync, &sink);
	Writer writer{&ring, 5U, {}};
	writer.Start();
	char line[1024];
	memset(line, 'x', sizeof(line));
	line[sizeof(line) - 1U] = '\n';
	unsigned accepted = 0U, dropped = 0U;
	const auto start = std::chrono::steady_clock::now();
	for (unsigned i = 0U; i < 1024U; ++i) {
		if (ring.Enqueue(line, sizeof(line))) ++accepted; else ++dropped;
	}
	const auto elapsed = std::chrono::steady_clock::now() - start;
	assert(std::chrono::duration_cast<std::chrono::milliseconds>(elapsed).count() < 500);
	assert(dropped != 0U && accepted >= RenegadeAsyncLogRing::Capacity / sizeof(line) - 16U);
	assert(!ring.Enqueue(line, RenegadeAsyncLogRing::Capacity + 1U));
	sink.blocked = false;
	const char tail[] = "tail line\n";
	while (!ring.Enqueue(tail, sizeof(tail) - 1U)) std::this_thread::yield();
	ring.Flush();
	pthread_mutex_lock(&sink.mutex);
	const std::string written = sink.written;
	pthread_mutex_unlock(&sink.mutex);
	const size_t note = written.find("[runtime-log] dropped lines while the writer was behind: ");
	assert(note != std::string::npos);
	assert(written.find("tail line\n") > note);
	assert(written.size() >= static_cast<size_t>(accepted) * sizeof(line));
	writer.Stop();
}

void Test_Sync_Cadence_Is_Bounded()
{
	static RenegadeAsyncLogRing ring;
	Sink sink;
	ring.Configure(Write, Sync, &sink);
	Writer writer{&ring, 100U, {}};
	writer.Start();
	for (unsigned i = 0U; i < 200U; ++i) {
		ring.Enqueue("trickle\n", 8U);
		std::this_thread::sleep_for(std::chrono::milliseconds(2));
	}
	std::this_thread::sleep_for(std::chrono::milliseconds(250));
	pthread_mutex_lock(&sink.mutex);
	const unsigned syncs = sink.syncs;
	const bool all_synced = sink.synced_bytes == sink.written.size() &&
		sink.written.size() == 200U * 8U;
	pthread_mutex_unlock(&sink.mutex);
	// ~400 ms of trickle at a 100 ms cadence: a handful of syncs, not 200,
	// and the quiet period syncs everything without an explicit flush.
	assert(syncs >= 2U && syncs <= 12U);
	assert(all_synced);
	writer.Stop();
}

void Test_Flush_Without_Writer_Returns()
{
	static RenegadeAsyncLogRing ring;
	ring.Flush();
	assert(ring.Enqueue("queued\n", 7U));
	ring.Flush();
}

void Test_Batched_Checkpoints()
{
	static RenegadeAsyncLogRing ring;
	Sink sink;
	ring.Configure(Write, Sync, &sink);
	assert(!ring.Request_Sync());
	sink.blocked = true;
	ring.Mark_Running();
	std::thread writer([&]() { ring.Run(10000U, 64U); });
	// Simulate the producer hanging immediately after the last phase.
	for (int i = 0; i < 120; ++i) {
		assert(ring.Enqueue("phase\n", 6));
		assert(ring.Request_Sync());
	}
	assert(!ring.Snapshot().synced);
	sink.blocked = false;
	for (int i = 0; i < 200 && ring.Snapshot().synced != 720; ++i)
		std::this_thread::sleep_for(std::chrono::milliseconds(10));
	const auto s = ring.Snapshot();
	assert(s.synced == 720 && s.written == 720 && s.enqueued == 720);
	assert(s.writes < 120 && s.syncs && s.batches && !s.drops && !s.failed);
	assert(ring.Enqueue("FATAL\n", 6));
	ring.Flush();
	assert(ring.Snapshot().synced == 726);
	ring.Stop();
	writer.join();
	assert(!ring.Request_Sync());
	assert(sink.written.substr(720) == "FATAL\n");
}

void Test_Intro_Hang_Between_Checkpoints()
{
	static RenegadeAsyncLogRing ring;
	Sink sink;
	ring.Configure(Write, Sync, &sink);
	ring.Mark_Running();
	std::thread writer([&]() { ring.Run(100U, 100U); });
	assert(ring.Enqueue("start\n", 6) && ring.Request_Sync());
	ring.Flush();
	// No further request or Flush. The producer stalls mid-frame.
	for (int i = 0; i < 4 * 62 + 1; ++i)
		assert(ring.Enqueue("phase\n", 6));
	for (int i = 0; i < 200 && ring.Snapshot().synced != 1500; ++i)
		std::this_thread::sleep_for(std::chrono::milliseconds(10));
	const auto s = ring.Snapshot();
	assert(s.synced == 1500 && !s.drops && !s.failed);
	ring.Stop();
	writer.join();
	assert(sink.written.size() == 1500);
}

void Test_Checkpoint_Shortens_Pending_Batch()
{
	static RenegadeAsyncLogRing ring;
	Sink sink;
	sink.write_delay_us = 3000;
	ring.Configure(Write, Sync, &sink);
	ring.Mark_Running();
	std::thread writer([&]() { ring.Run(10000U, 10000U); });
	assert(ring.Enqueue("ordinary\n", 9));
	for (int i = 0; i < 200 && !ring.Snapshot().batches; ++i)
		std::this_thread::sleep_for(std::chrono::milliseconds(5));
	assert(ring.Snapshot().batches && !ring.Snapshot().writes);
	assert(ring.Enqueue("phase\n", 6));
	assert(ring.Request_Sync());
	for (int i = 0; i < 200 && !ring.Snapshot().synced; ++i)
		std::this_thread::sleep_for(std::chrono::milliseconds(5));
	const auto s = ring.Snapshot();
	assert(s.synced == 15 && s.writes == 1 && s.syncs == 1);
	assert(s.write_us >= 3000 && s.write_us == s.peak_write_us);
	assert(s.sync_us == s.peak_sync_us);
	assert(ring.Enqueue("exit\n", 5));
	ring.Flush();
	const auto end = ring.Snapshot();
	assert(end.synced == 20 && end.write_us >= s.write_us + 3000);
	assert(end.sync_us >= end.peak_sync_us && end.syncs == 2);
	ring.Stop();
	writer.join();
	assert(sink.written == "ordinary\nphase\nexit\n");
}

void Test_Session_Cap_Truncates_In_Order()
{
	static RenegadeAsyncLogRing ring;
	Sink sink;
	ring.Set_Session_Cap(100U, 200U);
	ring.Configure(Write, Sync, &sink);
	Writer writer{&ring, 1000U, {}};
	writer.Start();
	for (unsigned i = 0U; i < 20U; ++i) assert(ring.Enqueue("filler-line\n", 12U));
	assert(ring.Enqueue("[LIFECYCLE] exit\n", 17U));
	assert(ring.Enqueue("noise\n", 6U));
	assert(ring.Enqueue("Overall: PASS\n", 14U));
	for (unsigned i = 0U; i < 40U; ++i) assert(ring.Enqueue("FATAL x\n", 8U));
	ring.Flush();
	writer.Stop();
	const std::string &w = sink.written;
	const size_t marker = w.find("TRUNCATED");
	assert(marker != std::string::npos && w.find("TRUNCATED", marker + 1U) == std::string::npos);
	assert(w.find("filler-line") < marker);
	assert(w.rfind("filler-line") < marker);
	assert(w.find("[LIFECYCLE] exit") > marker);
	assert(w.find("Overall: PASS") > w.find("[LIFECYCLE] exit"));
	assert(w.find("noise") == std::string::npos);
	assert(ring.Suppressed() > 1U);
	char expect[96];
	snprintf(expect, sizeof(expect), "suppressed lines past session cap: %llu\n",
		static_cast<unsigned long long>(ring.Suppressed()));
	assert(w.size() >= strlen(expect) && w.compare(w.size() - strlen(expect), std::string::npos, expect) == 0);
	assert(w.size() <= 100U + 200U + 200U);
}

} // namespace

int main()
{
	Test_Order_Completeness_And_Flush();
	Test_Overflow_Never_Blocks_And_Is_Reported();
	Test_Sync_Cadence_Is_Bounded();
	Test_Flush_Without_Writer_Returns();
	Test_Batched_Checkpoints();
	Test_Intro_Hang_Between_Checkpoints();
	Test_Checkpoint_Shortens_Pending_Batch();
	Test_Session_Cap_Truncates_In_Order();
	std::puts("Async runtime log ring host contract PASS");
	return 0;
}
