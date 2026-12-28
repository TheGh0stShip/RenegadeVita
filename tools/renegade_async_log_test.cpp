// Host contract for the background runtime-log writer ring.
#include <atomic>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <thread>
#include <vector>
#include <unistd.h>

#include "renegade_async_log.h"
#include "renegade_quiet_storage.h"
#include "kept_log_lines.h"

namespace {

struct Sink {
	pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
	std::string written;
	size_t synced_bytes = 0U;
	unsigned syncs = 0U;
	std::atomic<bool> blocked{false};
	std::atomic<bool> blocked_sync{false}, fail_write{false}, fail_sync{false};
	std::atomic<unsigned> entered_write{0}, entered_sync{0};
	std::atomic<unsigned> write_delay_us{0U};
};

bool Write(void *context, const char *data, unsigned length)
{
	Sink &sink = *static_cast<Sink *>(context);
	++sink.entered_write;
	while (sink.blocked.load()) std::this_thread::sleep_for(std::chrono::microseconds(200));
	if (sink.fail_write) return false;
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
	++sink.entered_sync;
	while (sink.blocked_sync) std::this_thread::sleep_for(std::chrono::microseconds(200));
	if (sink.fail_sync) return false;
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
	assert(ring.Flush());
	assert(ring.Enqueue("queued\n", 7U));
	assert(!ring.Flush());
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
	const char begin[] = "A4 level preparation: begin\n";
	const char complete[] = "A4 level preparation: complete\n";
	assert(ring.Enqueue(begin, sizeof(begin) - 1U));
	assert(ring.Enqueue(complete, sizeof(complete) - 1U));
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
	assert(marker < w.find(begin) && w.find(begin) < w.find(complete));
	assert(w.find(complete) < w.find("[LIFECYCLE] exit"));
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

void Test_Player_Reload_Records_After_Cap()
{
	static RenegadeAsyncLogRing ring;
	Sink sink;
	ring.Set_Session_Cap(12U, 2048U);
	ring.Configure(Write, Sync, &sink);
	Writer writer{&ring, 1000U, {}};
	writer.Start();
	auto log = [&](const char *line) { assert(ring.Enqueue(line, strlen(line))); };
	log("filler-line\n");
	log("ordinary frame\n");
	log("diagnostic: A4 campaign: original selection source=other\n");
	log("A4 pause: original EVA entered\n");
	const char *records[] = {
		"A4 load: pause request queued; original session cleanup required source=save\\check.sav\n",
		"A4 campaign: original selection source=save\\check.sav archive=M08.mix save=1 mix_valid=1\n",
		"A4 level preparation: begin owner=initial-load archive=M08.mix campaign=1\n",
		"[LIFECYCLE] MEMORY point=level-start mission=M08.mix frame=0\n",
		"A4 level preparation: complete owner=initial-load archive=M08.mix elapsed_us=123\n",
		"A4 player death: v=1 frame=600 player=17 death=1 destroyed=0 t_us=98642\n",
		"A4 death: original popup active dialogs=1 id=196; entering WWUI pump\n",
		"A4 pause: original death dialog entered; Combat suspended=1; retained WWUI owner\n",
		"A4 terminal menu: v=1 id=197 focus=1226 ready=1\n",
		"A4 load row: v=1 pause=1 active=1 ready=1 rows=5 row=1 slot=3\n",
		"A4 load: suppressed duplicate list activation pause=1\n",
		"A4 pause: original death dialog left; resumed=1 exit=0\n",
		"A4 campaign-restart: original reload begin map=M08.mix frame=1000\n",
		"A4 level preparation: begin owner=campaign-restart archive=M08.mix campaign=1\n",
		"[LIFECYCLE] MEMORY point=level-start mission=M08.mix frame=0\n",
		"A4 level preparation: complete owner=campaign-restart archive=M08.mix elapsed_us=123\n",
		"A4 campaign-restart: original reload returned map=M08.MIX; spawn/render unverified\n"
	};
	std::string expected;
	for (const char *record : records) {
		log(record);
		expected += record;
	}
	ring.Flush();
	writer.Stop();
	const auto marker = sink.written.find("TRUNCATED");
	assert(marker != std::string::npos && sink.written.find(expected, marker) != std::string::npos);
	assert(ring.Suppressed() == 3U && !ring.Dropped());
}

unsigned Count(const std::string &text, const char *word)
{
	unsigned count = 0U;
	for (size_t at = text.find(word); at != std::string::npos; at = text.find(word, at + 1U)) ++count;
	return count;
}

// Kept lines and priority lines cannot take each other's room.
void Test_Kept_Lines_Pass_The_Cap_From_Their_Own_Share()
{
	static RenegadeAsyncLogRing ring;
	Sink sink;
	ring.Set_Session_Cap(100U, 80U);
	ring.Set_Kept_Lines([](const char *data, unsigned length) {
		return length > 4U && memcmp(data, "keep", 4U) == 0; }, "words that start with keep", 100U);
	ring.Configure(Write, Sync, &sink);
	Writer writer{&ring, 1000U, {}};
	writer.Start();
	const auto log = [](const char *line) { assert(ring.Enqueue(line, static_cast<unsigned>(strlen(line)))); };
	for (unsigned i = 0U; i < 20U; ++i) log("filler-line\n");
	for (unsigned i = 0U; i < 5U; ++i) log("keep 456\n");		// 45 bytes
	log("noise\n");
	ring.Flush();
	assert(Count(sink.written, "[runtime-log] kept after the cap: words that start with keep\n") == 1U);
	assert(sink.written.find("TRUNCATED") < sink.written.find("kept after the cap"));
	assert(Count(sink.written, "keep 456\n") == 5U && Count(sink.written, "noise") == 0U);
	assert(Count(sink.written, "kept lines end here") == 0U);
	for (unsigned i = 0U; i < 20U; ++i) log("keep 456\n");
	ring.Flush();
	assert(Count(sink.written, "keep 456\n") == 11U);		// 99 of 100 bytes
	assert(Count(sink.written, "kept lines end here: their share is used up\n") == 1U);
	writer.Stop();
}

void Test_Kept_Lines_Leave_The_Reserve_Alone()
{
	static RenegadeAsyncLogRing ring;
	Sink sink;
	ring.Set_Session_Cap(100U, 400U);
	ring.Set_Kept_Lines([](const char *data, unsigned) { return data[0] == 'k'; }, "k", 2000U);
	ring.Configure(Write, Sync, &sink);
	Writer writer{&ring, 1000U, {}};
	writer.Start();
	for (unsigned i = 0U; i < 20U; ++i) assert(ring.Enqueue("filler-line\n", 12U));
	for (unsigned i = 0U; i < 100U; ++i) assert(ring.Enqueue("k 456789\n", 9U));
	assert(ring.Enqueue("[LIFECYCLE] exit\n", 17U));
	ring.Flush();
	writer.Stop();
	assert(Count(sink.written, "k 456789\n") == 100U && Count(sink.written, "[LIFECYCLE] exit\n") == 1U);
}

bool Kept(const char *line) { return RenegadeKeptLogLines::Keep(line, static_cast<unsigned>(strlen(line))); }

void Test_Which_Lines_Are_Kept()
{
	for (const char *line : {
		"[A3.5-dev424 input 5828] A4 physical input: watch enabled physical_uses=4\n",
		"[A3.5-dev424 input 5829] A4 physical input: used buttons=00004000 sticks=127/135/128/118 touch=0 physical_uses=1\n",
		"A4 campaign pilot: request mission=M13.mix assisted=1 latched=1 campaign=0\n",
		"[A3.5-dev424 pilot 132] A4 campaign pilot: begin mission=M13.mix goals=21 class=ASSISTED\n",
		"[A3.5-dev424 pilot 140] A4 campaign pilot: t=13.66 pos=-1.0,20.5,3.0 goal_begin 2 line=4 reach x #\n",
		"[A3.5-dev424 pilot 140] A4 campaign pilot: t=13.66 pos=-1.0,20.5,3.0 goal_done 1 reach x seconds=2.0\n",
		"[A3.5-dev424 pilot 140] A4 campaign pilot: t=13.66 pos=-1.0,20.5,3.0 assist teleport from 1.0,2.0,3.0 to 4.0,5.0,6.0 goal=3 reason=stuck\n",
		"[A3.5-dev424 pilot 140] A4 campaign pilot: t=13.66 pos=-1.0,20.5,3.0 assist skip goal=3 reach x\n",
		"A4 campaign pilot: restart restarts=1 restarting=0\n",
		"A4 campaign pilot: score screen confirmed frame=80\n",
		"[A3.5-dev424 pilot 1501] A4 campaign pilot: assist total teleports=0 skipped_goals=0 restored=150\n",
		"A4 campaign pilot: end reason=no_route mission=M03.mix goal=0/0\n",
		"A4 frames: w=39 n=120 avg=25871 max=117004 late=69/2\n",
		"Run recorder: still PASS n=3 file=run-20261224-101112/0003-M13-f000400-s0017-timer.bmp frame=400\n"}) assert(Kept(line));
	for (const char *line : {
		"[A3.5-dev424 pilot 140] A4 campaign pilot: t=13.66 pos=-1.0,20.5,3.0 status goal=1/21 reach x health=100/100\n",
		"[A3.5-dev424 pilot 140] A4 campaign pilot: t=13.66 pos=-1.0,20.5,3.0 engage id=7 preset=goal_done distance=3.0 health=50\n",
		"[A3.5-dev424 pilot 140] A4 campaign pilot: t=13.66 pos=-1.0,20.5,3.0 path_slow\n",
		"A4 campaign pilot: t=13.66", "A4 campaign pilot: t=13.66 pos=1", "A4 campaign pilot: t=1 pos=1 assis",
		"A4 mission progress: frame=600 star/pilot=1\n", "A4 physical input", "", "\n"}) assert(!Kept(line));
}

void Sleep_Ms(int ms) { std::this_thread::sleep_for(std::chrono::milliseconds(ms)); }

// Two seconds of play at the production cadence. Without the hold the card
// receives an append and a sync every second.
void Test_Frame_Hold_Keeps_Play_Off_The_Card()
{
	static RenegadeAsyncLogRing ring;
	Sink sink;
	ring.Configure(Write, Sync, &sink);
	ring.Set_Frame_Hold(Renegade_Quiet_Storage_Hold_Ms);
	// A line that may pass the cap is still an ordinary line for the card.
	ring.Set_Kept_Lines([](const char *data, unsigned) { return data[0] == 'f'; }, "frame");
	ring.Mark_Running();
	std::thread writer([&]() { ring.Run(100U); });
	// Before the first gameplay frame the ordinary cadence applies.
	std::string expected;
	const auto log = [&](const std::string &line) {
		assert(ring.Enqueue(line.data(), static_cast<unsigned>(line.size())));
		expected += line;
	};
	log("loading\n");
	for (int i = 0; i < 200 && ring.Snapshot().synced != expected.size(); ++i) Sleep_Ms(10);
	const auto loaded = ring.Snapshot();
	assert(loaded.synced == expected.size());
	for (int frame = 0; frame < 100; ++frame) {
		ring.Frame_Tick();
		log("frame " + std::to_string(frame) + "\n");
		Sleep_Ms(20);
	}
	auto s = ring.Snapshot();
	assert(s.writes == loaded.writes && s.syncs == loaded.syncs);
	// An important line brings everything before it along, in order.
	log("FATAL example\n");
	for (int i = 0; i < 100 && ring.Snapshot().synced != expected.size(); ++i) {
		ring.Frame_Tick();
		Sleep_Ms(10);
	}
	s = ring.Snapshot();
	assert(s.synced == expected.size() && s.writes == loaded.writes + 1U);
	// A first death notice must reach the card before the later popup,
	// even if ordinary play has a long hold and no explicit sync follows.
	log("A4 player death: v=1 frame=600 player=17 death=1 destroyed=0 t_us=98642\n");
	for (int i = 0; i < 100 && ring.Snapshot().synced != expected.size(); ++i) {
		ring.Frame_Tick();
		Sleep_Ms(10);
	}
	assert(ring.Snapshot().synced == expected.size());
	// Standby asks for a write while frames still arrive.
	log("before standby\n");
	assert(ring.Request_Sync());
	for (int i = 0; i < 100 && ring.Snapshot().synced != expected.size(); ++i) {
		ring.Frame_Tick();
		Sleep_Ms(10);
	}
	assert(ring.Snapshot().synced == expected.size());
	// A hang writes the held lines without any help from the game thread.
	ring.Frame_Tick();
	log("last line before a hang\n");
	for (int i = 0; i < 500 && ring.Snapshot().synced != expected.size(); ++i) Sleep_Ms(10);
	assert(ring.Snapshot().synced == expected.size());
	// An explicit flush never waits for the hold.
	ring.Frame_Tick();
	log("orderly exit\n");
	const auto start = std::chrono::steady_clock::now();
	ring.Flush();
	assert(std::chrono::steady_clock::now() - start < std::chrono::milliseconds(400));
	// Pressure drains the ring long before it can overflow.
	const std::string block(1023U, 'x');
	for (int i = 0; i < 400; ++i) {
		ring.Frame_Tick();
		log(block + "\n");
		if (i % 8 == 7) Sleep_Ms(1);
	}
	ring.Flush();
	assert(!ring.Dropped() && ring.Snapshot().synced == expected.size());
	ring.Stop();
	writer.join();
	assert(sink.written == expected && sink.synced_bytes == expected.size());
}

void Test_Frame_Hold_Expires()
{
	static RenegadeAsyncLogRing ring;
	Sink sink;
	ring.Configure(Write, Sync, &sink);
	ring.Set_Frame_Hold(700U);
	ring.Mark_Running();
	std::thread writer([&]() { ring.Run(50U); });
	std::string expected;
	for (int frame = 0; frame < 150; ++frame) {
		ring.Frame_Tick();
		const std::string line = std::to_string(frame) + "\n";
		assert(ring.Enqueue(line.data(), static_cast<unsigned>(line.size())));
		expected += line;
		Sleep_Ms(20);
	}
	// Three seconds with a 0.7 s hold.
	const auto s = ring.Snapshot();
	assert(s.syncs >= 2U && s.syncs <= 5U && s.enqueued - s.synced < s.enqueued / 2U);
	ring.Flush();
	ring.Stop();
	writer.join();
	assert(sink.written == expected);
}

void Test_Quiet_Storage_Flag()
{
	assert(Renegade_Quiet_Storage_Parse_Flag("RVQS1 1\n", 8U));
	assert(!Renegade_Quiet_Storage_Parse_Flag("RVQS1 0\n", 8U));
	// Only the exact enabling value delays a line. Everything else is prompt.
	assert(!Renegade_Quiet_Storage_Parse_Flag("RVQS1 1", 7U));
	assert(!Renegade_Quiet_Storage_Parse_Flag("RVQS1 1\r\n", 9U));
	assert(!Renegade_Quiet_Storage_Parse_Flag("RVQS1 2\n", 8U));
	assert(!Renegade_Quiet_Storage_Parse_Flag(NULL, 0U));
	assert(!Renegade_Quiet_Storage_Read_Flag_File("/nonexistent/quiet-storage-v1.flag"));
	// A package for players holds unless the file refuses it.
	assert(Renegade_Quiet_Storage_Read_Flag_File("/nonexistent/quiet-storage-v1.flag", true));
	const struct { const char *text; bool development, player; } files[] = {
		{"RVQS1 1\n", true, true}, {"RVQS1 0\n", false, false}, {"RVQS1 0", false, true}, {"", false, true},
	};
	for (const auto &file : files) {
		char path[] = "/tmp/renegade-quiet-XXXXXX";
		const int handle = mkstemp(path);
		assert(handle >= 0 && write(handle, file.text, strlen(file.text)) == ssize_t(strlen(file.text)));
		close(handle);
		assert(Renegade_Quiet_Storage_Read_Flag_File(path) == file.development);
		assert(Renegade_Quiet_Storage_Read_Flag_File(path, true) == file.player);
		remove(path);
	}
}

struct GatedSink {
	std::string written;
	std::atomic<int> permits{0}, entered{0}, notices{0};
};
bool Gated_Write(void *context, const char *data, unsigned length)
{
	GatedSink &sink = *static_cast<GatedSink *>(context);
	const int number = ++sink.entered;
	while (sink.permits.load() < number)
		std::this_thread::sleep_for(std::chrono::microseconds(100));
	sink.written.append(data, length);
	if (length >= 15U && !memcmp(data, "[runtime-log] d", 15U)) ++sink.notices;
	return true;
}
bool Gated_Sync(void *) { return true; }

void Test_Wrapped_Line_Precedes_Drop_Notice()
{
	static RenegadeAsyncLogRing ring;
	GatedSink sink;
	constexpr unsigned line_size = 100U;
	static_assert(RenegadeAsyncLogRing::Capacity % line_size != 0U, "line must wrap");
	ring.Configure(Gated_Write, Gated_Sync, &sink);
	Writer writer{&ring, 5U, {}};
	writer.Start();
	unsigned sent = 0U;
	const auto send = [&]() {
		char line[line_size + 1U];
		std::snprintf(line, sizeof(line), "%08u", sent);
		std::memset(line + 8, 'x', line_size - 9U);
		line[line_size - 1U] = '\n';
		if (!ring.Enqueue(line, line_size)) return false;
		++sent;
		return true;
	};
	const auto await_count = [](const std::atomic<int> &count, int target) {
		const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
		while (count.load() < target && std::chrono::steady_clock::now() < deadline)
			std::this_thread::sleep_for(std::chrono::microseconds(100));
		assert(count.load() >= target);
	};
	assert(send());
	await_count(sink.entered, 1);
	while ((sent + 1U) * line_size <= RenegadeAsyncLogRing::Capacity) assert(send());
	sink.permits = 1;
	await_count(sink.entered, 2);
	assert(send());
	sink.permits = 2;
	await_count(sink.entered, 3); // first span of the wrapped line is blocked
	while (send()) {}
	sink.permits = 1000000;
	ring.Flush();
	// Flush targets queued data. Let the pending notice finish before stopping.
	await_count(sink.notices, 1);
	writer.Stop();
	unsigned lines = 0, notices = 0;
	for (size_t at = 0; at < sink.written.size();) {
		const size_t end = sink.written.find('\n', at);
		assert(end != std::string::npos);
		const std::string line = sink.written.substr(at, end - at);
		at = end + 1U;
		if (line.rfind("[runtime-log] dropped", 0) == 0) { ++notices; continue; }
		char number[9];
		std::snprintf(number, sizeof(number), "%08u", lines++);
		assert(line.size() == line_size - 1U && line.compare(0, 8, number) == 0);
	}
	assert(lines == sent && notices == 1);
}

void Test_Flush_Timeout_And_Failure()
{
	for (bool at_sync : {false, true}) {
		RenegadeAsyncLogRing ring;
		Sink sink;
		sink.blocked = !at_sync;
		sink.blocked_sync = at_sync;
		sink.fail_write = !at_sync;
		sink.fail_sync = at_sync;
		ring.Configure(Write, Sync, &sink);
		Writer writer{&ring, 1U, {}};
		writer.Start();
		assert(ring.Enqueue("fail\n", 5));
		std::atomic<bool> entered{false}, result{true};
		std::thread waiter([&] { entered = true; result = ring.Flush(1000); });
		while (!entered) std::this_thread::yield();
		std::this_thread::sleep_for(std::chrono::milliseconds(10));
		sink.blocked = sink.blocked_sync = false;
		waiter.join();
		assert(!result && ring.Failed());
		writer.Stop();
		assert(!ring.Flush(100));
	}
	for (bool at_sync : {false, true}) {
		for (bool fail : {false, true}) {
			RenegadeAsyncLogRing ring;
			Sink sink;
			sink.blocked = !at_sync;
			sink.blocked_sync = at_sync;
			sink.fail_write = fail && !at_sync;
			sink.fail_sync = fail && at_sync;
			ring.Configure(Write, Sync, &sink);
			Writer writer{&ring, 1U, {}};
			writer.Start();
			assert(ring.Enqueue("one\n", 4));
			const auto wait = [](const auto &ready) {
				const auto end = std::chrono::steady_clock::now() + std::chrono::seconds(3);
				while (!ready() && std::chrono::steady_clock::now() < end)
					std::this_thread::sleep_for(std::chrono::milliseconds(1));
				assert(ready());
			};
			wait([&] { return at_sync ? sink.entered_sync.load() != 0 : sink.entered_write.load() != 0; });
			const auto began = std::chrono::steady_clock::now();
			assert(!ring.Flush(50));
			assert(std::chrono::steady_clock::now() - began >= std::chrono::milliseconds(45));
			assert(std::chrono::steady_clock::now() - began < std::chrono::seconds(1));
			assert(!ring.Failed() && ring.Snapshot().enqueued == 4 && ring.Snapshot().synced < 4);
			const auto retry = std::chrono::steady_clock::now();
			for (int n = 0; n < 5; ++n) assert(!ring.Flush(1000));
			assert(std::chrono::steady_clock::now() - retry < std::chrono::milliseconds(100));
			sink.blocked = sink.blocked_sync = false;
			wait([&] { return fail ? ring.Failed() : ring.Snapshot().synced == 4; });
			assert(ring.Flush(100) == !fail);
			if (!fail) {
				assert(ring.Enqueue("two\n", 4) && ring.Flush(1000));
				assert(sink.written == "one\ntwo\n");
			}
			writer.Stop();
			assert(ring.Flush(100) == !fail);
		}
	}
}

} // namespace

int main()
{
	Test_Wrapped_Line_Precedes_Drop_Notice();
	Test_Flush_Timeout_And_Failure();
	Test_Quiet_Storage_Flag();
	Test_Frame_Hold_Keeps_Play_Off_The_Card();
	Test_Frame_Hold_Expires();
	Test_Order_Completeness_And_Flush();
	Test_Overflow_Never_Blocks_And_Is_Reported();
	Test_Sync_Cadence_Is_Bounded();
	Test_Flush_Without_Writer_Returns();
	Test_Batched_Checkpoints();
	Test_Intro_Hang_Between_Checkpoints();
	Test_Checkpoint_Shortens_Pending_Batch();
	Test_Session_Cap_Truncates_In_Order();
	Test_Player_Reload_Records_After_Cap();
	Test_Kept_Lines_Pass_The_Cap_From_Their_Own_Share();
	Test_Kept_Lines_Leave_The_Reserve_Alone();
	Test_Which_Lines_Are_Kept();
	std::puts("Async runtime log ring host contract PASS");
	return 0;
}
