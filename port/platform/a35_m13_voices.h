#pragma once

#include "conversation.h"
#include "conversationmgr.h"
#include "conversationremark.h"
#include "translatedb.h"
#include "translateobj.h"

// First six streamed remarks in the M13 opening. Resolve the active
// language through the same records as ActiveConversationClass.
template<class Visitor>
static void Visit_M13_Opening_Voices(Visitor visit)
{
	for (const char *name : {"MX0INTRO002", "MX0INTRO003", "MX0INTRO004",
		"MX0INTRO005", "MX0INTRO006", "MX0INTRO007"}) {
		ConversationClass *conversation = ConversationMgrClass::Find_Conversation(name);
		if (!conversation) continue;
		ConversationRemarkClass remark;
		const bool found = conversation->Get_Remark_Count() == 1 &&
			conversation->Get_Remark_Info(0, remark);
		conversation->Release_Ref();
		if (!found || remark.Get_Text_ID() <= 0) continue;
		auto *text = TranslateDBClass::Find_Object(remark.Get_Text_ID());
		const int id = text ? static_cast<int>(text->Get_Sound_ID()) : 0;
		if (id > 0 && !visit(id)) break;
	}
}
