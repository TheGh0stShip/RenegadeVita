#pragma once

#include <stdlib.h>
#if defined(__vita__)
#include <reent.h>
// The C library's rand() keeps its state per thread and asks this function for
// it. _REENT is another block in a program that is compiled like this one.
extern "C" struct _reent *__getreent(void);
#endif

// rand() chooses spawners, path ends and tumbling projectiles, and it varies the
// pitch of sounds. An effect that is prepared behind the loading picture may
// hold such a sound and would take numbers that the original takes later or not
// at all, and the fight would go another way. While this object lives, rand()
// continues on the side; afterwards the game goes on where it was.
class A35KeepGameRandom {
public:
	A35KeepGameRandom(const A35KeepGameRandom &) = delete;
	A35KeepGameRandom &operator=(const A35KeepGameRandom &) = delete;
#if defined(__vita__)
	A35KeepGameRandom() : next(_REENT_RAND_NEXT(__getreent())) {}
	~A35KeepGameRandom() { _REENT_RAND_NEXT(__getreent()) = next; }
private:
	unsigned long long next;
#else
	A35KeepGameRandom() : game(initstate(1U, aside, sizeof(aside))) {}
	~A35KeepGameRandom() { setstate(game); }
private:
	char aside[128];
	char *game;
#endif
};

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
