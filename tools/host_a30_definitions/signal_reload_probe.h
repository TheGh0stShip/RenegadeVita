#pragma once

#include <cstdio>
#include <cstring>
#include <map>
#include "audiblesound.h"
#include "wwaudio.h"

// The original script command implementations.
extern int Create_Logical_Sound(GameObject *, int, const Vector3 &, float);
extern int Create_Sound(const char *, const Vector3 &, GameObject *);
extern void Monitor_Sound(GameObject *, int);
extern void Stop_Sound(int, bool);

// A script signal must reach each listener once, and the end of a
// monitored sound must be reported exactly once, whether or not the game was
// saved and loaded while they were on their way. The sound type is unused by
// the game, so no mission script reacts to it. The original serves four
// listeners per frame and drops a delivered signal after the frame, so the
// places left in the last frame go to listeners that hear it a second time. The
// settled signal, sent well before the save, shows the same count (control).
struct SignalReloadProbe {
	enum { SETTLED_SIGNAL = 1987001, LATE_SIGNAL = 1987002 };

	struct Tally {
		std::map<int, int> settled, late;
		int ended = 0, ended_other = 0, ended_frame = -1, sound = 0;
		unsigned frame = 0;
	};

	struct Observer final : GameObjObserverClass {
		Tally *tally;
		explicit Observer(Tally *t) : tally(t) { Set_ID(1987000000); }
		const char *Get_Name() override { return "HostSignalReloadProbe"; }
		void Attach(GameObject *) override {}
		void Detach(GameObject *) override { delete this; }
		void Created(GameObject *) override {}
		void Destroyed(GameObject *) override {}
		void Killed(GameObject *, GameObject *) override {}
		void Damaged(GameObject *, GameObject *, float) override {}
		void Enemy_Seen(GameObject *, GameObject *) override {}
		void Action_Complete(GameObject *, int, ActionCompleteReason) override {}
		void Timer_Expired(GameObject *, int) override {}
		void Animation_Complete(GameObject *, const char *) override {}
		void Poked(GameObject *, GameObject *) override {}
		void Entered(GameObject *, GameObject *) override {}
		void Exited(GameObject *, GameObject *) override {}
		void Sound_Heard(GameObject *obj, const CombatSound &sound) override {
			if (int(sound.Type) == SETTLED_SIGNAL) ++tally->settled[obj->Get_ID()];
			if (int(sound.Type) == LATE_SIGNAL) ++tally->late[obj->Get_ID()];
		}
		void Custom(GameObject *, int type, int param, GameObject *) override {
			if (type != CUSTOM_EVENT_SOUND_ENDED) return;
			if (param == tally->sound) {
				++tally->ended;
				tally->ended_frame = int(tally->frame);
			} else ++tally->ended_other;
		}
	};

	Tally tally;
	unsigned step = 16;
	bool stop_after_load = false;

	void Attach() {
		for (auto *node = GameObjManager::Get_Smart_Game_Obj_List()->Head(); node; node = node->Next())
			node->Data()->Add_Observer(new Observer(&tally));
	}

	// The probe must not be part of the saved game.
	static void Detach() {
		for (auto *node = GameObjManager::Get_Smart_Game_Obj_List()->Head(); node; node = node->Next()) {
			const auto &observers = node->Data()->Get_Observers();
			for (int i = observers.Count() - 1; i >= 0; --i)
				if (!strcmp(observers[i]->Get_Name(), "HostSignalReloadProbe"))
					node->Data()->Remove_Observer(observers[i]);
		}
	}

	static void Signal(int type) {
		Vector3 position;
		CombatManager::Get_The_Star()->Get_Position(&position);
		::Create_Logical_Sound(nullptr, type, position, 10000.0f);
	}

	// The late signal goes out in the last frame before the save.
	bool Step(unsigned cycle, unsigned frame, unsigned frames) {
		auto *star = CombatManager::Get_The_Star();
		if (!star) return false;
		tally.frame = frame;
		if (cycle == 1 && frame + 200 == frames) {
			Attach();
			Signal(SETTLED_SIGNAL);
		}
		if (cycle == 1 && frame + 1 == frames) {
			Signal(LATE_SIGNAL);
			Vector3 position;
			star->Get_Position(&position);
			tally.sound = ::Create_Sound("00-N026E", position, star);
			::Monitor_Sound(star, tally.sound);
			return tally.sound != 0;
		}
		if (cycle == 2 && frame == 0) {
			Attach();
			if (stop_after_load) ::Stop_Sound(tally.sound, true);
		}
		return true;
	}

	void Before_Save() {
		// The original stops hibernating objects from listening, so an object
		// asleep at the save that has not heard the late signal is not owed it.
		unsigned asleep = 0;
		for (auto entry = tally.settled.begin(); entry != tally.settled.end();) {
			auto *obj = GameObjManager::Find_ScriptableGameObj(entry->first);
			if (obj && obj->Is_Hibernating() && !tally.late.count(entry->first)) {
				++asleep;
				entry = tally.settled.erase(entry);
			} else ++entry;
		}
		printf("a31.signal_saved settled=%zu asleep=%u late_before=%zu sound=%d ended=%d\n",
			tally.settled.size(), asleep, tally.late.size(), tally.sound, tally.ended);
		Detach();
	}

	bool Write(FILE *file) const {
		fprintf(file, "%d %d %zu", tally.sound, tally.ended, tally.settled.size());
		for (auto &entry : tally.settled) fprintf(file, " %d %d", entry.first, entry.second);
		fprintf(file, " %zu", tally.late.size());
		for (auto &entry : tally.late) fprintf(file, " %d %d", entry.first, entry.second);
		return fprintf(file, "\n") > 0;
	}

	bool Read(FILE *file) {
		tally = Tally{};
		if (fscanf(file, "%d %d", &tally.sound, &tally.ended) != 2) return false;
		for (auto *heard : {&tally.settled, &tally.late}) {
			size_t count = 0;
			if (fscanf(file, "%zu", &count) != 1) return false;
			while (count--) {
				int id, times;
				if (fscanf(file, "%d %d", &id, &times) != 2) return false;
				(*heard)[id] = times;
			}
		}
		return true;
	}

	bool Passed() {
		unsigned lost = 0, repeated = 0, control = 0, gone = 0, excess = 0;
		for (auto &entry : tally.settled) {
			auto *obj = GameObjManager::Find_ScriptableGameObj(entry.first);
			const int times = tally.late.count(entry.first) ? tally.late[entry.first] : 0;
			if (times > 1) ++repeated;
			if (times > 2) ++excess;
			if (entry.second > 1) ++control;
			if (times == 0) {
				++(obj ? lost : gone);
				if (obj) {
					auto *smart = obj->As_SmartGameObj();
					Vector3 at; obj->Get_Position(&at);
					printf("a31.signal_lost id=%d name=%s hibernating=%d vehicle=%d at=%.1f,%.1f,%.1f\n", entry.first,
						obj->Get_Definition().Get_Name(), smart && smart->Is_Hibernating(),
						smart && smart->As_SoldierGameObj() && smart->As_SoldierGameObj()->Is_In_Vehicle(), at.X, at.Y, at.Z);
				}
			}
		}
		const unsigned allowed = (4 - tally.late.size() % 4) % 4;
		const bool delivered = !tally.settled.empty() && !lost && !excess && repeated <= allowed;
		// Stopping a sound suppresses its end event.
		const bool ended = tally.ended == (stop_after_load ? 0 : 1);
		const int new_id = New_Sound_ID();
		printf("a31.signal_reload listeners=%zu late=%zu lost=%u repeated=%u allowed=%u excess=%u control=%u gone=%u ended=%d other=%d ended_frame=%d new_id=%d\n",
			tally.settled.size(), tally.late.size(), lost, repeated, allowed, excess, control, gone,
			tally.ended, tally.ended_other, tally.ended_frame, new_id);
		return delivered && ended && new_id;
	}

	// A new sound must not take the ID a saved script still holds.
	int New_Sound_ID() const {
		Vector3 position(0, 0, 0);
		return ::Create_Logical_Sound(nullptr, 1987003, position, 0.01f) > tally.sound;
	}
};
