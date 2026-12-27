#pragma once

#include "always.h"

#include <assert.h>
#include <pthread.h>
#include <unistd.h>

#include "renegade_frame_savings.h"

class MutexClass
{
	pthread_mutex_t Handle;
	unsigned Locked;

	bool Lock(int)
	{
		if (pthread_mutex_lock(&Handle) != 0) {
			return false;
		}
		++Locked;
		return true;
	}

	void Unlock()
	{
		assert(Locked != 0);
		--Locked;
		pthread_mutex_unlock(&Handle);
	}

public:
	enum { WAIT_INFINITE = -1 };

	explicit MutexClass(const char * = NULL) : Locked(0)
	{
		pthread_mutex_init(&Handle, NULL);
	}

	~MutexClass()
	{
		assert(Locked == 0);
		pthread_mutex_destroy(&Handle);
	}

	class LockClass
	{
		MutexClass &Mutex;
		bool FailedFlag;
	public:
		LockClass(MutexClass &mutex, int time = WAIT_INFINITE)
			: Mutex(mutex), FailedFlag(!Mutex.Lock(time)) {}
		~LockClass() { if (!FailedFlag) Mutex.Unlock(); }
		bool Failed() { return FailedFlag; }
	private:
		LockClass &operator=(const LockClass &);
	};

	friend class LockClass;
};

class CriticalSectionClass
{
	pthread_mutex_t Handle;
	unsigned Locked;

	void Lock()
	{
		pthread_mutex_lock(&Handle);
		++Locked;
	}

	void Unlock()
	{
		assert(Locked != 0);
		--Locked;
		pthread_mutex_unlock(&Handle);
	}

public:
	CriticalSectionClass() : Locked(0)
	{
		pthread_mutexattr_t attributes;
		pthread_mutexattr_init(&attributes);
		pthread_mutexattr_settype(&attributes, PTHREAD_MUTEX_RECURSIVE);
		pthread_mutex_init(&Handle, &attributes);
		pthread_mutexattr_destroy(&attributes);
	}

	~CriticalSectionClass()
	{
		assert(Locked == 0);
		pthread_mutex_destroy(&Handle);
	}

	class LockClass
	{
		CriticalSectionClass &CriticalSection;
	public:
		explicit LockClass(CriticalSectionClass &critical_section)
			: CriticalSection(critical_section) { CriticalSection.Lock(); }
		~LockClass() { CriticalSection.Unlock(); }
	private:
		LockClass &operator=(const LockClass &);
	};

	friend class LockClass;
};

/*
** As in the original engine this is a flag taken with one atomic exchange, not
** a mutex: every node of every list is allocated and freed under it, about a
** thousand times a frame in the M13 tank battle. A thread that finds the flag
** taken tries again for about a microsecond, which is longer than the section
** lasts, and then sleeps, because the holder may be a thread of lower priority
** on the same core.
*/
class FastCriticalSectionClass
{
	pthread_mutex_t Handle;
	int Flag;

	__attribute__((noinline, cold)) void Wait()
	{
		for (unsigned turn = 0; ; ++turn) {
			if (turn >= 200U) usleep(50);
			if (__atomic_load_n(&Flag, __ATOMIC_RELAXED) == 0 &&
				__atomic_exchange_n(&Flag, 1, __ATOMIC_ACQUIRE) == 0) return;
		}
	}

public:
	FastCriticalSectionClass() : Flag(0)
	{
		pthread_mutex_init(&Handle, NULL);
	}

	~FastCriticalSectionClass()
	{
		pthread_mutex_destroy(&Handle);
	}

	class LockClass
	{
		FastCriticalSectionClass &CriticalSection;
		const bool Atomic;
	public:
		explicit LockClass(FastCriticalSectionClass &critical_section)
			: CriticalSection(critical_section), Atomic(Renegade_Frame_Saving(RENEGADE_SAVE_LIST_LOCKS))
		{
			if (!Atomic) pthread_mutex_lock(&CriticalSection.Handle);
			else if (__atomic_exchange_n(&CriticalSection.Flag, 1, __ATOMIC_ACQUIRE) != 0) CriticalSection.Wait();
		}
		~LockClass()
		{
			if (!Atomic) pthread_mutex_unlock(&CriticalSection.Handle);
			else __atomic_store_n(&CriticalSection.Flag, 0, __ATOMIC_RELEASE);
		}
	private:
		LockClass &operator=(const LockClass &);
	};

	friend class LockClass;
};
