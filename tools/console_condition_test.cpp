// Runs port code that waits for a worker on the console's condition variables.
#include "console_condition_model.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#if defined(TEST_READAHEAD)
#include "../port/platform/a35_sound_readahead.h"

class Member final : public RAMFileClass {
public:
	Member(void *data, int size) : RAMFileClass(data, size) {}
	int Read(void *buffer, int size) override
	{
		usleep(300U + static_cast<unsigned>(rand()) % 700U);
		return RAMFileClass::Read(buffer, size);
	}
};
class Archive final : public FileFactoryClass {
	char data[4096] = {};
public:
	Archive() { std::memcpy(data, "RIFF", 4); std::memcpy(data + 8, "WAVE", 4); }
	FileClass *Get_File(char const *) override { return new Member(data, sizeof(data)); }
	void Return_File(FileClass *file) override { delete file; }
};

// Loads levels as the loading screen does. The class must not need its limit.
static void Work()
{
	Archive archive;
	A35SoundReadahead ahead(1U << 24);
	for (int level = 0; level < 20; ++level) {
		ahead.Clear();
		for (int i = 0; i < 100; ++i) ahead.Plan(("sound" + std::to_string(i) + ".wav").c_str(), true);
		while (ahead.Pump(archive)) ahead.Wait();
		if (ahead.Stats().read != 100U) { std::puts("reader given up"); std::_Exit(2); }
	}
}
#elif defined(TEST_FLIGHT_RECORDER)
#include "a35_campaign_flight_recorder.h"

// A final flush waits for the background one before it.
static void Work()
{
	char folder[] = "/tmp/renegade-console-wait-XXXXXX";
	if (mkdtemp(folder) == NULL) std::_Exit(2);
	A35_Campaign_Flight_Set_Background_Flush(true);
	A35_Campaign_Flight_Reset("test", folder, "log", "level.mix", "test", false);
	for (int i = 0; i < 300; ++i) {
		A35_Campaign_Flight_Flush("checkpoint");
		A35_Campaign_Flight_Flush("final");
	}
	const std::string command = std::string("rm -r ") + folder;
	if (std::system(command.c_str()) != 0) std::_Exit(2);
}
#else
// The pattern itself: two sides, one condition. This must hang.
static void Work()
{
	static pthread_mutex_t guard = PTHREAD_MUTEX_INITIALIZER;
	static pthread_cond_t changed = PTHREAD_COND_INITIALIZER;
	static bool asked = false;
	pthread_t worker;
	pthread_create(&worker, nullptr, [](void *) -> void * {
		pthread_mutex_lock(&guard);
		for (;;) {
			while (!asked) pthread_cond_wait(&changed, &guard);
			pthread_mutex_unlock(&guard);
			usleep(300U + static_cast<unsigned>(rand()) % 700U);
			pthread_mutex_lock(&guard);
			asked = false;
			pthread_cond_broadcast(&changed);
		}
		return nullptr;
	}, nullptr);
	pthread_mutex_lock(&guard);
	for (int i = 0; i < 2000; ++i) {
		asked = true;
		pthread_cond_broadcast(&changed);
		while (asked) pthread_cond_wait(&changed, &guard);
	}
	pthread_mutex_unlock(&guard);
}
#endif

int main()
{
	// The longer the moment between two requests to the kernel, the more often
	// a wake-up can go to the wrong thread.
	ConsoleModel::pause_us = 200U;
	alarm(60); // a hang ends the test
	Work();
	std::puts("console_condition=passed");
	std::fflush(stdout);
	std::_Exit(0);
}
