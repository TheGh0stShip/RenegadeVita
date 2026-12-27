// Background flight-recorder flushing must persist exactly what synchronous
// flushing persists, while recording continues concurrently.
#include "a35_campaign_flight_recorder.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include <atomic>
#include <map>
#include <string>
#include <thread>

namespace {

std::string Read(const std::string &path)
{
	std::string contents;
	FILE *file = fopen(path.c_str(), "rb");
	if (file == NULL) return contents;
	char buffer[4096];
	size_t count = 0U;
	while ((count = fread(buffer, 1U, sizeof(buffer), file)) != 0U) contents.append(buffer, count);
	fclose(file);
	return contents;
}

unsigned Lines(const std::string &text)
{
	unsigned count = 0U;
	for (char c : text) count += c == '\n' ? 1U : 0U;
	return count;
}

// Maps each CSV data row to its frame number (fifth column).
std::map<unsigned, std::string> Rows(const std::string &csv)
{
	std::map<unsigned, std::string> rows;
	size_t offset = csv.find('\n');
	while (offset != std::string::npos && offset + 1U < csv.size()) {
		const size_t end = csv.find('\n', offset + 1U);
		const std::string row = csv.substr(offset + 1U, end - offset - 1U);
		size_t column = 0U;
		for (unsigned comma = 0U; comma < 4U && column != std::string::npos; ++comma)
			column = row.find(',', column + (comma != 0U ? 1U : 0U));
		if (column != std::string::npos)
			rows[static_cast<unsigned>(strtoul(row.c_str() + column + 1U, NULL, 10))] = row;
		offset = end;
	}
	return rows;
}

bool Check(bool condition, const char *step)
{
	if (!condition) fprintf(stderr, "background flight flush test failed: %s\n", step);
	return condition;
}

void Record_Session(const char *directory, bool background, unsigned frames)
{
	A35_Campaign_Flight_Set_Background_Flush(background);
	A35_Campaign_Flight_Reset("candidate-B", directory, "", "M01.mix", "M01.mix", false);
	for (unsigned index = 1U; index <= frames; ++index) {
		A31FrameTelemetry frame = {};
		frame.frame_index = index;
		frame.monotonic_us = index * 16667ULL;
		frame.frame_time_us = 16667U + (index % 7U) * 1000U;
		A35CampaignFlightRenderState render = {};
		render.mesh_submissions = index % 13U;
		A35CampaignFlightAudioState audio = {};
		audio.active_samples = index % 5U;
		A35_Campaign_Flight_Record_Frame(frame, render, audio);
		char line[64];
		const int count = snprintf(line, sizeof(line), "log line %u\n", index);
		A35_Campaign_Flight_Record_Log_Line(line, static_cast<unsigned>(count));
		if (index % 17U == 0U) {
			A35_Campaign_Flight_Record_Event("test", "tick", index, index * 16667ULL, "detail");
		}
		// Checkpoints arrive while the previous background flush may still run.
		if (index % 120U == 0U) A35_Campaign_Flight_Flush("checkpoint");
		if (index % 333U == 0U) A35_Campaign_Flight_Flush("slow-frame-over-250ms");
	}
	A35_Campaign_Flight_Flush("final");
	A35_Campaign_Flight_Shutdown();
}

// Play may ask for sidecar writes on every checkpoint, conversation step and
// slow frame. With the interval set only the first one reaches the card, and
// the exit snapshot is still the complete one.
bool Spaced_Gameplay_Flushes()
{
	char every_dir[] = "/tmp/renegade-flight-every-XXXXXX";
	char spaced_dir[] = "/tmp/renegade-flight-spaced-XXXXXX";
	if (!Check(mkdtemp(every_dir) != NULL && mkdtemp(spaced_dir) != NULL, "spaced directories"))
		return false;
	Record_Session(every_dir, false, 3000U);
	A35_Campaign_Flight_Set_Gameplay_Flush_Interval(3600000U);
	A35_Campaign_Flight_Set_Background_Flush(false);
	A35_Campaign_Flight_Reset("candidate-B", spaced_dir, "", "M01.mix", "M01.mix", false);
	// Each request has a new frame and a new event to write. Play leaves the
	// summary alone, so only the two files it adds to can show a write.
	const auto files = [&] {
		std::string all;
		for (const char *name : {"/campaign-flight-frames.csv", "/campaign-flight-events.jsonl",
			"/campaign-flight-summary.json"}) all += Read(std::string(spaced_dir) + name) + "|";
		return all;
	};
	unsigned recorded = 0U;
	const auto wrote = [&](const char *reason) {
		A31FrameTelemetry frame = {};
		frame.frame_index = ++recorded;
		A35_Campaign_Flight_Record_Frame(frame, A35CampaignFlightRenderState(), A35CampaignFlightAudioState());
		A35_Campaign_Flight_Record_Event("test", "tick", recorded, recorded, "detail");
		const std::string before = files();
		return A35_Campaign_Flight_Flush(reason) && files() != before;
	};
	if (!Check(wrote("level-load-begin") && wrote("level-load-post-process"), "load flushes")) return false;
	if (!Check(!wrote("checkpoint") && !wrote("mission-progress-change") &&
		!wrote("slow-frame-over-250ms"), "gameplay flushes deferred")) return false;
	// Frames and events wait for themselves only. The frequent checkpoints do
	// not take the turn of the events.
	A35_Campaign_Flight_Set_Gameplay_Flush_Interval(200U);
	usleep(250000U);
	if (!Check(wrote("checkpoint") && wrote("mission-progress-change") && !wrote("checkpoint") &&
		!wrote("slow-frame-over-250ms"), "each file has its own interval")) return false;
	A35_Campaign_Flight_Set_Gameplay_Flush_Interval(3600000U);
	if (!Check(wrote("level-load-failed") && wrote("best-effort-fatal-snapshot") &&
		wrote("pre-clean-exit"), "failure and exit flushes")) return false;
	A35_Campaign_Flight_Shutdown();
	Record_Session(spaced_dir, false, 3000U);
	A35_Campaign_Flight_Set_Gameplay_Flush_Interval(0U);
	const std::string frames = Read(std::string(every_dir) + "/campaign-flight-frames.csv");
	if (!Check(!frames.empty() &&
		frames == Read(std::string(spaced_dir) + "/campaign-flight-frames.csv"), "spaced frames")) return false;
	// Frequent writes append between ring boundaries and can keep more than one
	// ring. The single exit write holds exactly the newest 768 lines.
	const std::string frequent = Read(std::string(every_dir) + "/campaign-flight-log-tail.txt");
	const std::string tail = Read(std::string(spaced_dir) + "/campaign-flight-log-tail.txt");
	if (!Check(Lines(tail) == 768U && frequent.size() >= tail.size() &&
		frequent.compare(frequent.size() - tail.size(), std::string::npos, tail) == 0, "spaced log tail"))
		return false;
	return Check(Lines(Read(std::string(every_dir) + "/campaign-flight-events.jsonl")) ==
		Lines(Read(std::string(spaced_dir) + "/campaign-flight-events.jsonl")), "spaced events");
}

const char *const kFiles[] = { "/campaign-flight-events.jsonl", "/campaign-flight-frames.csv",
	"/campaign-flight-log-tail.txt", "/campaign-flight-summary.json" };

struct Files {
	std::string text[4];
	ino_t node[4] = {};
	explicit Files(const std::string &folder)
	{
		for (unsigned i = 0U; i < 4U; ++i) {
			struct stat status = {};
			if (stat((folder + kFiles[i]).c_str(), &status) == 0) node[i] = status.st_ino;
			text[i] = Read(folder + kFiles[i]);
		}
	}
	unsigned Present() const { return !!node[0] + !!node[1] + !!node[2] + !!node[3]; }
};

void Play(unsigned &index, unsigned frames)
{
	for (const unsigned end = index + frames; index < end;) {
		++index;
		A31FrameTelemetry frame = {};
		frame.frame_index = index;
		frame.monotonic_us = index * 16667ULL;
		A35_Campaign_Flight_Record_Frame(frame, A35CampaignFlightRenderState(), A35CampaignFlightAudioState());
		A35_Campaign_Flight_Record_Log_Line("line\n", 5U);
		if (index % 5U == 0U) A35_Campaign_Flight_Record_Event("test", "tick", index, index, "detail");
	}
}

// Each request of play adds to the end of one file and leaves the others
// alone, also after the rings have come round. The exit then writes the bundle
// that its reader expects, whether or not the last frame was already saved.
bool Play_Appends_To_One_File()
{
	for (const unsigned rest : {0U, 7U}) {
		char folder[] = "/tmp/renegade-flight-one-XXXXXX";
		if (!Check(mkdtemp(folder) != NULL, "one file directory")) return false;
		A35_Campaign_Flight_Set_Background_Flush(false);
		A35_Campaign_Flight_Reset("candidate-B", folder, "", "M01.mix", "M01.mix", false);
		A35_Campaign_Flight_Flush("level-load-post-process");
		unsigned index = 0U;
		const struct { const char *reason; unsigned file; } requests[] = {
			{"mission-progress-change", 0U}, {"slow-frame-over-250ms", 0U}, {"checkpoint", 1U} };
		for (unsigned round = 0U; round < 50U; ++round) {
			for (const auto &request : requests) {
				Play(index, 40U);
				const Files before(folder);
				if (!Check(A35_Campaign_Flight_Flush(request.reason), "play write")) return false;
				const Files after(folder);
				for (unsigned i = 0U; i < 4U; ++i) {
					if (!Check(before.node[i] != 0U && before.node[i] == after.node[i], "no file is made anew") ||
						!Check(i == request.file ? after.text[i].size() > before.text[i].size() &&
							after.text[i].compare(0U, before.text[i].size(), before.text[i]) == 0 :
							after.text[i] == before.text[i], "one file grows, the others stay")) return false;
				}
			}
		}
		Play(index, rest);
		// Nothing was lost on the way: a crash here leaves every saved frame.
		const std::map<unsigned, std::string> rows = Rows(Read(std::string(folder) + kFiles[1]));
		if (!Check(rows.size() == 6000U && rows.begin()->first == 1U &&
			Lines(Read(std::string(folder) + kFiles[0])) >= 1190U, "play keeps all frames and events")) return false;
		A35_Campaign_Flight_Flush("final");
		const Files closed(folder);
		if (!Check(Lines(closed.text[1]) == 4097U && Rows(closed.text[1]).rbegin()->first == index &&
			closed.text[3].find("\"frames_recorded\":4096") != std::string::npos &&
			Lines(closed.text[2]) == 768U, "exit bundle")) return false;
		A35_Campaign_Flight_Shutdown();
	}
	return true;
}

// A package for players: loading and play write nothing. Exit, failure and
// standby still leave the whole bundle.
bool Player_Package_Writes_Only_When_Needed()
{
	A35_Campaign_Flight_Set_Writes_During_Play(false);
	for (const bool background : {false, true}) {
		for (const char *needed : {"final", "pre-clean-exit", "best-effort-fatal-snapshot", "level-load-failed", "standby"}) {
			char folder[] = "/tmp/renegade-flight-player-XXXXXX";
			if (!Check(mkdtemp(folder) != NULL, "player directory")) return false;
			A35_Campaign_Flight_Set_Background_Flush(background);
			A35_Campaign_Flight_Reset("candidate-B", folder, "", "M01.mix", "M01.mix", false);
			unsigned index = 0U;
			for (const char *reason : {"level-load-begin", "level-load-heartbeat", "level-load-post-process",
				"checkpoint", "mission-progress-change", "slow-frame-over-250ms"}) {
				Play(index, 200U);
				if (!Check(A35_Campaign_Flight_Flush(reason), "accepted request")) return false;
			}
			A35_Campaign_Flight_Wait_For_Background_Flush();
			if (!Check(Files(folder).Present() == 0U, "no file before it is needed")) return false;
			if (background && strcmp(needed, "standby") == 0) {
				if (!Check(A35_Campaign_Flight_Request_Standby_Flush(), "standby request")) return false;
			} else {
				A35_Campaign_Flight_Flush(needed);
			}
			A35_Campaign_Flight_Wait_For_Background_Flush();
			const Files written(folder);
			if (!Check(written.Present() == 4U && Lines(written.text[1]) == 1201U &&
				written.text[3].find(std::string("\"reason\":\"") + needed + "\"") != std::string::npos,
				"whole bundle when needed")) return false;
			A35_Campaign_Flight_Shutdown();
		}
	}
	A35_Campaign_Flight_Set_Writes_During_Play(true);
	return true;
}

// Play goes on for some frames after the standby request. Its next checkpoint
// must not turn the request for all four files into one for the frames only.
bool Checkpoint_Does_Not_Narrow_Standby()
{
	char folder[] = "/tmp/renegade-flight-standby-XXXXXX";
	if (!Check(mkdtemp(folder) != NULL, "standby directory")) return false;
	A35_Campaign_Flight_Set_Background_Flush(true);
	A35_Campaign_Flight_Reset("candidate-B", folder, "", "M01.mix", "M01.mix", false);
	A35_Campaign_Flight_Flush("level-load-post-process");
	unsigned index = 0U;
	for (unsigned round = 0U; round < 100U; ++round) {
		A35_Campaign_Flight_Flush("level-load-heartbeat");
		A35_Campaign_Flight_Wait_For_Background_Flush();
		Play(index, 10U);
		if (!Check(A35_Campaign_Flight_Request_Standby_Flush(), "standby request")) return false;
		A35_Campaign_Flight_Flush("checkpoint");
		A35_Campaign_Flight_Wait_For_Background_Flush();
		if (!Check(Read(std::string(folder) + kFiles[3]).find("\"reason\":\"standby\"") != std::string::npos,
			"standby writes all files")) return false;
	}
	A35_Campaign_Flight_Shutdown();
	return true;
}

// Nor may it put off a death or a mission end that waits to be written.
bool Checkpoint_Does_Not_Replace_A_Mission_End()
{
	char folder[] = "/tmp/renegade-flight-end-XXXXXX";
	if (!Check(mkdtemp(folder) != NULL, "mission end directory")) return false;
	A35_Campaign_Flight_Set_Background_Flush(true);
	A35_Campaign_Flight_Reset("candidate-B", folder, "", "M01.mix", "M01.mix", false);
	A35_Campaign_Flight_Flush("level-load-post-process");
	A35_Campaign_Flight_Wait_For_Background_Flush();
	for (unsigned round = 1U; round <= 200U; ++round) {
		char name[32];
		snprintf(name, sizeof(name), "won-%u-", round);
		A35_Campaign_Flight_Record_Event("mission", name, round, round, "M01.mix");
		A35_Campaign_Flight_Flush("mission-end");
		A35_Campaign_Flight_Flush("checkpoint");
		A35_Campaign_Flight_Wait_For_Background_Flush();
		if (!Check(Read(std::string(folder) + kFiles[0]).find(name) != std::string::npos,
			"mission end is written")) return false;
	}
	A35_Campaign_Flight_Shutdown();
	return true;
}

// A long mission may pass with checkpoints only. No event is overwritten in
// the ring before it is in the file.
bool Checkpoints_Save_A_Filling_Event_Ring()
{
	char folder[] = "/tmp/renegade-flight-ring-XXXXXX";
	if (!Check(mkdtemp(folder) != NULL, "event ring directory")) return false;
	A35_Campaign_Flight_Set_Background_Flush(false);
	A35_Campaign_Flight_Reset("candidate-B", folder, "", "M01.mix", "M01.mix", false);
	A35_Campaign_Flight_Flush("level-load-post-process");
	unsigned index = 0U;
	for (unsigned round = 0U; round < 200U; ++round) {
		Play(index, 120U);	// 24 events
		A35_Campaign_Flight_Flush("checkpoint");
	}
	A35_Campaign_Flight_Flush("mission-end");
	A35_Campaign_Flight_Flush("checkpoint");
	const bool complete = Check(Lines(Read(std::string(folder) + kFiles[0])) == 4801U, "all events are kept") &&
		Check(Rows(Read(std::string(folder) + kFiles[1])).size() == 24000U, "all frames are kept");
	A35_Campaign_Flight_Shutdown();
	return complete;
}

// An objective comes while its write is still held back. After the interval the
// first checkpoint writes the frames, the next one must bring the events.
bool Held_Events_Follow_With_A_Checkpoint()
{
	char folder[] = "/tmp/renegade-flight-held-XXXXXX";
	if (!Check(mkdtemp(folder) != NULL, "held events directory")) return false;
	A35_Campaign_Flight_Set_Background_Flush(false);
	A35_Campaign_Flight_Set_Gameplay_Flush_Interval(2000U);	// far longer than the calls below take
	A35_Campaign_Flight_Reset("candidate-B", folder, "", "M01.mix", "M01.mix", false);
	A35_Campaign_Flight_Flush("level-load-post-process");
	const std::string events = std::string(folder) + kFiles[0], frames = std::string(folder) + kFiles[1];
	unsigned index = 0U;
	Play(index, 10U);
	A35_Campaign_Flight_Record_Event("mission", "objective-held", 1U, 1U, "M01.mix");
	A35_Campaign_Flight_Flush("mission-progress-change");
	A35_Campaign_Flight_Flush("checkpoint");
	bool ok = Check(Read(events).find("objective-held") == std::string::npos, "the write is held back");
	usleep(2100000U);
	A35_Campaign_Flight_Flush("checkpoint");
	ok = Check(Rows(Read(frames)).size() == 10U, "the first checkpoint writes the frames") && ok;
	A35_Campaign_Flight_Flush("checkpoint");
	const std::string brought = Read(events);
	ok = Check(brought.find("objective-held") != std::string::npos, "the next one brings the events") && ok;
	A35_Campaign_Flight_Record_Event("mission", "later", 2U, 2U, "M01.mix");
	A35_Campaign_Flight_Flush("checkpoint");
	ok = Check(Read(events) == brought, "and only once") && ok;
	A35_Campaign_Flight_Set_Gameplay_Flush_Interval(0U);
	A35_Campaign_Flight_Shutdown();
	return ok;
}

// The home button is pressed while the game writes the end of the session. Two
// writers would mix their rows in the same files.
bool Standby_During_The_Last_Write()
{
	A35_Campaign_Flight_Set_Background_Flush(true);
	unsigned met = 0U;
	for (unsigned round = 0U; round < 10U; ++round) {
		char folder[] = "/tmp/renegade-flight-last-XXXXXX";
		if (!Check(mkdtemp(folder) != NULL, "last write directory")) return false;
		A35_Campaign_Flight_Reset("candidate-B", folder, "", "M01.mix", "M01.mix", false);
		unsigned index = 0U;
		Play(index, 1000U);
		A35_Campaign_Flight_Flush("level-load-post-process");
		A35_Campaign_Flight_Wait_For_Background_Flush();
		Play(index, 2000U);
		const std::string frames = std::string(folder) + kFiles[1];
		struct stat status = {};
		if (!Check(stat(frames.c_str(), &status) == 0, "first frames")) return false;
		const off_t complete = status.st_size;
		std::atomic<bool> watching(false), over(false);
		std::thread power([&] {
			// The last write makes the file anew, so it is gone or short now.
			while (!over) {
				struct stat now = {};
				const bool writing = stat(frames.c_str(), &now) != 0 || now.st_size < complete;
				watching = true;
				if (!writing) continue;
				A35_Campaign_Flight_Request_Standby_Flush();
				if (!over) ++met;
				return;
			}
		});
		while (!watching) usleep(100U);
		A35_Campaign_Flight_Flush("final");
		over = true;
		power.join();
		A35_Campaign_Flight_Wait_For_Background_Flush();
		const Files closed(folder);
		const std::map<unsigned, std::string> rows = Rows(closed.text[1]);
		if (!Check(Lines(closed.text[1]) == 3001U && rows.size() == 3000U && rows.begin()->first == 1U &&
				rows.rbegin()->first == index, "every frame once, in whole rows") ||
			!Check(closed.text[3].substr(closed.text[3].size() - 3U) == "\n}\n", "whole summary of the end"))
			return false;
		A35_Campaign_Flight_Shutdown();
		for (const char *name : kFiles) remove((std::string(folder) + name).c_str());
		rmdir(folder);
	}
	return Check(met != 0U, "standby came during the last write");
}

} // namespace

int main()
{
	if (!Play_Appends_To_One_File() || !Player_Package_Writes_Only_When_Needed() ||
		!Checkpoint_Does_Not_Narrow_Standby() || !Checkpoint_Does_Not_Replace_A_Mission_End() ||
		!Checkpoints_Save_A_Filling_Event_Ring() || !Held_Events_Follow_With_A_Checkpoint() ||
		!Standby_During_The_Last_Write()) return 1;
	if (!Spaced_Gameplay_Flushes()) return 1;
	char background_dir[] = "/tmp/renegade-flight-background-XXXXXX";
	char sync_dir[] = "/tmp/renegade-flight-sync-XXXXXX";
	if (!Check(mkdtemp(background_dir) != NULL && mkdtemp(sync_dir) != NULL, "directories"))
		return 1;
	// More frames than the ring holds forces full-ring replacement passes.
	const unsigned frames = 9000U;
	Record_Session(background_dir, true, frames);
	Record_Session(sync_dir, false, frames);
	// Coalesced background snapshots may cross the 4096-frame ring boundary at
	// a different checkpoint, so the retained window can start elsewhere. Every
	// retained row must still match the synchronous row for that frame, rows
	// must be contiguous, end at the last frame and cover the whole ring.
	const std::map<unsigned, std::string> background_rows =
		Rows(Read(std::string(background_dir) + "/campaign-flight-frames.csv"));
	const std::map<unsigned, std::string> sync_rows =
		Rows(Read(std::string(sync_dir) + "/campaign-flight-frames.csv"));
	if (!Check(!background_rows.empty() && background_rows.rbegin()->first == frames &&
		sync_rows.rbegin()->first == frames, "rows end at the last frame")) return 1;
	if (!Check(background_rows.size() >= 4096U, "ring coverage")) return 1;
	unsigned expected = background_rows.begin()->first;
	for (const auto &row : background_rows) {
		if (!Check(row.first == expected++, "contiguous rows")) return 1;
		const auto match = sync_rows.find(row.first);
		if (match != sync_rows.end() &&
			!Check(match->second == row.second, "row content")) return 1;
	}
	const std::string tail_background = Read(std::string(background_dir) +
		"/campaign-flight-log-tail.txt");
	const std::string tail_sync = Read(std::string(sync_dir) + "/campaign-flight-log-tail.txt");
	if (!Check(!tail_background.empty() &&
		tail_background.substr(tail_background.size() - 15U) ==
			tail_sync.substr(tail_sync.size() - 15U), "log tail ends identically")) return 1;
	const std::string events_background = Read(std::string(background_dir) +
		"/campaign-flight-events.jsonl");
	const std::string events_sync = Read(std::string(sync_dir) + "/campaign-flight-events.jsonl");
	if (!Check(Lines(events_background) == Lines(events_sync) &&
		Lines(events_background) != 0U, "event line count")) return 1;
	const std::string summary = Read(std::string(background_dir) + "/campaign-flight-summary.json");
	if (!Check(summary.find("\"reason\":\"shutdown\"") != std::string::npos &&
		summary.find("\"frames_recorded\":4096") != std::string::npos, "final summary")) return 1;
	// A frames CSV holds the 4096-frame ring plus its header.
	if (!Check(Lines(Read(std::string(background_dir) + "/campaign-flight-frames.csv")) >= 4097U,
		"frame rows")) return 1;
	puts("Background flight recorder flush host contract PASS");
	return 0;
}
