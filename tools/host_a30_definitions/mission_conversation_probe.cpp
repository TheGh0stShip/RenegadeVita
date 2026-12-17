// Retail-free exercise of the actual conversation manager and synchronous
// Action_Complete dispatch. The observer supplies only the script response.
#include <cstdio>
#include "scriptzone.h"
#include "conversation.h"
#include "activeconversation.h"
#include "conversationmgr.h"

namespace {
using Manager = ConversationMgrClass;
using Active = ActiveConversationClass;

Active *New_Dialog(bool key) {
	auto *definition = new ConversationClass;
	definition->Set_Is_Key(key);
	definition->Set_Max_Dist(100.0F);
	auto *active = Manager::Create_New_Conversation(definition);
	definition->Release_Ref();
	return active; // Keep the caller's reference as well as the manager's.
}

struct Monitor final : GameObjObserverClass {
	unsigned calls = 0;
	Active *replacement = nullptr;
	bool reset = false;
	bool chain = false;
	bool start_chain = false;
	int initial_state = -1;
	bool key = false;
	const char *Get_Name() override { return "conversation reset probe"; }
	void Attach(GameObject *) override {}
	void Detach(GameObject *) override {}
	void Created(GameObject *) override {}
	void Destroyed(GameObject *) override {}
	void Killed(GameObject *, GameObject *) override {}
	void Damaged(GameObject *, GameObject *, float) override {}
	void Custom(GameObject *, int, int, GameObject *) override {}
	void Sound_Heard(GameObject *, const CombatSound &) override {}
	void Enemy_Seen(GameObject *, GameObject *) override {}
	void Timer_Expired(GameObject *, int) override {}
	void Animation_Complete(GameObject *, const char *) override {}
	void Poked(GameObject *, GameObject *) override {}
	void Entered(GameObject *, GameObject *) override {}
	void Exited(GameObject *, GameObject *) override {}
	void Action_Complete(GameObject *, int id, ActionCompleteReason) override {
		if (id != 76) return;
		++calls;
		if (reset) Manager::Reset_Active_Conversations();
		if (chain) replacement = New_Dialog(key);
		if (replacement && start_chain) {
			replacement->Add_Orator(nullptr);
			replacement->Start_Conversation();
			initial_state = replacement->Get_State_For_Diagnostics();
		}
	}
};

bool Run_Completion(bool reset) {
	Monitor callback;
	callback.chain = callback.start_chain = true;
	callback.reset = reset;
	ScriptZoneGameObj owner;
	owner.Add_Observer(&callback);
	auto *first = New_Dialog(false);
	first->Add_Orator(nullptr);
	first->Register_Monitor(&owner);
	first->Set_Action_ID(76);
	first->Start_Conversation();
	// With no remarks the first tick starts talking and the second completes.
	Manager::Think();
	Manager::Think();
	owner.Remove_Observer(&callback);
	auto *next = callback.replacement;
	const int after = next ? next->Get_State_For_Diagnostics() : -1;
	Manager::Think();
	const int following = next ? next->Get_State_For_Diagnostics() : -1;
	const bool passed = callback.calls == 1 && first->Is_Finished() && next &&
		callback.initial_state == after && following != after && !next->Is_Finished();
	std::printf("completion reset=%d initial=%d after=%d following=%d %s\n",
		reset, callback.initial_state, after, following, passed ? "PASS" : "FAIL");
	Manager::Reset_Active_Conversations();
	if (next) next->Release_Ref();
	first->Release_Ref();
	return passed;
}

bool Run(bool key, bool reset, bool chain) {
	Monitor callback;
	callback.key = key;
	callback.reset = reset;
	callback.chain = chain;
	ScriptZoneGameObj owner;
	owner.Add_Observer(&callback);
	auto *older = New_Dialog(false);
	auto *another = New_Dialog(false);
	auto *observed = New_Dialog(key);
	observed->Set_Action_ID(76);
	observed->Register_Monitor(&owner);
	auto *newest = New_Dialog(true);
	Manager::Think();
	owner.Remove_Observer(&callback);
	const int count = Manager::Get_Active_Conversation_Count();
	const bool survivor = callback.replacement && !callback.replacement->Is_Finished();
	const bool passed = callback.calls == 1 && observed->Is_Finished() &&
		older->Is_Finished() && another->Is_Finished() && newest->Is_Finished() == reset &&
		count == int(!reset) + int(chain) && survivor == chain &&
		(!chain || Manager::Peek_Active_Conversation_For_Diagnostics(count - 1) == callback.replacement);
	std::printf("conversation key=%d reset=%d chain=%d calls=%u count=%d survivor=%d %s\n",
		key, reset, chain, callback.calls, count, survivor, passed ? "PASS" : "FAIL");
	Manager::Reset_Active_Conversations();
	if (callback.replacement) callback.replacement->Release_Ref();
	newest->Release_Ref();
	observed->Release_Ref();
	another->Release_Ref();
	older->Release_Ref();
	return passed;
}
}

int Run_Conversation_Reset_Probe() {
	if (Manager::Get_Active_Conversation_Count()) return 2;
	bool ok = Run_Completion(false);
	ok &= Run_Completion(true);
	for (int kind = 0; kind < 2; ++kind) {
		ok &= Run(kind, false, false);
		ok &= Run(kind, false, true);
		ok &= Run(kind, true, false);
		ok &= Run(kind, true, true);
	}
	return ok ? 0 : 1;
}
