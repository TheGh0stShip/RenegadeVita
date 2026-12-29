// Exercise the production provider with the OS calls at the three scheduling
// boundaries wrapped by the host linker. No sleeps or scheduler luck needed.
#include "renegade_miles_provider.cpp"
#include <cassert>
#include <cerrno>
#include <chrono>
#include <thread>

namespace {
using Entry = void *(*)(void *);
enum class Schedule { Early, Late, Fail };
Schedule schedule;
std::atomic<bool> waiting{false}, start_late{false};
std::atomic<unsigned> deadlines{0}, continue_after{0};

template<typename Predicate> void Await(Predicate ready)
{
	const auto end = std::chrono::steady_clock::now() + std::chrono::seconds(5);
	while (!ready()) {
		assert(std::chrono::steady_clock::now() < end);
		std::this_thread::yield();
	}
}

void *Late_Start(void *arg)
{
	Await([] { return start_late.load() || g_output_stop.load(); });
	return Output_Thread(arg);
}
}

extern "C" int __real_pthread_cond_wait(pthread_cond_t *, pthread_mutex_t *);
extern "C" int __real_pthread_create(pthread_t *, const pthread_attr_t *, Entry, void *);

extern "C" int __wrap_pthread_cond_wait(pthread_cond_t *cond, pthread_mutex_t *mutex)
{
	if (cond == &g_output_ready) waiting = true;
	return __real_pthread_cond_wait(cond, mutex);
}

extern "C" int __wrap_pthread_create(pthread_t *thread, const pthread_attr_t *attr,
	Entry entry, void *arg)
{
	if (entry != Output_Thread) return __real_pthread_create(thread, attr, entry, arg);
	if (schedule == Schedule::Fail) return EAGAIN;
	waiting = false;
	start_late = false;
	deadlines = 0;
	continue_after = 0;
	const int result = __real_pthread_create(thread, attr,
		schedule == Schedule::Late ? Late_Start : entry, arg);
	assert(!result);
	if (schedule == Schedule::Early) {
		Await([] { return waiting.load() || deadlines.load() != 0; });
		assert(waiting && !deadlines);
	}
	return result;
}

// The host output loop sleeps here after attempting one whole buffer.
// Let the test hold the API lock across a chosen later deadline.
extern "C" int __wrap_nanosleep(const timespec *duration, timespec *)
{
	assert(duration->tv_sec == 0 && duration->tv_nsec == 21333333L);
	const unsigned n = ++deadlines;
	Await([n] { return continue_after.load() >= n || g_output_stop.load(); });
	return 0;
}

int main()
{
	WAVEFORMAT format = { WAVE_FORMAT_PCM, 2, 48000, 192000, 4 };
	HDIGDRIVER driver = nullptr;
	auto open = [&] { return AIL_waveOutOpen(&driver, nullptr, 0, &format); };
	AIL_startup();
	for (int n = 0; n < 12; ++n) {
		for (auto timing : { Schedule::Early, Schedule::Late }) {
			for (bool nested : { false, true }) {
				const auto prior = g_stats.mixed_frames;
				const auto misses = g_output_lock_starvation_buffers.load();
				const auto starts = g_stats.output_start_successes;
				schedule = timing;
				if (nested) AIL_lock();
				assert(open() == AIL_NO_ERROR);
				if (nested) {
					// A file callback re-enters the API during idle decoding.
					{
						SourcePreparation outer;
						AIL_lock();
						{
							SourcePreparation inner;
							AIL_lock();
							AIL_unlock();
						}
						AIL_unlock();
					}
					assert(g_output_opening && !deadlines && g_api_depth == 1);
					AIL_unlock();
				}
				start_late = true;
				Await([] { return deadlines.load() == 1; });
				assert(!g_output_opening && g_output_lock_starvation_buffers.load() == misses);
				assert(g_stats.mixed_frames == prior + kOutputFrames);
				assert(open() == AIL_NO_ERROR && g_stats.output_start_successes == starts + 1);

				AIL_lock();
				continue_after = 1;
				Await([] { return deadlines.load() == 2; });
				assert(g_output_lock_starvation_buffers.load() == misses + 1);
				AIL_unlock();
				continue_after = 2;
				Await([] { return deadlines.load() == 3; });
				AIL_waveOutClose(driver);
				assert(g_stats.mixed_frames == prior + 2 * kOutputFrames);
				assert(!g_output_thread_running && !g_api_depth);
			}
		}

		// Failed create, retry, close, reopen and shutdown before the outer
		// caller unlocks. Neither aborted launch may publish a buffer.
		AIL_lock();
		AIL_lock();
		schedule = Schedule::Fail;
		assert(open() != AIL_NO_ERROR && !g_output_opening && !g_output_thread_running);
		schedule = Schedule::Early;
		assert(open() == AIL_NO_ERROR);
		AIL_waveOutClose(driver);
		assert(!deadlines && !g_output_opening && !g_output_thread_running);
		assert(open() == AIL_NO_ERROR);
		AIL_shutdown();
		assert(!deadlines && !g_output_opening && !g_output_thread_running);
		AIL_unlock();
		AIL_unlock();
	}
	puts("mixer startup and deadline checks passed");
}

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
