// Replays the recorded progress steps of one mission (tools/fixtures) through the
// recorder, as the runtime loop does it, and counts the files it writes.
// tools/test_a35_flight_background_flush.py puts in the runtime's own functions.
#include "a31_interactive_runtime_policy.h"
#include "a35_campaign_flight_recorder.h"

#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#include <fstream>
#include <iterator>
#include <sstream>
#include <string>

// FUNCTIONS OF THE RUNTIME

namespace {

const char *const kFiles[] = { "/campaign-flight-events.jsonl", "/campaign-flight-frames.csv",
	"/campaign-flight-log-tail.txt", "/campaign-flight-summary.json" };
std::string g_folder;
struct stat g_last[4];
unsigned g_files = 0U, g_most = 0U;

std::string Read(const std::string &path)
{
	std::ifstream file(path);
	return std::string(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
}

// How many files differ from the last look.
unsigned Look()
{
	unsigned changed = 0U;
	for (unsigned i = 0U; i < 4U; ++i) {
		struct stat now = {};
		stat((g_folder + kFiles[i]).c_str(), &now);
		if (now.st_ino != g_last[i].st_ino || now.st_size != g_last[i].st_size ||
			now.st_mtim.tv_sec != g_last[i].st_mtim.tv_sec ||
			now.st_mtim.tv_nsec != g_last[i].st_mtim.tv_nsec) ++changed;
		g_last[i] = now;
	}
	return changed;
}

void Write(const char *reason)
{
	A35_Campaign_Flight_Flush(reason);
	const unsigned changed = Look();
	g_files += changed;
	if (changed > g_most) g_most = changed;
}

} // namespace

int main(int argc, char **argv)
{
	if (argc != 3) return 2;
	g_folder = argv[1];
	std::ifstream input(argv[2]);
	A35_Campaign_Flight_Set_Background_Flush(false);
	A35_Campaign_Flight_Reset("test", argv[1], "", "M13.mix", "M13.mix", false);
	A35_Campaign_Flight_Flush("level-load-post-process");
	Look();

	A31MissionProgressState last = {};
	unsigned steps = 0U, goals = 0U, checkpoints = 0U, frame = 0U, at = 0U;
	std::string line;
	const unsigned won = 12939U;
	A31MissionProgressState next = {};
	bool more = true;
	const auto advance = [&]() {
		while ((more = bool(std::getline(input, line))) && line[0] == '#') {}
		if (!more) return;
		std::istringstream words(line);
		next = {};
		next.star_available = true;
		for (int &status : next.objective_status) status = -1;
		words >> at >> next.player_control_enabled >> next.active_conversation_count >>
			next.active_conversation_id >> next.active_conversation_state >>
			next.active_conversation_action_id >> next.active_conversation_current_remark >>
			next.active_conversation_speech_playing;
	};
	advance();
	for (; frame <= won; ++frame) {
		if (more && at == frame) {
			A35CampaignFlightMissionState state = {};
			state.frame = frame;
			state.archive = state.load_source = "M13.mix";
			state.active_conversation_id = next.active_conversation_id;
			state.active_conversation_state = next.active_conversation_state;
			A35_Campaign_Flight_Record_Mission(state);
			if (steps == 0U || Mission_Goals_Changed(last, next)) {
				++goals;
				Write("mission-progress-change");
			}
			++steps;
			last = next;
			advance();
		}
		A31FrameTelemetry sample = {};
		sample.frame_index = frame + 1U;
		A35_Campaign_Flight_Record_Frame(sample, A35CampaignFlightRenderState(), A35CampaignFlightAudioState());
		if (frame % 120U == 119U) {
			++checkpoints;
			Write("checkpoint");
		}
	}
	A35_Campaign_Flight_Record_Event("mission", "won", won, 1U, "M13.mix");
	Write("mission-end");
	// A crash right here: every step and the win are on the card, in order.
	const std::string written = Read(g_folder + kFiles[0]);
	if (written.find("\"name\":\"won\"") == std::string::npos) {
		fprintf(stderr, "the win was not written\n");
		return 1;
	}
	unsigned long expected = 0UL;
	std::istringstream events(written);
	while (std::getline(events, line)) {
		const char key[] = "\"event_sequence\":";
		const size_t found = line.find(key);
		if (found == std::string::npos || std::stoul(line.substr(found + sizeof(key) - 1U)) != expected++) {
			fprintf(stderr, "event %lu is missing\n", expected - 1UL);
			return 1;
		}
	}
	if (expected < steps) {
		fprintf(stderr, "only %lu events\n", expected);
		return 1;
	}
	printf("steps=%u goals=%u ends=1 checkpoints=%u files=%u most_at_once=%u\n", steps, goals, checkpoints,
		g_files, g_most);
	A35_Campaign_Flight_Shutdown();
	return 0;
}
