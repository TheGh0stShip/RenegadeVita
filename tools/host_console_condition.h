// The condition variable of the console's thread library, for host tests.
//
// That library raises the kernel semaphore on every sem_post, also when no
// thread waits. Its condition variables pass such a semaphore on every wait to
// keep a late thread from taking the signal of an earlier one, and this gate
// no longer closes. A waiting thread asks the kernel again every 500 us and is
// not in its queue in between. So a thread that signals a condition and then
// waits on it can take its own signal, and the other thread sleeps for ever.
//
// Put this header in front of a source with -include. Every pthread condition
// in it then behaves as on the console.
#ifndef HOST_CONSOLE_CONDITION_H
#define HOST_CONSOLE_CONDITION_H

#include <pthread.h>
#include <cerrno>
#include <chrono>
#include <condition_variable>
#include <ctime>
#include <deque>
#include <mutex>

class HostConsoleCondition {
	using Clock = std::chrono::steady_clock;
	// Longer than on the console, to make the rare case a common one.
	static constexpr std::chrono::microseconds kAsk{500}, kBetween{100};

	// A signal goes straight to a thread that is in the queue at that moment.
	class Kernel {
		struct Waiter { std::condition_variable wake; bool has = false; };
		std::mutex lock;
		std::deque<Waiter *> queue;
		int count = 0;
	public:
		void Signal(int amount)
		{
			std::lock_guard<std::mutex> hold(lock);
			for (count += amount; count > 0 && !queue.empty(); --count) {
				queue.front()->has = true;
				queue.front()->wake.notify_one();
				queue.pop_front();
			}
		}
		bool Ask(std::chrono::microseconds limit)
		{
			std::unique_lock<std::mutex> hold(lock);
			if (count > 0) { --count; return true; }
			Waiter self;
			queue.push_back(&self);
			self.wake.wait_for(hold, limit, [&self] { return self.has; });
			if (self.has) return true;
			for (auto at = queue.begin(); at != queue.end(); ++at) if (*at == &self) { queue.erase(at); break; }
			return false;
		}
	};

	struct Semaphore {
		std::mutex lock;
		int value;
		Kernel kernel;
		explicit Semaphore(int start) : value(start) {}
		bool Wait(const Clock::time_point *until = nullptr)
		{
			{
				std::lock_guard<std::mutex> hold(lock);
				if (--value >= 0) return true;
			}
			while (!kernel.Ask(kAsk)) {
				if (until != nullptr && Clock::now() >= *until) {
					std::lock_guard<std::mutex> hold(lock);
					if (kernel.Ask(std::chrono::microseconds(0))) return true;
					++value;
					return false;
				}
				for (const auto end = Clock::now() + kBetween; Clock::now() < end;) {}
			}
			return true;
		}
		void Post()	// the fault: no test for a waiter
		{
			std::lock_guard<std::mutex> hold(lock);
			kernel.Signal(1);
			++value;
		}
		void Post_Waiting(int amount)
		{
			std::lock_guard<std::mutex> hold(lock);
			const int waiting = -value;
			value += amount;
			if (waiting > 0) kernel.Signal(amount < waiting ? amount : waiting);
		}
	};

	Semaphore queue{0}, gate{1};
	std::mutex state;
	int blocked = 0, gone = 0, to_wake = 0;

public:
	int Wait(pthread_mutex_t *mutex, const Clock::time_point *until = nullptr)
	{
		gate.Wait();
		++blocked;
		gate.Post();
		pthread_mutex_unlock(mutex);
		const bool signalled = queue.Wait(until);
		state.lock();
		const int left = to_wake;
		if (left != 0) --to_wake; else ++gone;
		state.unlock();
		if (left == 1) gate.Post();
		pthread_mutex_lock(mutex);
		return signalled ? 0 : ETIMEDOUT;
	}
	int Timed_Wait(pthread_mutex_t *mutex, const timespec *deadline)
	{
		timespec now;
		clock_gettime(CLOCK_REALTIME, &now);
		const Clock::time_point until = Clock::now() + std::chrono::seconds(deadline->tv_sec - now.tv_sec) +
			std::chrono::nanoseconds(deadline->tv_nsec - now.tv_nsec);
		return Wait(mutex, &until);
	}
	int Signal(bool all)
	{
		state.lock();
		int amount = 0;
		if (to_wake != 0) {
			amount = all ? blocked : blocked != 0;
		} else if (blocked > gone) {
			gate.Wait();
			blocked -= gone;
			gone = 0;
			amount = all ? blocked : 1;
		}
		blocked -= amount;
		to_wake += amount;
		state.unlock();
		if (amount != 0) queue.Post_Waiting(amount);
		return 0;
	}
};

#undef PTHREAD_COND_INITIALIZER
#define PTHREAD_COND_INITIALIZER {}
#define pthread_cond_t HostConsoleCondition
#define pthread_cond_init(condition, attributes) (0)
#define pthread_cond_destroy(condition) (0)
#define pthread_cond_wait(condition, mutex) ((condition)->Wait(mutex))
#define pthread_cond_timedwait(condition, mutex, deadline) ((condition)->Timed_Wait(mutex, deadline))
#define pthread_cond_signal(condition) ((condition)->Signal(false))
#define pthread_cond_broadcast(condition) ((condition)->Signal(true))

#endif
