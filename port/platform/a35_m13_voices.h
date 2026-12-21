#pragma once

#include "conversation.h"
#include "conversationmgr.h"
#include "conversationremark.h"
#include "translatedb.h"
#include "translateobj.h"
#include "audiblesound.h"
#include "definitionmgr.h"
#include "a35_opening_streams.h"
#include <initializer_list>

// Inspect authored remarks without creating an active conversation or
// advancing its speaker, timing or random selection. The opening stream
// probe intentionally accepts only single-remark conversations.
template<class Visitor>
static void Visit_M13_Remarks(std::initializer_list<const char *> names, Visitor visit,
	bool allow_multiple = false)
{
	for (const char *name : names) {
		ConversationClass *conversation = ConversationMgrClass::Find_Conversation(name);
		if (!conversation) continue;
		const int count = conversation->Get_Remark_Count();
		bool more = true;
		for (int i = 0; more && i < count && (allow_multiple || count == 1); ++i) {
			ConversationRemarkClass remark;
			if (!conversation->Get_Remark_Info(i, remark) || remark.Get_Text_ID() <= 0) continue;
			auto *text = TranslateDBClass::Find_Object(remark.Get_Text_ID());
			const int id = text ? static_cast<int>(text->Get_Sound_ID()) : 0;
			if (id > 0) more = visit(id);
		}
		conversation->Release_Ref();
		if (!more) break;
	}
}

template<class Visitor>
static void Visit_M13_Opening_Voices(Visitor visit)
{
	Visit_M13_Remarks({"MX0INTRO002", "MX0INTRO003", "MX0INTRO004",
		"MX0INTRO005", "MX0INTRO006", "MX0INTRO007"}, visit);
}

// Short resident lines measured on the PSTV before and after control.
// Preserve the normal WWAudio decision between 2D, 3D and streaming.
using A35TroopWaves = A35WaveBank<14>;
constexpr unsigned M13TroopBudget = 160U * 1024U;

static const char *M13_Remark_Member(int id)
{
	auto *def = DefinitionMgrClass::Find_Definition(id, false);
	if (!def || def->Get_Class_ID() != CLASSID_SOUND) return nullptr;
	const auto &path = static_cast<AudibleSoundDefinitionClass *>(def)->Get_Filename();
	const char *name = path.Peek_Buffer();
	if (!name || std::strpbrk(name, "/:")) return nullptr;
	if (const auto *slash = std::strrchr(name, '\\')) name = slash + 1;
	return *name ? name : nullptr;
}

template<class CanRead>
static unsigned Prepare_M13_Troop_Voices(A35TroopWaves &bank, FileFactoryClass &factory,
	unsigned budget, CanRead can_read)
{
	unsigned ready = 0;
	Visit_M13_Remarks({"MX0INTRO014", "MX0_GDITROOPER1_063", "MX0_GDITROOPER3_064",
		"MX0_GDITROOPER2_062", "MX0_GDITROOPER4_058", "MX0_GDITROOPER3_053",
		"M00STOC_002IN_NEMG_SND", "MX0INTRO015", "MX0CON001", "MX0CON002",
		"MX0INTRO008b", "MX0INTRO008", "MX0INTRO012"}, [&](int id) {
		if (budget < 12 || !can_read()) return false;
		const char *name = M13_Remark_Member(id);
		if (!name) return true;
		const unsigned before = bank.Bytes();
		if (bank.Prepare(factory, name, budget < 32768U ? budget : 32768U)) {
			budget -= bank.Bytes() - before;
			++ready;
		}
		return true;
	}, true);
	return ready;
}
