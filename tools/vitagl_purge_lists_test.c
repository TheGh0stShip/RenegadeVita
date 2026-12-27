/*
 * Runs the collector of the patched vitaGL against a drawing thread.
 *
 * purge_extract.inc holds the lists, the marking functions, the collector and
 * the end of the swap exactly as they are in the patched source. Each scenario
 * keeps the collector a fixed number of cycles late. Every element carries the
 * number of the frame that last used it, and the test records how many swaps
 * later it is freed. The GPU can still read an element for GPU_FRAMES swaps.
 *
 * arguments: cycles the collector is late, elements per frame, and an optional
 * word that lets the drawing thread run ahead until the permits stop it.
 */
#include <pthread.h>
#include <sched.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define GPU_FRAMES 3
typedef int SceUID;
typedef unsigned char GLboolean;
#define THREAD_SAFE()

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t wake = PTHREAD_COND_INITIALIZER;
static int sema[3], late, collector_cycles, swaps_signalled, drawing_waits;
static uint32_t swaps;
static __thread int on_collector;

static int sceKernelWaitSema(SceUID id, int n, void *timeout) {
	(void)timeout;
	pthread_mutex_lock(&lock);
	if (on_collector) {
		/* Start a cycle only when it is `late` swaps old, or when the drawing
		 * thread has used up its permits and waits. */
		while (sema[id] < n || (swaps_signalled - collector_cycles <= late && !drawing_waits))
			pthread_cond_wait(&wake, &lock);
		collector_cycles++;
	} else {
		if (sema[id] < n)
			drawing_waits = 1;
		pthread_cond_broadcast(&wake);
		while (sema[id] < n)
			pthread_cond_wait(&wake, &lock);
		drawing_waits = 0;
	}
	sema[id] -= n;
	pthread_mutex_unlock(&lock);
	return 0;
}
static int sceKernelSignalSema(SceUID id, int n) {
	pthread_mutex_lock(&lock);
	sema[id] += n;
	if (!on_collector)
		swaps_signalled++;
	pthread_cond_broadcast(&wake);
	pthread_mutex_unlock(&lock);
	return 0;
}
static int sceKernelExitDeleteThread(int code) { return code; }

typedef struct { uint32_t used_in_frame; int freed; } Element;
static Element *elements, *targets;
static uint32_t youngest;
static int freed_count, freed_twice;
static void vgl_free(void *p) {
	Element *element = p;
	const uint32_t age = __atomic_load_n(&swaps, __ATOMIC_ACQUIRE) - element->used_in_frame;
	if (age < youngest)
		youngest = age;
	freed_twice += element->freed;
	element->freed = 1;
	freed_count++;
}
static void sceGxmDestroyRenderTarget(void *p) { vgl_free(p); }

#include "purge_extract.inc"

static void *collector(void *unused) {
	on_collector = 1;
	garbage_collector(0, unused);
	return NULL;
}
static void settle(void) {
	/* Wait until the collector stands where this scenario wants it. */
	for (;;) {
		pthread_mutex_lock(&lock);
		const int waiting = FRAME_PURGE_FREQ - sema[2] <= late;
		pthread_mutex_unlock(&lock);
		if (waiting)
			return;
		sched_yield();
	}
}

int main(int argc, char **argv) {
	enum { FRAMES = 400 };
	late = atoi(argv[1]);
	const int per_frame = atoi(argv[2]);
	const int scenario = late, paced = argc < 4;
	gc_mutex[0] = 1;
	gc_mutex[1] = 2;
	sema[2] = FRAME_PURGE_FREQ;
	youngest = UINT32_MAX;
	elements = calloc((size_t)FRAMES * per_frame, sizeof(*elements));
	targets = calloc(FRAMES, sizeof(*targets));
	pthread_t thread;
	pthread_create(&thread, NULL, collector, NULL);
	for (int frame = 0; frame < FRAMES; frame++) {
		for (int i = 0; i < per_frame; i++) {
			Element *element = &elements[frame * per_frame + i];
			element->used_in_frame = frame;
			mark_as_dirty(element);
		}
		targets[frame].used_in_frame = frame;
		_mark_rt_as_dirty(&targets[frame]);
		__atomic_store_n(&swaps, frame + 1, __ATOMIC_RELEASE);
		end_of_swap();
		if (paced)
			settle();
	}
	pthread_mutex_lock(&lock);
	late = 0;
	pthread_cond_broadcast(&wake);
	pthread_mutex_unlock(&lock);
	settle();
	printf("late=%d elements=%d freed=%d twice=%d youngest=%u\n", scenario, FRAMES * (per_frame + 1),
		freed_count, freed_twice, youngest);
	return youngest >= GPU_FRAMES && !freed_twice ? 0 : 1;
}
