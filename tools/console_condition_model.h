#pragma once

// The condition variables of the console's pthread library, for host tests.
//
// Transcribed from the machine code of libpthread.a in the SDK. The library
// builds a condition from two semaphores, and a semaphore from a counter and a
// kernel semaphore. Two details differ from the host's library and decide
// whether a program can hang:
//
// - sem_post signals the kernel semaphore on every call, also when the counter
//   shows that nobody waits. The surplus signals stay there, and a later
//   sem_wait that has to wait returns at once. The gate that keeps new waiters
//   out while a wake-up is on its way is such a semaphore, so it stays open.
// - A waiting thread asks the kernel again every 500 us. Between two requests
//   it is not in the kernel's queue, and a signal stays there for any thread.
//
// So if two threads wait on one condition, one can take the wake-up that was
// meant for the other.

#include <pthread.h>
#include <time.h>
#include <unistd.h>
// Before the names below change.
#include <atomic>
#include <cerrno>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <memory>
#include <mutex>

namespace ConsoleModel {

// Lengthens the moment between two requests, to make a rare case common.
inline std::atomic<unsigned> pause_us{0U};

inline timespec Later(long long nanoseconds)
{
	timespec at;
	clock_gettime(CLOCK_REALTIME, &at);
	nanoseconds += at.tv_nsec;
	at.tv_sec += nanoseconds / 1000000000LL;
	at.tv_nsec = nanoseconds % 1000000000LL;
	return at;
}

// sceKernelSignalSema and sceKernelWaitSema: a signal goes to the first thread
// in the queue, or stays if there is none.
class Kernel {
	struct Waiter { pthread_cond_t woken = PTHREAD_COND_INITIALIZER; bool granted = false; };
	pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
	std::deque<Waiter *> queue;
	int count = 0;
public:
	void Signal(int signals)
	{
		pthread_mutex_lock(&lock);
		for (; signals > 0 && !queue.empty(); --signals) {
			queue.front()->granted = true;
			pthread_cond_signal(&queue.front()->woken);
			queue.pop_front();
		}
		count += signals;
		pthread_mutex_unlock(&lock);
	}
	bool Wait(long long nanoseconds)
	{
		pthread_mutex_lock(&lock);
		Waiter self;
		if (count > 0) {
			--count;
			self.granted = true;
		} else {
			const timespec until = Later(nanoseconds);
			queue.push_back(&self);
			while (!self.granted && pthread_cond_timedwait(&self.woken, &lock, &until) != ETIMEDOUT) {}
			if (!self.granted)
				for (auto at = queue.begin(); at != queue.end(); ++at)
					if (*at == &self) { queue.erase(at); break; }
		}
		pthread_mutex_unlock(&lock);
		return self.granted;
	}
};

class Semaphore {
	pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
	int value;
	Kernel kernel;
public:
	explicit Semaphore(int start) : value(start) {}
	void Post() // sem_post
	{
		pthread_mutex_lock(&lock);
		kernel.Signal(1);
		++value;
		pthread_mutex_unlock(&lock);
	}
	void Post_Waiting(int signals) // sem_post_multiple
	{
		pthread_mutex_lock(&lock);
		const int waiting = value < 0 ? -value : 0;
		value += signals;
		if (waiting != 0) kernel.Signal(signals < waiting ? signals : waiting);
		pthread_mutex_unlock(&lock);
	}
	bool Wait(const timespec *until) // sem_wait, sem_timedwait
	{
		pthread_mutex_lock(&lock);
		const bool wait = --value < 0;
		pthread_mutex_unlock(&lock);
		while (wait && !kernel.Wait(500000LL)) {
			if (until != nullptr) {
				const timespec now = Later(0);
				if (now.tv_sec > until->tv_sec || (now.tv_sec == until->tv_sec && now.tv_nsec >= until->tv_nsec)) {
					// pte_sem_timedwait_cleanup: a signal may have come late.
					pthread_mutex_lock(&lock);
					const bool late = kernel.Wait(0);
					if (!late) ++value;
					pthread_mutex_unlock(&lock);
					return late;
				}
			}
			if (const unsigned pause = pause_us.load()) usleep(pause);
		}
		return true;
	}
};

class Condition {
	int blocked = 0, gone = 0, to_unblock = 0;
	Semaphore queue{0}, gate{1};
	pthread_mutex_t unblock = PTHREAD_MUTEX_INITIALIZER;
public:
	int Wait(pthread_mutex_t *mutex, const timespec *until)
	{
		gate.Wait(nullptr);
		++blocked;
		gate.Post();
		pthread_mutex_unlock(mutex);
		const bool woken = queue.Wait(until);
		pthread_mutex_lock(&unblock);
		const int left = to_unblock;
		if (left != 0) {
			--to_unblock;
		} else if (++gone == 0x3fffffff) {
			gate.Wait(nullptr);
			blocked -= gone;
			gate.Post();
			gone = 0;
		}
		pthread_mutex_unlock(&unblock);
		if (left == 1) gate.Post();
		pthread_mutex_lock(mutex);
		return woken ? 0 : ETIMEDOUT;
	}
	int Wake(bool all)
	{
		pthread_mutex_lock(&unblock);
		int signals = 0;
		if (to_unblock != 0) {
			if (blocked != 0) signals = all ? blocked : 1;
			to_unblock += signals;
			blocked -= signals;
		} else if (blocked > gone) {
			gate.Wait(nullptr);
			if (gone != 0) {
				blocked -= gone;
				gone = 0;
			}
			signals = all ? blocked : 1;
			to_unblock = signals;
			blocked -= signals;
		}
		pthread_mutex_unlock(&unblock);
		if (signals != 0) queue.Post_Waiting(signals);
		return 0;
	}
};

} // namespace ConsoleModel

// Code included after this uses the model.
#define pthread_cond_t ConsoleModel::Condition
#undef PTHREAD_COND_INITIALIZER
#define PTHREAD_COND_INITIALIZER {}
#define pthread_cond_wait(condition, mutex) (condition)->Wait(mutex, nullptr)
#define pthread_cond_timedwait(condition, mutex, until) (condition)->Wait(mutex, until)
#define pthread_cond_signal(condition) (condition)->Wake(false)
#define pthread_cond_broadcast(condition) (condition)->Wake(true)
