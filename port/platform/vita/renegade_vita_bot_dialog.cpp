#include "renegade_match_bots.h"
#include "resource.h"
#include "popupdialog.h"
#include "dialogmgr.h"
#include "dialogcontrol.h"
#if defined(__vita__) && RENEGADE_VITA_DEVELOPMENT_CHECKPOINT
#include "a30_vita_runtime.h"
#endif

namespace RenegadeMatchBots {
namespace {
int practice = 0;
int lan = 0;
constexpr int Hint = 0xffff; // IDC_STATIC in the original resource

class BotDialog final : public PopupDialogClass {
public:
	BotDialog(DialogBaseClass &owner, int command, Mode mode, int limit) :
		PopupDialogClass(IDD_MP_CHANGE_LAN_NICKNAME),
		Owner(owner), Command(command), Game(mode), Limit(limit),
		Extra(Selected(mode) <= limit ? Selected(mode) : limit)
	{
		Owner.Add_Ref();
	}

	~BotDialog() override { Owner.Release_Ref(); }

	void On_Init_Dialog() override
	{
		Set_Title(Game == Mode::LAN ? L"LAN bots" : L"Practice bots");
		auto *edit = Get_Dlg_Item(IDC_NICKNAME_EDIT);
		auto *label = Get_Dlg_Item(IDC_MP_NICKNAME_STATIC);
		if (edit && label && Get_Dlg_Item(Hint)) {
			edit->Enable(false);
			edit->Show(false);
			RectClass rect = label->Get_Window_Rect();
			const RectClass &hint = Get_Dlg_Item(Hint)->Get_Window_Rect();
			rect.Left = hint.Left;
			rect.Right = hint.Right;
			label->Set_Window_Rect(rect);
			label->Set_Style((label->Get_Style() & ~DWORD(SS_TYPEMASK)) | SS_CENTER);
		}
		Update_Count();
		PopupDialogClass::On_Init_Dialog();
		if (auto *ok = Get_Dlg_Item(IDOK)) ok->Set_Focus();
	}

	bool On_Key_Down(uint32 key, uint32 data) override
	{
		if (key != VK_LEFT && key != VK_RIGHT) return PopupDialogClass::On_Key_Down(key, data);
		const bool repeat = (data & 0x40000000) != 0;
		if (key == VK_LEFT) {
			if (Extra > 0) --Extra;
			else if (!repeat) Extra = Limit;
		} else {
			if (Extra < Limit) ++Extra;
			else if (!repeat) Extra = 0;
		}
		Update_Count();
		return true;
	}

	void On_Command(int control, int message, DWORD param) override
	{
		if (control != IDOK && control != IDCANCEL) {
			PopupDialogClass::On_Command(control, message, param);
			return;
		}
		// End_Dialog releases the manager's reference. Keep both dialogs
		// alive until the original start command has finished running.
		Add_Ref();
		End_Dialog();
		if (control == IDOK && Owner.Is_Running() && DialogMgrClass::Get_Active_Dialog() == &Owner) {
			(Game == Mode::LAN ? lan : practice) = Extra;
			Owner.On_Command(Command, Confirmed, 0);
		}
		Release_Ref();
	}

private:
	void Update_Count()
	{
		WideStringClass text;
		text.Format(Extra == 1 ? L"<  %d extra bot  >" : L"<  %d extra bots  >", Extra);
		Set_Dlg_Item_Text(IDC_MP_NICKNAME_STATIC, text);
		Set_Dlg_Item_Text(Hint, Limit < MaxExtra ? L"Reduce player slots for more bots" :
			Extra > 8 ? L"Left / Right    More bots can lower FPS" :
			Game == Mode::LAN ? L"Left / Right    Human slots stay open" :
				L"Left / Right    Map bots stay in play");
#if defined(__vita__) && RENEGADE_VITA_DEVELOPMENT_CHECKPOINT
		A30_Vita_Log("A4 local bots: lan=%d extra=%d\n", Game == Mode::LAN, Extra);
#endif
	}

	DialogBaseClass &Owner;
	const int Command;
	const Mode Game;
	const int Limit;
	int Extra;
};
}

int Selected(Mode mode)
{
	return mode == Mode::LAN ? lan : practice;
}

void Choose(DialogBaseClass &owner, int command, Mode mode, int humans)
{
	BotDialog *dialog = new BotDialog(owner, command, mode, Capacity(humans));
	dialog->Start_Dialog();
	dialog->Release_Ref();
}
}
