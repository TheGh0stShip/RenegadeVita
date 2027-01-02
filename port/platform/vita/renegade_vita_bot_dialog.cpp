#include "renegade_match_bots.h"
#include "resource.h"
#include "popupdialog.h"
#include "dialogmgr.h"
#include "dialogcontrol.h"
#include "buttonctrl.h"
#include "listctrl.h"
#include "tabctrl.h"
#include "dialogresource.h"
#if defined(__vita__) && RENEGADE_VITA_DEVELOPMENT_CHECKPOINT
#include "a30_vita_runtime.h"
#endif

namespace RenegadeMatchBots {
namespace {
int practice = 0;
int lan = 0;
constexpr int Hint = 0xffff; // IDC_STATIC in the original resource

bool Step_Count(int &count, int limit, bool increase, bool repeat)
{
	const int before = count;
	if (increase) {
		if (count < limit) ++count;
		else if (!repeat) count = 0;
	} else {
		if (count > 0) --count;
		else if (!repeat) count = limit;
	}
	return count != before;
}

class HostCountButton final : public ButtonCtrlClass {
public:
	void Init(DialogBaseClass &owner, DialogControlClass &save, RectClass rect, int humans)
	{
		Set_Parent(&owner);
		Set_Style(save.Get_Style() & ~DWORD(BS_BITMAP | WS_DISABLED));
		Set_ID(HostCountID);
		Set_Window_Rect(rect);
		On_Create();
		owner.Add_Control(this);
		Limit_To(humans);
	}

	void Limit_To(int humans)
	{
		const int capacity = Capacity(humans);
		if (capacity == Limit) return;
		Limit = capacity;
		// The player-count edit can be empty between keystrokes. Keep
		// the preference until the user edits the bot count itself.
		Update();
	}

	void Step(bool increase, bool repeat)
	{
		int next = Value();
		if (Step_Count(next, Limit, increase, repeat)) {
			Count = next;
			Update();
		}
	}

	int Value() const { return Count <= Limit ? Count : Limit; }

private:
	// The same control is reachable by touch and the PSTV pointer. Honor
	// WWUI's release outside cancellation without also clicking Start Game.
	void On_LButton_DblClk(const Vector2 &point) override
	{
		// WWUI sends a double-click in place of a second press.
		ButtonCtrlClass::On_LButton_Down(point);
	}

	void On_LButton_Up(const Vector2 &point) override
	{
		const bool inside = WasButtonPressedOnMe && Rect.Contains(point);
		WasButtonPressedOnMe = false;
		ButtonCtrlClass::On_LButton_Up(point);
		if (inside) Step(point.X >= (Rect.Left + Rect.Right) * 0.5f, false);
	}

	void Update()
	{
		WideStringClass value;
		value.Format(Limit < MaxExtra ? L"Bot Count   < %d >   Max %d" :
			Value() > 8 ? L"Bot Count   < %d >   High load" :
			L"Bot Count   < %d >", Value(), Limit);
		Set_Text(value);
#if defined(__vita__) && RENEGADE_VITA_DEVELOPMENT_CHECKPOINT
		A30_Vita_Log("A4 local bots: lan=1 extra=%d limit=%d inline=1\n", Value(), Limit);
#endif
	}

	int Count = lan;
	int Limit = -1;
};

HostCountButton *Host_Count(DialogBaseClass &owner)
{
	// This ID is installed only by Add_Host_Count on the original LAN menu.
	return static_cast<HostCountButton *>(owner.Get_Dlg_Item(HostCountID));
}

bool Focus(DialogControlClass *target)
{
	if (!target || !target->Is_Visible() || !target->Is_Enabled()) return false;
	target->Set_Focus();
	return true;
}

bool Move_Map(ListCtrlClass &list, int direction)
{
	const int current = list.Get_Curr_Sel();
	const int next = current + direction;
	if (current < 0 || current >= list.Get_Entry_Count() || next < 0 ||
		next >= list.Get_Entry_Count()) return true;
	// These single-column text rows are read in order by the original
	// Map Cycle On_Apply. Copy the strings before altering either row.
	const WideStringClass a(list.Get_Entry_Text(current, 0));
	const WideStringClass b(list.Get_Entry_Text(next, 0));
	list.Set_Entry_Text(current, 0, b);
	list.Set_Entry_Text(next, 0, a);
	list.Set_Curr_Sel(next);
	return true;
}

class PracticeBotDialog final : public PopupDialogClass {
public:
	// The nickname editor uses the same resource. Only skip the main
	// menu intro when this exact selector is confirming to its owner.
	static bool Confirming(const DialogBaseClass *owner, const DialogBaseClass *previous)
	{
		return Closing && Closing == previous && &Closing->Owner == owner;
	}

	PracticeBotDialog(DialogBaseClass &owner, int command) :
		PopupDialogClass(IDD_MP_CHANGE_LAN_NICKNAME),
		Owner(owner), Command(command),
		Extra(practice)
	{
		Owner.Add_Ref();
	}

	~PracticeBotDialog() override { Owner.Release_Ref(); }

	void On_Init_Dialog() override
	{
		Set_Title(L"Practice bots");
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
		if (Step_Count(Extra, Capacity(1), key == VK_RIGHT, (data & 0x40000000) != 0)) Update_Count();
		return true;
	}

	void On_Command(int control, int message, DWORD param) override
	{
		if (control != IDOK && control != IDCANCEL) {
			PopupDialogClass::On_Command(control, message, param);
			return;
		}
		// WWUI reactivates the owner inside End_Dialog. The main menu
		// shuts down old game data on activation, so start only after it
		// has regained focus. Keep the popup alive through both callbacks.
		Add_Ref();
		const bool confirm = control == IDOK && Is_Running() && Is_Active();
		auto *saved = Closing;
		Closing = confirm ? this : nullptr;
		End_Dialog();
		Closing = saved;
		if (confirm && Owner.Is_Running() && DialogMgrClass::Get_Active_Dialog() == &Owner) {
			practice = Extra;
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
		Set_Dlg_Item_Text(Hint, Extra > 8 ? L"Left / Right    More bots can lower FPS" :
			Extra == 8 ? L"Left / Right    Recommended" :
			L"Left / Right    Map bots stay in play");
#if defined(__vita__) && RENEGADE_VITA_DEVELOPMENT_CHECKPOINT
		A30_Vita_Log("A4 local bots: lan=0 extra=%d\n", Extra);
#endif
	}

	DialogBaseClass &Owner;
	const int Command;
	int Extra;
	static PracticeBotDialog *Closing;
};

PracticeBotDialog *PracticeBotDialog::Closing = nullptr;
}

bool Confirming_Practice(const DialogBaseClass *owner, const DialogBaseClass *previous)
{
	return PracticeBotDialog::Confirming(owner, previous);
}

void Add_Host_Count(DialogBaseClass &owner, int humans)
{
	if (owner.Get_Dlg_Item(HostCountID)) return;
	auto *back = owner.Get_Dlg_Item(IDC_MENU_BACK_BUTTON);
	auto *save = owner.Get_Dlg_Item(IDC_SAVELOAD_BUTTON);
	if (!back || !save) return;
	RectClass rect = save->Get_Window_Rect();
	const float gutter = rect.Height() * 0.55f;
	rect.Left = back->Get_Window_Rect().Right + gutter;
	rect.Right = save->Get_Window_Rect().Left - gutter;
	if (rect.Width() <= 0) return;
	(new HostCountButton)->Init(owner, *save, rect, humans);
}

void Limit_Host_Count(DialogBaseClass &owner, int humans)
{
	if (auto *count = Host_Count(owner)) count->Limit_To(humans);
}

void Apply_Host_Count(DialogBaseClass &owner, int humans)
{
	auto *count = Host_Count(owner);
	if (count) count->Limit_To(humans);
	lan = count ? count->Value() : 0;
}

bool Handle_Host_Key(DialogBaseClass &owner, DialogBaseClass *maps, unsigned key, unsigned data)
{
	auto *focus = DialogMgrClass::Get_Focus();
	if (!focus || DialogMgrClass::Get_Capture()) return false;
	const bool repeat = (data & 0x40000000U) != 0;
	auto *count = Host_Count(owner);
	auto *start = owner.Get_Dlg_Item(IDC_MENU_MP_LAN_START_BUTTON);
	auto *save = owner.Get_Dlg_Item(IDC_SAVELOAD_BUTTON);
	auto *back = owner.Get_Dlg_Item(IDC_MENU_BACK_BUTTON);
	auto *tab = owner.Get_Dlg_Item(IDC_TABCTRL);
	if (focus == count) {
		if (key == VK_LEFT || key == VK_RIGHT) {
			count->Step(key == VK_RIGHT, repeat);
			return true;
		}
		if (key == VK_RETURN || key == VK_SPACE || key == VK_DOWN) return repeat || Focus(start);
		if (key == VK_UP) return repeat || Focus(tab);
		if (key == VK_TAB) return Focus(save);
	}
	if ((focus == start && key == VK_DOWN) || (focus == save && key == VK_LEFT) ||
		(focus == back && key == VK_RIGHT)) return repeat || Focus(count);
	if (focus == start && key == VK_LEFT) return repeat || Focus(save);
	if (focus == save && key == VK_RIGHT) return repeat || Focus(start);
	if (!maps || !tab || !tab->As_TabCtrlClass()) return false;
	// The map page is always the final tab. Jump there from the footer
	// without stealing shoulder inputs from lists, edits or combo boxes.
	auto *tabs = tab->As_TabCtrlClass();
	if (focus == tab || focus == count || focus == save || focus == start || focus == back) {
		if (key == VK_PRIOR || key == VK_NEXT) {
			if (repeat || tabs->Get_Tab_Count() <= 0) return true;
			int size = tabs->Get_Tab_Count();
			tabs->Set_Curr_Tab((tabs->Get_Curr_Tab() + (key == VK_NEXT ? 1 : size - 1)) % size);
			return Focus(tab);
		}
	}
	if (!maps->Is_Visible()) return false;
	auto *available = maps->Get_Dlg_Item(IDC_AVAILABLE_MAP_LIST_CTRL);
	auto *cycle = maps->Get_Dlg_Item(IDC_MAP_CYCLE_LIST_CTRL);
	if (focus == tab && (key == VK_DOWN || key == VK_RETURN)) return repeat || Focus(available);
	if (focus == available && key == VK_RIGHT) return repeat || Focus(cycle);
	if (focus == available && key == VK_LEFT) return repeat || Focus(tab);
	if (focus == cycle && key == VK_LEFT) return repeat || Focus(available);
	if (focus == cycle && key == VK_RIGHT) return repeat || Focus(start);
	if (focus == cycle && (key == VK_PRIOR || key == VK_NEXT) && cycle->As_ListCtrlClass())
		return repeat || Move_Map(*cycle->As_ListCtrlClass(), key == VK_PRIOR ? -1 : 1);
	return false;
}

int Selected(Mode mode)
{
	return mode == Mode::LAN ? lan : practice;
}

void Choose_Practice(DialogBaseClass &owner, int command)
{
	auto *dialog = new PracticeBotDialog(owner, command);
	dialog->Start_Dialog();
	dialog->Release_Ref();
}
}
