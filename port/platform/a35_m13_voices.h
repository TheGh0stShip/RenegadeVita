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

// First six streamed remarks in the M13 opening. Resolve the active
// language through the same records as ActiveConversationClass.
template<class Visitor>
static void Visit_M13_Remarks(std::initializer_list<const char *> names, Visitor visit)
{
	for (const char *name : names) {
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

template<class Visitor>
static void Visit_M13_Opening_Voices(Visitor visit)
{
	Visit_M13_Remarks({"MX0INTRO002", "MX0INTRO003", "MX0INTRO004",
		"MX0INTRO005", "MX0INTRO006", "MX0INTRO007"}, visit);
}

// Short resident lines measured on the PSTV before and after control.
// Preserve the normal WWAudio decision between 2D, 3D and streaming.
template<class CanRead>
static unsigned Prepare_M13_Troop_Voices(A35OpeningStreams &bank, FileFactoryClass &factory,
	unsigned budget, CanRead can_read)
{
	unsigned ready = 0;
	Visit_M13_Remarks({"MX0INTRO014", "MX0_GDITROOPER1_063", "MX0_GDITROOPER3_064",
		"MX0_GDITROOPER2_062", "MX0_GDITROOPER4_058", "MX0_GDITROOPER3_053"}, [&](int id) {
		if (budget < 12 || !can_read()) return false;
		auto *def = DefinitionMgrClass::Find_Definition(id, false);
		if (!def || def->Get_Class_ID() != CLASSID_SOUND) return true;
		const auto &path = static_cast<AudibleSoundDefinitionClass *>(def)->Get_Filename();
		const char *name = path.Peek_Buffer();
		if (!name || std::strpbrk(name, "/:")) return true;
		if (const auto *slash = std::strrchr(name, '\\')) name = slash + 1;
		if (!*name) return true;
		auto *file = factory.Get_File(name);
		if (!file) return true;
		if (file->Open(FileClass::READ)) {
			const int size = file->Size();
			if (size >= 12 && unsigned(size) <= budget && size <= 32768) {
				auto *data = static_cast<unsigned char *>(std::malloc(size));
				if (data && file->Read(data, size) == size && bank.Remember(name, data, size)) {
					budget -= size;
					++ready;
				}
				std::free(data);
			}
			file->Close();
		}
		factory.Return_File(file);
		return true;
	});
	return ready;
}
