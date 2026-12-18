#include "renegade_vita_direct_ip_dialog.h"

#include "a4_frontend_lifecycle_boundary.h"
#include "renegade_network_provider.h"
#include "resource.h"
#include "popupdialog.h"
#include "editctrl.h"

namespace {
bool cancel_requested = false;
class DirectIPPopup;
DirectIPPopup *active_popup = NULL;
// The shared LAN template stores IDC_STATIC (-1) as an unsigned WORD.
constexpr int AddressHint = 0xffff;
const WCHAR AddressFormat[] = L"Enter IPv4[:port] or tt://IPv4:port";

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
	DirectIPPopup() : PopupDialogClass(IDD_MP_CHANGE_LAN_NICKNAME), Waiting(false)
	{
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
			edit->Set_Text(L"");
			edit->Set_Focus();
		}
		PopupDialogClass::On_Init_Dialog();
	}

	void On_Command(int control, int message, DWORD parameter) override
	{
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
		Enable_Dlg_Item(IDOK, valid);
		Set_Dlg_Item_Text(AddressHint, valid ? L"Select OK to connect" : AddressFormat);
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
	void Finish()
	{
		if (!Waiting) return;
		Waiting = false;
		End_Dialog();
	}

private:
	bool Waiting;
};
}

bool RenegadeVitaDirectIPDialog::DoDialog()
{
	cancel_requested = false;
	DirectIPPopup *dialog = new DirectIPPopup;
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
