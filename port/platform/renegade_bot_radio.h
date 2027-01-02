#ifndef RENEGADE_BOT_RADIO_H
#define RENEGADE_BOT_RADIO_H

// Radio orders for added match players. Use fixed storage on the match host.
// The caller is described again on every use. A player who has died, left,
// changed team or handed the client slot to someone else no longer matches.
namespace RenegadeMatchBots {
namespace Radio {
// Slots in CNCModeSettings, in the original radio menu order.
enum Command {
	NeedsRepairs = 0, StandClear = 5, Affirmative = 6, Negative = 7,
	FollowMe = 13, CoverMe = 15, DefendBase = 25, CommandCount = 30
};

constexpr float HearingRange = 80.0f, LoseRange = 150.0f;
constexpr float EscortTime = 120.0f;
constexpr float ReplyGap = 4.0f, RepeatGap = 15.0f;

struct Caller {
	int player = -1, body = 0, team = -1;
	bool flying = false;
};

inline bool Understood(int command)
{
	return command == NeedsRepairs || command == StandClear || command == FollowMe ||
		command == CoverMe || command == DefendBase;
}

// Only a living human speaking to their own side can give an order.
inline bool Heard(const Caller &caller, int audience, int command)
{
	return Understood(command) && caller.player >= 0 && caller.body &&
		(audience == 0 || audience == 1) && caller.team == audience;
}

struct Escort {
	int player = -1, body = 0;
	bool cover = false;
	float until = 0;

	bool Active() const { return body != 0; }
	bool Of(const Caller &caller) const
	{
		return body && caller.body == body && caller.player == player;
	}
	bool Keeps(const Caller &caller, int team, float distance2, float now) const
	{
		return Of(caller) && caller.team == team && !caller.flying && now < until &&
			distance2 <= LoseRange * LoseRange;
	}
	void Start(const Caller &caller, float now, bool covering)
	{
		player = caller.player;
		body = caller.body;
		cover = covering;
		until = now + EscortTime;
	}
	void Stop() { *this = Escort{}; }
};

// One entry per match member. Members of the other team stay present = false.
struct Listener {
	bool present = false, free = false;
	float distance2 = 0;
	Escort *escort = nullptr;
};

struct Outcome {
	int speaker = -1;
	int answer = Negative;
};

inline int Nearest(const Listener *all, int count, const Caller *led = nullptr)
{
	int best = -1;
	for (int i = 0; i < count; ++i)
		if (all[i].present && (!led || all[i].escort->Of(*led)) &&
			(best < 0 || all[i].distance2 < all[best].distance2)) best = i;
	return best;
}

// A third of the squad can follow one player, and half can follow players in
// total. Repeating the order renews the same escorts instead of adding more.
inline Outcome Follow(Listener *all, int count, const Caller &caller, float now, bool cover)
{
	int squad = 0, led = 0, mine = 0;
	for (int i = 0; i < count; ++i) {
		if (!all[i].present) continue;
		++squad;
		if (!all[i].escort->Active()) continue;
		++led;
		if (!all[i].escort->Of(caller)) continue;
		++mine;
		if (!caller.flying) all[i].escort->Start(caller, now, cover);
	}
	while (!caller.flying && mine < (squad + 2) / 3 && led < (squad + 1) / 2) {
		int next = -1;
		for (int i = 0; i < count; ++i)
			if (all[i].present && all[i].free && !all[i].escort->Active() &&
				all[i].distance2 <= HearingRange * HearingRange &&
				(next < 0 || all[i].distance2 < all[next].distance2)) next = i;
		if (next < 0) break;
		all[next].escort->Start(caller, now, cover);
		++mine;
		++led;
	}
	if (mine && !caller.flying) return {Nearest(all, count, &caller), Affirmative};
	return {Nearest(all, count), Negative};
}

inline Outcome Release(Listener *all, int count, const Caller &caller)
{
	const int speaker = Nearest(all, count, &caller);
	for (int i = 0; i < count; ++i)
		if (all[i].present && all[i].escort->Of(caller)) all[i].escort->Stop();
	return {speaker, Affirmative};
}

// Orders always take effect. Only the spoken answer is rationed, so a noisy
// player cannot stop a teammate from being followed.
struct Gate {
	float next = 0, repeat = 0;
	int player = -1, command = -1, answer = -1;

	bool Allow(int from, int order, int reply, float now)
	{
		if (now < next || (now < repeat && from == player && order == command && reply == answer)) return false;
		next = now + ReplyGap;
		repeat = now + RepeatGap;
		player = from;
		command = order;
		answer = reply;
		return true;
	}
};

struct Reply {
	int answer = -1, command = -1, player = -1, body = 0;
	float after = 0, before = 0;

	void Set(int what, int order, const Caller &to, float now)
	{
		answer = what;
		command = order;
		player = to.player;
		body = to.body;
		after = now + 0.8f;
		before = now + ReplyGap;
	}
};
}
}
#endif
