#include "renegade_vita_direct_ip_dialog.h"

#include "a4_frontend_lifecycle_boundary.h"
#include "renegade_network_provider.h"
#include "renegade_vita_network_text.h"
#include "resource.h"
#include "popupdialog.h"
#include "editctrl.h"
#include <string.h>
#ifdef __vita__
#include "a30_vita_runtime.h"
#include "dialogresource.h"
#include "menudialog.h"
#include "listctrl.h"
#include "renegade_vita_server_list.h"
#include "renegade_w3d_directory.h"
#include <unistd.h>
#endif

namespace {
bool TT_Setup_Ready()
{
#ifdef __vita__
	return access("ux0:data/renegade/user/config/tt-identity-v1.txt", R_OK) == 0;
#else
	return true;
#endif
}

bool cancel_requested = false;
class DirectIPPopup;
DirectIPPopup *active_popup = NULL;
// The shared LAN template stores IDC_STATIC (-1) as an unsigned WORD.
constexpr int AddressHint = 0xffff;
const WCHAR AddressFormat[] = RENEGADE_VITA_ADDRESS_FORMAT;

bool Is_Endpoint_Space(unsigned long c)
{
	return c == 0x20UL || (c >= 0x09UL && c <= 0x0dUL);
}

// IME/edit text may carry surrounding blanks; the strict IPv4 parser does not
// accept them, so trim ASCII whitespace before narrowing. Compare as unsigned
// so a signed 32-bit wchar_t cannot slip negative values past the ASCII gate.
bool Narrow_Endpoint(const WCHAR *source, char *destination, unsigned capacity)
{
	if (source == NULL || destination == NULL || capacity == 0U) return false;
	while (*source != 0 && Is_Endpoint_Space(static_cast<unsigned long>(*source))) ++source;
	unsigned index = 0U;
	for (; source[index] != 0; ++index) {
		const unsigned long c = static_cast<unsigned long>(source[index]);
		if (index + 1U >= capacity || c > 0x7fUL) return false;
		destination[index] = static_cast<char>(c);
	}
	while (index != 0U && Is_Endpoint_Space(static_cast<unsigned char>(destination[index - 1U]))) --index;
	destination[index] = '\0';
	return index != 0U;
}

bool Is_Valid_Endpoint(const WCHAR *text, char *endpoint, unsigned capacity)
{
	if (!Narrow_Endpoint(text, endpoint, capacity)) return false;
	RenegadeNetworkProvider::Endpoint parsed;
	bool tt_client = false;
	return RenegadeNetworkProvider::Parse_Client_Request(endpoint, 4848, parsed, tt_client);
}

class DirectIPPopup final : public PopupDialogClass {
public:
	explicit DirectIPPopup(const WCHAR *address = L"", bool waiting = false) :
		PopupDialogClass(IDD_MP_CHANGE_LAN_NICKNAME), Waiting(waiting)
	{
		unsigned i = 0;
		while (address[i] && i < 63) { Initial[i] = address[i]; ++i; }
		Initial[i] = 0;
		active_popup = this;
	}
	~DirectIPPopup() override
	{
		if (active_popup == this) active_popup = NULL;
	}

	void On_Init_Dialog() override
	{
		Set_Title(L"Direct IP");
		Set_Dlg_Item_Text(AddressHint, AddressFormat);
		Set_Dlg_Item_Text(IDC_MP_NICKNAME_STATIC, L"Server IP");
		Enable_Dlg_Item(IDOK, false);
		EditCtrlClass *edit = static_cast<EditCtrlClass *>(Get_Dlg_Item(IDC_NICKNAME_EDIT));
		if (edit != NULL) {
			edit->Set_Text_Limit(63);
			edit->Set_Text(Initial);
			if (!Waiting) edit->Set_Focus();
		}
		PopupDialogClass::On_Init_Dialog();
		if (edit && Initial[0]) On_EditCtrl_Change(edit, IDC_NICKNAME_EDIT);
	}

	void On_Command(int control, int message, DWORD parameter) override
	{
		if (control == IDOK && !Is_Dlg_Item_Enabled(IDOK)) return;
		if (control == IDOK && !Waiting) {
			char endpoint[64];
			if (Is_Valid_Endpoint(Get_Dlg_Item_Text(IDC_NICKNAME_EDIT), endpoint,
				sizeof(endpoint)) && A4_Frontend_Latch_Direct_IP(endpoint)) {
				Waiting = true;
				Set_Title(L"Connecting");
				Set_Dlg_Item_Text(AddressHint, L"Connecting to server...");
				Enable_Dlg_Item(IDOK, false);
				Enable_Dlg_Item(IDC_NICKNAME_EDIT, false);
			}
		} else if (control == IDCANCEL && Waiting) {
			Waiting = false;
			cancel_requested = true;
		}
		PopupDialogClass::On_Command(control, message, parameter);
	}

	void On_EditCtrl_Change(EditCtrlClass *edit, int id) override
	{
		if (Waiting || id != IDC_NICKNAME_EDIT || edit == NULL) return;
		char endpoint[64];
		const bool valid = Is_Valid_Endpoint(edit->Get_Text(), endpoint, sizeof(endpoint));
		if (valid && !strncmp(endpoint, "tt://", 5) && !TT_Setup_Ready()) {
			Enable_Dlg_Item(IDOK, false);
			Set_Dlg_Item_Text(AddressHint, RENEGADE_VITA_ADDRESS_NEEDS_IDENTITY);
			return;
		}
		Enable_Dlg_Item(IDOK, valid);
		Set_Dlg_Item_Text(AddressHint, valid ? RENEGADE_VITA_ADDRESS_READY : AddressFormat);
		// Cross on the edit field reopens the IME. Return it to the button
		// after a valid edit, leaving connection initiation to the player.
		if (valid) {
			DialogControlClass *ok = Get_Dlg_Item(IDOK);
			if (ok != NULL) ok->Set_Focus();
		}
	}

	void On_EditCtrl_Enter_Pressed(EditCtrlClass *, int id) override
	{
		if (id == IDC_NICKNAME_EDIT && Is_Dlg_Item_Enabled(IDOK)) On_Command(IDOK, 0, 0);
	}

	bool Is_Waiting() const { return Waiting; }
	void Progress(const WCHAR *title, const WCHAR *text)
	{
		if (!Waiting) return;
		Set_Title(title);
		Set_Dlg_Item_Text(IDC_MP_NICKNAME_STATIC, L"Progress");
		Set_Dlg_Item_Text(AddressHint, L"Circle to cancel");
		Enable_Dlg_Item(IDOK, false);
		Enable_Dlg_Item(IDC_NICKNAME_EDIT, false);
		auto *edit = static_cast<EditCtrlClass *>(Get_Dlg_Item(IDC_NICKNAME_EDIT));
		if (edit) edit->Set_Text(text);
	}
	void Finish()
	{
		if (!Waiting) return;
		Waiting = false;
		End_Dialog();
	}

private:
	bool Waiting;
	WCHAR Initial[64];
};
}

bool RenegadeVitaDirectIPDialog::DoDialog()
{
#ifdef __vita__
	return Open_Server_Browser();
#else
	return Open_Address(L"");
#endif
}

bool RenegadeVitaDirectIPDialog::Open_Address(const WCHAR *address)
{
	cancel_requested = false;
	DirectIPPopup *dialog = new DirectIPPopup(address);
	if (dialog == NULL) return false;
	dialog->Start_Dialog();
	dialog->Release_Ref();
	return true;
}

bool RenegadeVitaDirectIPDialog::Take_Cancel_Request()
{
	const bool requested = cancel_requested;
	cancel_requested = false;
	return requested;
}

void RenegadeVitaDirectIPDialog::Finish_Connection()
{
	if (active_popup != NULL && active_popup->Is_Waiting()) active_popup->Finish();
}

void RenegadeVitaDirectIPDialog::Show_Progress(const wchar_t *title, const wchar_t *text)
{
	// A one-shot launch has no address popup. Give it the same WWUI owner.
	if (!active_popup) {
		auto *dialog = new DirectIPPopup(L"", true);
		if (!dialog) return;
		dialog->Start_Dialog();
		dialog->Release_Ref();
	}
	if (active_popup) active_popup->Progress(title, text);
}

#ifdef __vita__
namespace {
using namespace RenegadeNetworkProvider;
void Widen(const char *text, WCHAR (&out)[64])
{
	unsigned i = 0;
	while (i < 63 && text[i]) { out[i] = static_cast<unsigned char>(text[i]); ++i; }
	out[i] = 0;
}

class ServerBrowser final : public MenuDialogClass {
	ListCtrlClass *list = NULL;
	Directory directory{};
	bool loading = false;

	void Refresh()
	{
		directory.count = 0;
		list->Delete_All_Entries();
		Enable_Dlg_Item(IDC_JOIN_GAME_BUTTON, false);
		Enable_Dlg_Item(IDC_REFRESH_GAME_LIST, false);
		Set_Dlg_Item_Text(IDC_MP_NICKNAME_STATIC, RENEGADE_VITA_SERVERS_LOADING);
		Refresh_Directory();
		loading = true;
	}

	void Choose(int index)
	{
		if (index < 0 || unsigned(index) >= directory.count || active_popup) return;
		A30_Vita_Log("A4 browser: reviewing row=%d join_pending=0 directory_rows=%u\n",
			index, static_cast<unsigned>(directory.count));
		WCHAR address[64];
		Widen(directory.rows[index].address, address);
		RenegadeVitaDirectIPDialog::Open_Address(address);
	}
public:
	ServerBrowser() : MenuDialogClass(IDD_MP_LAN_GAME_LIST) {}
	void On_Init_Dialog() override
	{
		list = static_cast<ListCtrlClass *>(Get_Dlg_Item(IDC_GAME_LIST_CTRL));
		Set_Dlg_Item_Text(IDC_MENU_MP_LAN_HOST_BUTTON, L"Direct IP");
		Renegade_Vita_Set_Up_Server_List(this);
		MenuDialogClass::On_Init_Dialog();
		if (!list) { Enable_Dlg_Item(IDC_JOIN_GAME_BUTTON, false); return; }
		list->Add_Column(L"Server", 0.51f, Vector3(1,1,1));
		list->Add_Column(L"Map", 0.31f, Vector3(1,1,1));
		list->Add_Column(L"Time", 0.18f, Vector3(1,1,1));
		Refresh();
	}
	void On_Frame_Update() override
	{
		MenuDialogClass::On_Frame_Update();
		if (!loading) return;
		const auto status = Read_Directory(directory);
		if (status == DirectoryState::Loading) return;
		loading = false;
		Enable_Dlg_Item(IDC_REFRESH_GAME_LIST, true);
		Set_Dlg_Item_Text(IDC_MP_NICKNAME_STATIC, status == DirectoryState::MissingCA ? RENEGADE_VITA_SERVERS_NEED_CA :
			status != DirectoryState::Ready ? RENEGADE_VITA_SERVERS_UNAVAILABLE :
			directory.count ? RENEGADE_VITA_SERVERS_READY : RENEGADE_VITA_SERVERS_NONE);
		for (unsigned i = 0; i < directory.count; ++i) {
			const auto &row = directory.rows[i];
			WCHAR text[64];
			Widen(row.name, text);
			if (list->Insert_Entry(i, text) != int(i)) break;
			Widen(row.map, text);
			list->Set_Entry_Text(i, 1, text);
			Widen(row.remaining, text);
			list->Set_Entry_Text(i, 2, text);
		}
		A30_Vita_Log("A4 browser: status=%d servers=%u displayed=%d\n",
			int(status), directory.count, list->Get_Entry_Count());
		if (list->Get_Entry_Count()) {
			list->Set_Curr_Sel(0);
			Enable_Dlg_Item(IDC_JOIN_GAME_BUTTON, true);
			if (!active_popup) list->Set_Focus();
		}
	}
	void On_ListCtrl_DblClk(ListCtrlClass *, int id, int index) override
	{
		if (id == IDC_GAME_LIST_CTRL) Choose(index);
	}
	void On_Command(int id, int message, DWORD param) override
	{
		if (id == IDC_MENU_MP_LAN_HOST_BUTTON) RenegadeVitaDirectIPDialog::Open_Address(L"");
		else if (id == IDC_REFRESH_GAME_LIST && list && !loading) Refresh();
		else if (id == IDC_JOIN_GAME_BUTTON && list) Choose(list->Get_Curr_Sel());
		else MenuDialogClass::On_Command(id, message, param);
	}
};
}
bool RenegadeVitaDirectIPDialog::Open_Server_Browser()
{
	auto *browser = new ServerBrowser;
	if (!browser) return false;
	browser->Start_Dialog();
	browser->Release_Ref();
	return true;
}
#endif

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
