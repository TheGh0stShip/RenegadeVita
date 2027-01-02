// Drives the original single-player dialogs with the controller's keys only.
// Every focusable control must be reachable with the D-pad, check boxes and
// key bindings must work from Cross, and held arrows must scroll.

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "a4_frontend_lifecycle_boundary.h"
#include "a31_interactive_runtime_policy.h"
#include "always.h"
#include "campaign.h"
#include "checkboxctrl.h"
#include "comboboxctrl.h"
#include "dialogbase.h"
#include "dialogcontrol.h"
#include "dialogmgr.h"
#include "dialogtransition.h"
#include "dialogtests.h"
#include "dialogtext.h"
#include "dinput.h"
#include "directinput.h"
#include "ffactory.h"
#include "dlgcncreference.h"
#include "dlgcontrols.h"
#include "dlgcontrolsaveload.h"
#include "dlgevaencyclopedia.h"
#include "dlghelpscreen.h"
#include "dlgloadspgame.h"
#include "dlgmovieoptions.h"
#include "dlgsavegame.h"
#include "dlgmessagebox.h"
#include "dlgtechoptions.h"
#include "evasettings.h"
#include "imagectrl.h"
#include "input.h"
#include "inputconfigmgr.h"
#include "inputctrl.h"
#include "listctrl.h"
#include "loadingscreen.h"
#include "menuentryctrl.h"
#include "buttonctrl.h"
#include "editctrl.h"
#include "renegade_ui_pointer_tokens.h"
#include "renegade_mission_ranks.h"
#include "renegade_file_factory.h"
#include "renegade_find_files.h"
#include "renegade_vita_control_labels.h"
#include "renegade_vita_help_screen.h"
#include "renegade_vita_loading_caps.h"
#include "renegade_vita_server_list.h"
#include "renegade_vita_text.h"
#include "vita/renegade_vita_direct_ip_dialog.h"
#include "wwstring.h"
#include "mapctrl.h"
#include "dialogresource.h"
#include "resource.h"
#include "popupdialog.h"
#include "renegade_match_bots.h"
#include "dlgmplanhostoptions.h"
#include "gamedata.h"
#include "scorescreen.h"
#include "rawfile.h"
#include "sliderctrl.h"
#include "stylemgr.h"
#include "tabctrl.h"
#include "translatedb.h"
#include "renegade_rank_warning.h"
#include "useroptions.h"
#include "vehicle.h"
#include "ww3d.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <set>
#include <string>
#include <thread>
#include <vector>
#include <sys/stat.h>
#include <unistd.h>

extern void A31_Host_Set_Menu_Pad(bool, unsigned char, unsigned char, bool, int, float);

namespace {

void Frames(unsigned count)
{
	for (unsigned frame = 0; frame < count; ++frame) {
		WW3D::Sync(WW3D::Get_Sync_Time() + 16U);
		DialogMgrClass::On_Frame_Update();
		DialogMgrClass::Render();
	}
}

void Hold(int key, bool down)
{
	A4_Frontend_Set_Test_WWUI_Key_State(key, down);
	A4_Frontend_Pump_WWUI_Key_Transitions();
}

void Press(int key)
{
	Hold(key, true);
	Hold(key, false);
}

// The engine is built without RTTI and not every control overrides its As_
// cast. Dialogs create the exact control classes, so compare virtual tables.
template <class CONTROL>
CONTROL *As(DialogControlClass *control)
{
	static DialogControlClass *const sample = new CONTROL;
	if (control == NULL) return NULL;
	return memcmp(control, sample, sizeof(void *)) == 0 ?
		static_cast<CONTROL *>(control) : NULL;
}

const char *Kind(DialogControlClass *control)
{
	if (As<TabCtrlClass>(control)) return "tab";
	if (As<CheckBoxCtrlClass>(control)) return "check";
	if (As<SliderCtrlClass>(control)) return "slider";
	if (As<ListCtrlClass>(control)) return "list";
	if (As<InputCtrlClass>(control)) return "binding";
	if (As<ComboBoxCtrlClass>(control)) return "combo";
	if (As<EditCtrlClass>(control)) return "edit";
	if (As<MenuEntryCtrlClass>(control)) return "entry";
	if (As<ButtonCtrlClass>(control)) return "button";
	return "other";
}

std::vector<DialogControlClass *> Focusable(DialogBaseClass *dialog)
{
	std::vector<DialogControlClass *> controls;
	DialogControlClass *control = NULL;
	for (;;) {
		control = dialog->Find_Next_Control(control, 1);
		if (control == NULL ||
			std::find(controls.begin(), controls.end(), control) != controls.end()) break;
		controls.push_back(control);
	}
	return controls;
}

DialogControlClass *Find(DialogBaseClass *dialog, int id)
{
	for (DialogControlClass *control : Focusable(dialog))
		if (control->Get_ID() == id) return control;
	return NULL;
}

// Left and Right change a tab or a value, so only the other axis is a move.
unsigned Unreachable(DialogBaseClass *dialog, const char *name)
{
	const std::vector<DialogControlClass *> controls = Focusable(dialog);
	// Delete belongs to a saved game, never a replay. Explore every edge
	// from the same selection that supplied the focusable controls.
	ListCtrlClass *load_list = dialog->Get_Dlg_ID() == IDD_MENU_LOAD_SP_GAME ?
		static_cast<ListCtrlClass *>(dialog->Get_Dlg_Item(IDC_LOAD_GAME_LIST_CTRL)) : NULL;
	const int load_row = load_list ? load_list->Get_Curr_Sel() : -1;
	unsigned lost = 0U;
	for (DialogControlClass *start : controls) {
		std::set<DialogControlClass *> seen;
		std::vector<DialogControlClass *> open(1, start);
		while (!open.empty()) {
			DialogControlClass *from = open.back();
			open.pop_back();
			if (!seen.insert(from).second) continue;
			const bool value = As<TabCtrlClass>(from) || As<SliderCtrlClass>(from) ||
				As<ComboBoxCtrlClass>(from);
			static const int keys[] = {VK_UP, VK_DOWN, VK_LEFT, VK_RIGHT};
			const unsigned key_count = value ? 2U : 4U;
			for (unsigned index = 0; index < key_count; ++index) {
				DialogMgrClass::Set_Focus(from);
				Press(keys[index]);
				DialogControlClass *next = DialogMgrClass::Get_Focus();
				if (DialogMgrClass::Get_Active_Dialog() != dialog || next == NULL) {
					printf("a31.dialog_controls %s: %s %d key %d lost the focus\n", name,
						Kind(from), from->Get_ID(), keys[index]);
					return lost + 1U;
				}
				if (!next->Is_Enabled() || !next->Is_Visible()) {
					printf("a31.dialog_controls %s: %s %d key %d reaches unusable %d\n", name,
						Kind(from), from->Get_ID(), keys[index], next->Get_ID());
					++lost;
				}
				open.push_back(next);
				if (load_row >= 0 && load_list->Get_Curr_Sel() != load_row) {
					// Set_Curr_Sel is silent. A real reverse step must also notify
					// the menu so its enabled controls follow the selected row.
					if (next != load_list || from != load_list) return lost + 1U;
					Press(load_list->Get_Curr_Sel() > load_row ? VK_UP : VK_DOWN);
					if (DialogMgrClass::Get_Active_Dialog() != dialog ||
						DialogMgrClass::Get_Focus() != load_list ||
						load_list->Get_Curr_Sel() != load_row) return lost + 1U;
				}
			}
		}
		for (DialogControlClass *control : controls) {
			if (seen.count(control) != 0U) continue;
			++lost;
			printf("a31.dialog_controls %s: %s %d cannot reach %s %d\n", name, Kind(start),
				start->Get_ID(), Kind(control), control->Get_ID());
		}
	}
	printf("a31.dialog_controls %s: controls=%zu lost=%u initial=%s\n", name,
		controls.size(), lost, controls.empty() ? "none" : Kind(controls[0]));
	return lost;
}

bool Check(const char *what, bool valid)
{
	printf("a31.dialog_controls_%s=%u\n", what, valid ? 1U : 0U);
	return valid;
}

DialogBaseClass *Opened(int id)
{
	Frames(120U);
	DialogBaseClass *dialog = DialogMgrClass::Get_Active_Dialog();
	return dialog != NULL && dialog->Get_Dlg_ID() == id ? dialog : NULL;
}

void Close(DialogBaseClass *dialog)
{
	dialog->End_Dialog();
	Frames(120U);
}

bool Check_Bindings(DialogBaseClass *dialog)
{
	DialogControlClass *row = Find(dialog, IDC_HOTKEY1);
	if (row == NULL || As<InputCtrlClass>(row) == NULL) return false;
	const int function = int(As<InputCtrlClass>(row)->Get_User_Data()) - 1;
	const int before = Input::Get_Primary_Key_For_Function(function);

	// Passing over a row with the D-pad must leave the binding alone.
	DialogMgrClass::Set_Focus(row);
	DirectInput::Set_Last_Key_Pressed(DIK_DOWN);
	Press(VK_DOWN);
	Frames(1U);
	bool valid = Check("binding_kept_by_dpad", DialogMgrClass::Get_Focus() != row &&
		Input::Get_Primary_Key_For_Function(function) == before);

	// Cross asks for a button; the next one is bound.
	DialogMgrClass::Set_Focus(row);
	DirectInput::Set_Last_Key_Pressed(DIK_SPACE);
	Press(VK_RETURN);
	Frames(1U);
	valid = Check("binding_waits_after_cross",
		Input::Get_Primary_Key_For_Function(function) == before) && valid;
	DirectInput::Set_Last_Key_Pressed(DIK_UP);
	Press(VK_UP);
	Frames(1U);
	valid = Check("binding_set_after_cross", DialogMgrClass::Get_Focus() == row &&
		Input::Get_Primary_Key_For_Function(function) == DIK_UP) && valid;
	DialogMgrClass::Set_Focus(row);
	Press(VK_RETURN);
	DirectInput::Set_Last_Key_Pressed(DirectInput::BUTTON_JOYSTICK_A);
	Press(VK_PRIOR);
	Frames(60U);
	// The shoulder already fires, so the original asks before it moves.
	DialogBaseClass *prompt = DialogMgrClass::Get_Active_Dialog();
	DialogControlClass *yes = prompt != NULL && prompt != dialog ? prompt->Get_Dlg_Item(IDYES) : NULL;
	valid = Check("binding_prompts_for_used_shoulder", yes != NULL) && valid;
	if (yes != NULL) {
		DialogMgrClass::Set_Focus(yes);
		Press(VK_RETURN);
		Frames(60U);
	}
	valid = Check("binding_takes_shoulder", DialogMgrClass::Get_Active_Dialog() == dialog &&
		Input::Get_Primary_Key_For_Function(function) == DirectInput::BUTTON_JOYSTICK_A) && valid;
	A31_Interactive_Configure_Vita_Controls();
	return valid;
}

bool Check_Look_Tab(DialogBaseClass *dialog)
{
	DialogControlClass *control = Find(dialog, IDC_INVERT_MOUSE_CHECK);
	CheckBoxCtrlClass *check = control != NULL ? As<CheckBoxCtrlClass>(control) : NULL;
	control = Find(dialog, IDC_MOUSE_SENSITIVITY_SLIDER);
	SliderCtrlClass *slider = control != NULL ? As<SliderCtrlClass>(control) : NULL;
	if (check == NULL || slider == NULL) return false;

	const bool before = check->Get_Check();
	DialogMgrClass::Set_Focus(check);
	Press(VK_RETURN);
	bool valid = Check("cross_toggles_check_box", check->Get_Check() != before);
	Press(VK_RETURN);
	valid = Check("cross_toggles_check_box_back", check->Get_Check() == before) && valid;

	const int position = slider->Get_Pos();
	slider->Set_Pos(20);
	DialogMgrClass::Set_Focus(slider);
	DialogMgrClass::On_Frame_Update();
	Hold(VK_RIGHT, true);
	const bool one_step = slider->Get_Pos() == 21;
	for (unsigned step = 0; step < 40U; ++step) {
		std::this_thread::sleep_for(std::chrono::milliseconds(20));
		DialogMgrClass::On_Frame_Update();
		A4_Frontend_Pump_WWUI_Key_Transitions();
	}
	const int held = slider->Get_Pos();
	Hold(VK_RIGHT, false);
	printf("a31.dialog_controls_slider_held=%d\n", held);
	valid = Check("held_arrow_repeats_on_slider", one_step && held >= 25 && held <= 35) && valid;
	slider->Set_Pos(position);
	return valid;
}

template <class DIALOG>
bool Survey(const char *name, int id)
{
	START_DIALOG(DIALOG);
	DialogBaseClass *dialog = Opened(id);
	if (dialog == NULL) {
		printf("a31.dialog_controls %s: not opened\n", name);
		return false;
	}
	bool valid = DialogMgrClass::Get_Focus() != NULL;
	if (!valid) printf("a31.dialog_controls %s: opens without focus\n", name);
	DialogControlClass *first = DialogMgrClass::Get_Focus();
	if (first != NULL) printf("a31.dialog_controls %s: opens on %s %d\n", name, Kind(first), first->Get_ID());
	TabCtrlClass *tabs = NULL;
	for (DialogControlClass *control : Focusable(dialog))
		if (As<TabCtrlClass>(control) != NULL) tabs = As<TabCtrlClass>(control);
	for (int tab = 0; tab < (tabs != NULL ? tabs->Get_Tab_Count() : 1); ++tab) {
		if (tabs != NULL) {
			tabs->Set_Curr_Tab(tab);
			Frames(2U);
			printf("a31.dialog_controls %s: tab %d\n", name, tab);
		}
		valid = Unreachable(dialog, name) == 0U && valid;
	}

	// A tap on empty space clears the focus.
	DialogMgrClass::Set_Focus(NULL);
	Press(VK_DOWN);
	if (DialogMgrClass::Get_Focus() == NULL) {
		printf("a31.dialog_controls %s: D-pad does not recover the focus\n", name);
		valid = false;
	}
	Close(dialog);
	return valid;
}

// The EVA map has a pointer-only original: drag, zoom boxes and hovering.
struct MapProbe : MapCtrlClass {
	int hilighted = -1;
	void On_MapCtrl_Marker_Hilighted(MapCtrlClass *, int, int index) { hilighted = index; }
	bool Check_Keys()
	{
		Set_Advise_Sink(this);
		MapSize = Vector2(512, 512);
		Rect = RectClass(0, 0, 128, 128);
		Add_Marker(L"", Vector3(100, 0, 0), RectClass(0, 0, 31, 31));
		Add_Marker(L"", Vector3(0, -100, 0), RectClass(32, 0, 64, 32));
		On_Key_Down(VK_RETURN, 0);
		bool valid = hilighted == 0;
		const Vector2 first = ScrollPos;
		On_Key_Down(VK_RETURN, 0);
		valid = valid && hilighted == 1 && (first.X != ScrollPos.X || first.Y != ScrollPos.Y);
		On_Key_Down(VK_RETURN, 0);
		valid = valid && hilighted == 0;
		On_Key_Down(VK_NEXT, 0);
		valid = valid && Get_Zoom() == 1.25F;
		for (int step = 0; step < 8; ++step) On_Key_Down(VK_PRIOR, 0);
		valid = valid && Get_Zoom() == 0.5F && !On_Key_Down(VK_DOWN, 0);
		return Check("map_markers_and_zoom", valid);
	}
};

int Find_Load_Row(ListCtrlClass *list, const char *name)
{
	for (int row = 0; row < list->Get_Entry_Count(); ++row) {
		StringClass *file = static_cast<StringClass *>(
			Renegade_Ui_Pointer_From_Token(list->Get_Entry_Data(row, 2)));
		if (file != NULL && stricmp(file->Peek_Buffer(), name) == 0) return row;
	}
	return -1;
}

// Opens the load list on a finished mission, which asks for a difficulty
// before it is replayed. Returns how many dialogs one press of Cross opened.
int Press_In_Load_Menu(int control_id)
{
	START_DIALOG(LoadSPGameMenuClass);
	DialogBaseClass *dialog = Opened(IDD_MENU_LOAD_SP_GAME);
	if (dialog == NULL) return -1;
	ListCtrlClass *list = static_cast<ListCtrlClass *>(dialog->Get_Dlg_Item(IDC_LOAD_GAME_LIST_CTRL));
	const int row = Find_Load_Row(list, "M01.mix");
	if (row < 0) {
		Close(dialog);
		return -1;
	}
	list->Set_Curr_Sel(row);
	DialogMgrClass::Set_Focus(dialog->Get_Dlg_Item(control_id));
	const int count = DialogMgrClass::Get_Dialog_Count();
	Press(VK_RETURN);
	const int opened = DialogMgrClass::Get_Dialog_Count() - count;
	for (int index = 0; index < 4; ++index) {
		Frames(120U);
		dialog = DialogMgrClass::Get_Active_Dialog();
		if (dialog == NULL || (dialog->Get_Dlg_ID() != IDD_MENU_DIFFICULTY &&
			dialog->Get_Dlg_ID() != IDD_MENU_LOAD_SP_GAME)) break;
		Close(dialog);
	}
	return opened;
}

bool Check_Load_Menu()
{
	LoadSPGameMenuClass::Set_Game_Rank("M01.mix", 1);
	const int from_list = Press_In_Load_Menu(IDC_LOAD_GAME_LIST_CTRL);
	const int from_back = Press_In_Load_Menu(IDC_MENU_BACK_BUTTON);
	printf("a31.dialog_controls_load_menu_opened=%d,%d\n", from_list, from_back);
	const bool valid = Check("replay_opens_one_dialog", from_list == 1);
	return Check("back_does_not_load", from_back == 0) && valid;
}

// Closing the program from the home screen skips Shutdown, which writes the
// profile list. Put back the list that was on the card before it.
void Restart_Without_Shutdown()
{
	static const char *const list = "user/config/CONFIG.DAT";
	std::vector<char> saved;
	FileClass *file = _TheWritingFileFactory->Get_File(list);
	const bool present = file->Is_Available() && file->Open(FileClass::READ);
	if (present) {
		saved.resize(file->Size());
		file->Read(saved.data(), int(saved.size()));
		file->Close();
	}
	_TheWritingFileFactory->Return_File(file);
	InputConfigMgrClass::Shutdown();
	file = _TheWritingFileFactory->Get_File(list);
	if (present) {
		file->Open(FileClass::WRITE);
		file->Write(saved.data(), int(saved.size()));
		file->Close();
	} else {
		file->Delete();
	}
	_TheWritingFileFactory->Return_File(file);
	InputConfigMgrClass::Initialize();
}

// A card without room or without the folder.
struct UnwritableFactory : FileFactoryClass {
	int opened = 0;
	FileClass *Get_File(char const *) override
	{
		++opened;
		return new RawFileClass("no-such-folder/CONFIG.DAT");
	}
	void Return_File(FileClass *file) override { delete file; }
};

bool Check_Unwritable_Profile_List()
{
	UnwritableFactory unwritable;
	FileFactoryClass *const writing = _TheWritingFileFactory;
	_TheWritingFileFactory = &unwritable;
	InputConfigMgrClass::Save();
	_TheWritingFileFactory = writing;
	return Check("unwritable_profile_list_is_left", unwritable.opened == 1);
}

// Count every completed dictionary write, including failures. Ignore the
// individual inputNN.cfg files. These dialogs run in their own user tree.
static unsigned profile_writes;
static void Count_Profile_Write(const char *target, int, unsigned long long, bool,
	unsigned long long, unsigned long long, bool)
{
	const char *leaf = target ? strrchr(target, '/') : nullptr;
	if (leaf && !strcasecmp(leaf + 1, "CONFIG.DAT")) ++profile_writes;
}

std::vector<char> Profile_List_Bytes()
{
	std::vector<char> bytes;
	FileClass *file = _TheWritingFileFactory->Get_File("user/config/CONFIG.DAT");
	if (file && file->Open(FileClass::READ)) {
		const int size = file->Size();
		if (size > 0) {
			bytes.resize(size);
			if (file->Read(bytes.data(), size) != size) bytes.clear();
		}
		file->Close();
	}
	if (file) _TheWritingFileFactory->Return_File(file);
	return bytes;
}

// Fail only after INI::Save has returned a positive byte count. Use the
// real staged writer so the previous file must survive a rejected commit.
struct Refuse_Profile_Close : RenegadeRootedFileClass {
	bool wrote = false;
	unsigned &refused;
	Refuse_Profile_Close(const RenegadePathRoots &roots, const char *name, unsigned &count)
		: RenegadeRootedFileClass(roots, name), refused(count) {}
	int Write(const void *data, int size) override
	{
		const int n = RenegadeRootedFileClass::Write(data, size);
		wrote |= n > 0;
		return n;
	}
	void Close() override
	{
		if (wrote) { wrote = false; ++refused; Abort_Write(); }
		RenegadeRootedFileClass::Close();
	}
};

struct Profile_Card : RenegadeRootedFileFactoryClass {
	RenegadePathRoots roots;
	bool fail_close = false;
	bool fail_list_close = false;
	unsigned refused = 0;
	explicit Profile_Card(const RenegadePathRoots &paths)
		: RenegadeRootedFileFactoryClass(paths), roots(paths) {}
	FileClass *Get_File(const char *name) override
	{
		if ((fail_close && strstr(name, ".cfg")) || (fail_list_close && strstr(name, "CONFIG.DAT")))
			return new Refuse_Profile_Close(roots, name, refused);
		return RenegadeRootedFileFactoryClass::Get_File(name);
	}
};

bool Check_Missing_Profile_Dialog()
{
	START_DIALOG(ControlSaveLoadMenuClass);
	DialogBaseClass *dialog = Opened(IDD_MENU_CONTROL_SAVELOAD);
	if (!dialog) return false;
	ListCtrlClass *list = static_cast<ListCtrlClass *>(dialog->Get_Dlg_Item(IDC_LIST_CTRL));
	int match = -1;
	for (int row = 0; list && row < list->Get_Entry_Count(); ++row) {
		const InputConfigClass *entry = static_cast<InputConfigClass *>(
			Renegade_Ui_Pointer_From_Token(list->Get_Entry_Data(row, 0)));
		if (entry && entry->Is_Custom()) match = row;
	}
	if (match < 0) { Close(dialog); return false; }
	list->Set_Curr_Sel(match);
	DialogMgrClass::Set_Focus(dialog->Get_Dlg_Item(IDC_LOAD_BUTTON));
	Press(VK_RETURN);
	DialogBaseClass *warning = Opened(IDD_MESSAGEBOX_OK);
	if (warning) Close(warning);
	const bool retained = Opened(IDD_MENU_CONTROL_SAVELOAD) == dialog;
	const bool ok = warning && retained && list->Get_Curr_Sel() == match;
	if (retained) Close(dialog);
	return Check("bad_profile_warning_keeps_row", ok);
}

// Give the original Save/Load dialog two consecutive custom rows. Check
// the actual edit field once Delete_Entry has silently changed selection.
bool Check_Delete_Dialog(bool refuse)
{
	START_DIALOG(ControlSaveLoadMenuClass);
	auto *dialog = static_cast<ControlSaveLoadMenuClass *>(Opened(IDD_MENU_CONTROL_SAVELOAD));
	if (!dialog) return false;
	auto *list = static_cast<ListCtrlClass *>(dialog->Get_Dlg_Item(IDC_LIST_CTRL));
	if (!list || list->Get_Entry_Count() != 4) { Close(dialog); return false; }
	auto selected = [&](int count, const WCHAR *name) {
		const WCHAR *edit = dialog->Get_Dlg_Item_Text(IDC_NAME_EDIT);
		return list->Get_Entry_Count() == count && list->Get_Curr_Sel() == 1 &&
			edit && !rv_utf16_compare(edit, name) && dialog->Get_Dlg_Item(IDC_NAME_EDIT)->Is_Enabled();
	};
	DialogMgrClass::Set_Focus(list);
	list->Set_Curr_Sel(0);
	Press(VK_DOWN);
	bool ok = Check("delete_select_first_custom", selected(4, L"Alpha"));
	auto confirm = [&]() {
		DialogMgrClass::Set_Focus(dialog->Get_Dlg_Item(IDC_DELETE_BUTTON));
		Press(VK_RETURN);
		DialogBaseClass *popup = Opened(IDD_MESSAGEBOX_YESNO);
		if (!popup) return false;
		DialogMgrClass::Set_Focus(popup->Get_Dlg_Item(IDYES));
		Press(VK_RETURN);
		Frames(12U);
		return true;
	};
	if (ok) ok = confirm();
	if (refuse) {
		DialogBaseClass *warning = Opened(IDD_MESSAGEBOX_OK);
		if (warning) Close(warning);
		ok = Check("delete_refused_keeps_row", ok && warning &&
			Opened(IDD_MENU_CONTROL_SAVELOAD) == dialog && selected(4, L"Alpha"));
	} else {
		const bool next = ok && Opened(IDD_MENU_CONTROL_SAVELOAD) == dialog && selected(3, L"Replacement");
		ok = Check("delete_refreshes_successor", next);
		if (next) ok = Check("delete_clears_empty_slot", confirm() &&
			Opened(IDD_MENU_CONTROL_SAVELOAD) == dialog && selected(2, L"")) && ok;
	}
	if (Opened(IDD_MENU_CONTROL_SAVELOAD) == dialog) Close(dialog);
	return ok;
}

// Drive the original manager against a separate card. Obstruct only the
// temporary destination so a failed save has a writable dictionary.
bool Check_Profile_Recovery()
{
	using Profiles = InputConfigMgrClass;
	char root[] = "/tmp/renegade-controls-XXXXXX";
	if (!mkdtemp(root)) return false;
	const std::string folder = std::string(root) + "/config/";
	if (mkdir(folder.c_str(), 0700) != 0) { rmdir(root); return false; }
	const RenegadePathRoots roots = {root, root, root, root};
	Profile_Card factory(roots);
	FileFactoryClass *const writing = _TheWritingFileFactory;
	_TheWritingFileFactory = &factory;
	const std::string profile = folder + "input01.cfg";
	const std::string blocked = profile + ".pending";
	const int move = INPUT_FUNCTION_MOVE_FORWARD;
	auto primary = [=]() { return Input::Get_Primary_Key_For_Function(move); };
	auto secondary = [=]() { return Input::Get_Secondary_Key_For_Function(move); };
	auto write = [&](const std::string &bytes) {
		FILE *f = fopen(profile.c_str(), "wb");
		if (!f) return false;
		const bool ok = fwrite(bytes.data(), 1, bytes.size(), f) == bytes.size();
		return fclose(f) == 0 && ok;
	};
	Profiles::Initialize();
	const int original = primary();
	const int walk = Input::Get_Primary_Key_For_Function(INPUT_FUNCTION_WALK_MODE);
	bool ok = Check("working_default_mapping", original != 0);
	Input::Set_Primary_Key_For_Function(move, 0);
	Input::Set_Secondary_Key_For_Function(move, original);
	const int custom = Profiles::Add_Configuration(L"Secondary");
	InputConfigClass saved, active;
	ok = Check("secondary_profile_saved", custom == 1 &&
		Profiles::Get_Current_Configuration(saved) && !strcmp(saved.Get_Filename(), "input01.cfg")) && ok;
	Profiles::Shutdown();
	const auto list = Profile_List_Bytes();
	Profiles::Initialize();
	ok = Check("secondary_only_survives", Profiles::Current_Configuration_Is_Custom() &&
		!primary() && secondary() == original) && ok;
	Profiles::Shutdown();
	const std::string legacy = "[Generic Key Mappings]\r\nMoveForward_Secondary=Joystick_Up\r\n"
		"[Misc Settings]\r\nDamageIndicatorsEnabled=yes\r\nMouseSensitivity=0.75\r\n"
		"MouseScale=0.007906\r\nMouseInvert=no\r\nMouse2DInvert=no\r\nTargetSteering=no\r\n";
	ok = write(legacy) && ok;
	Profiles::Initialize();
	ok = Check("legacy_secondary_survives", Profiles::Current_Configuration_Is_Custom() &&
		!primary() && secondary() == original && Input::Get_Mouse_Sensitivity() == 0.75F) && ok;
	Profiles::Shutdown();
	std::string bad_look = legacy;
	bad_look.replace(bad_look.find("0.75"), 4, "nan");
	ok = write(bad_look) && ok;
	Profiles::Initialize();
	ok = Check("invalid_sensitivity_rejected", !Profiles::Current_Configuration_Is_Custom() &&
		primary() == original && Input::Get_Mouse_Sensitivity() >= 0.0F) && ok;
	Profiles::Shutdown();
	std::string unknown = legacy;
	unknown.replace(unknown.find("Joystick_Up"), strlen("Joystick_Up"), "Unknown_Input");
	for (const char *damage : {"", "[Generic Key Mappings]\nMoveForward_Primary=W_Key\n", unknown.c_str(), "missing"}) {
		const bool missing = !strcmp(damage, "missing");
		ok = (missing ? remove(profile.c_str()) == 0 : write(damage)) && ok;
		Input::Set_Primary_Key_For_Function(move, 0);
		Profiles::Initialize();
		ok = Check(missing ? "missing_profile_default" : damage == unknown.c_str() ? "unknown_key_default" :
			*damage ? "short_profile_default" : "empty_profile_default",
			Profiles::Get_Current_Configuration(active) && active.Is_Default() &&
			primary() == original && !secondary()) && ok;
		Profiles::Load_Default_Configuration();
		Input::Set_Mouse_Sensitivity(0.625F);
		Profiles::Load_Configuration(saved);
		ok = Check("bad_manual_profile_keeps_live_controls", Profiles::Get_Current_Configuration(active) &&
			active.Is_Default() && primary() == original && !secondary() &&
			Input::Get_Mouse_Sensitivity() == 0.625F) && ok;
		Profiles::Shutdown();
		ok = Check("fallback_leaves_dictionary", list == Profile_List_Bytes()) && ok;
	}
	Profiles::Initialize();
	ok = Check_Missing_Profile_Dialog() && ok;
	const int next = Profiles::Add_Configuration(L"Another");
	ok = Check("missing_profile_name_reserved", next == 2 &&
		Profiles::Get_Current_Configuration(active) && !strcmp(active.Get_Filename(), "input02.cfg") &&
		access(profile.c_str(), F_OK) != 0) && ok;
	Profiles::Shutdown();
	Profiles::Initialize();
	ok = Check("reserved_name_restart", Profiles::Get_Current_Configuration_Index() == 2 &&
		primary() == original) && ok;
	Profiles::Shutdown();
	for (const char *leaf : {"input01.cfg", "input02.cfg", "CONFIG.DAT"})
		remove((folder + leaf).c_str());
	Profiles::Initialize();
	Profiles::Save();
	const auto previous = Profile_List_Bytes();
	ok = mkdir(blocked.c_str(), 0700) == 0 && ok;
	const int result = Profiles::Add_Configuration(L"Refused");
	ok = Check("refused_binding_save_preserves_selection", result < 0 &&
		Profiles::Get_Configuration_Count() == 1 && !Profiles::Current_Configuration_Is_Custom() &&
		primary() == original && previous == Profile_List_Bytes()) && ok;
	Profiles::Shutdown();
	ok = rmdir(blocked.c_str()) == 0 && ok;
	Profiles::Initialize();
	const std::string list_pending = folder + "CONFIG.DAT.pending";
	ok = mkdir(list_pending.c_str(), 0700) == 0 && ok;
	const int refused = Profiles::Add_Configuration(L"List failed");
	ok = Check("refused_dictionary_discards_new_file", refused < 0 &&
		Profiles::Get_Configuration_Count() == 1 && !Profiles::Current_Configuration_Is_Custom() &&
		access(profile.c_str(), F_OK) != 0 && previous == Profile_List_Bytes()) && ok;
	ok = rmdir(list_pending.c_str()) == 0 && ok;
	ok = Profiles::Add_Configuration(L"Saved") == 1 && Profiles::Get_Current_Configuration(saved) && ok;
	Profiles::Load_Default_Configuration();
	Profiles::Shutdown();
	Profiles::Initialize();
	const std::string bad_default = folder + "DEFAULT_INPUT.CFG";
	FILE *empty = fopen(bad_default.c_str(), "wb");
	ok = empty && fclose(empty) == 0 && ok;
	Input::Set_Primary_Key_For_Function(INPUT_FUNCTION_WALK_MODE, DIK_K);
	Profiles::Load_Default_Configuration();
	ok = Check("empty_default_reads_retail", walk != DIK_K &&
		Input::Get_Primary_Key_For_Function(INPUT_FUNCTION_WALK_MODE) == walk) && ok;
	ok = remove(bad_default.c_str()) == 0 && ok;
	const auto good_list = Profile_List_Bytes();
	const int before = primary();
	Input::Set_Primary_Key_For_Function(move, DIK_K);
	saved.Set_Display_Name(L"Refused replacement");
	factory.fail_close = true;
	const bool replaced = Profiles::Save_Configuration(saved);
	factory.fail_close = false;
	Profiles::Get_Configuration(1, active);
	ok = Check("refused_close_keeps_profile", !replaced && factory.refused == 1 &&
		!Profiles::Current_Configuration_Is_Custom() && good_list == Profile_List_Bytes() &&
		!rv_utf16_compare(active.Get_Display_Name(), L"Saved") && primary() == DIK_K) && ok;
	ok = Check("refused_close_keeps_old_mapping", Profiles::Load_Configuration(active) &&
		before != DIK_K && primary() == before) && ok;
	Profiles::Load_Default_Configuration();
	Input::Set_Primary_Key_For_Function(move, DIK_K);
	ok = mkdir(list_pending.c_str(), 0700) == 0 && ok;
	const bool renamed = Profiles::Save_Configuration(saved);
	ok = rmdir(list_pending.c_str()) == 0 && ok;
	Profiles::Get_Configuration(1, active);
	ok = Check("failed_rename_keeps_both_files", !renamed &&
		!Profiles::Current_Configuration_Is_Custom() && good_list == Profile_List_Bytes() &&
		!rv_utf16_compare(active.Get_Display_Name(), L"Saved") &&
		!strcmp(active.Get_Filename(), "input01.cfg") &&
		access((folder + "input02.cfg").c_str(), F_OK) != 0 &&
		Profiles::Load_Configuration(active) && primary() == before) && ok;
	Input::Set_Primary_Key_For_Function(move, DIK_K);
	saved.Set_Display_Name(L"Replacement");
	ok = Profiles::Save_Configuration(saved) && ok;
	Profiles::Shutdown();
	Profiles::Initialize();
	ok = Check("renamed_profile_restarts", Profiles::Get_Current_Configuration(active) &&
		Profiles::Get_Configuration_Count() == 2 && !rv_utf16_compare(active.Get_Display_Name(), L"Replacement") &&
		primary() == DIK_K) && ok;
	Input::Set_Primary_Key_For_Function(move, before);
	ok = Profiles::Save_Current_Configuration() && ok;
	Profiles::Shutdown();
	Profiles::Initialize();
	ok = Check("active_profile_replaces_in_place", Profiles::Get_Current_Configuration(saved) &&
		!strcmp(active.Get_Filename(), saved.Get_Filename()) && primary() == before) && ok;
	// Keep Replacement on disk while we try to remove the active Alpha.
	Input::Set_Primary_Key_For_Function(move, DIK_K);
	InputConfigClass alpha;
	ok = Check("delete_two_custom_profiles", Profiles::Add_Configuration(L"Alpha") == 2 &&
		Profiles::Get_Current_Configuration(alpha)) && ok;
	const std::string alpha_path = folder + alpha.Get_Filename();
	const std::string other_path = folder + saved.Get_Filename();
	const auto both = Profile_List_Bytes();
	// Corrupt the other custom row's IsDefault flag without changing its
	// IsCustom flag. There must be one unambiguous fallback before Delete.
	auto install_list = [&](const std::string &bytes) {
		Profiles::Shutdown();
		FILE *file = fopen((folder + "CONFIG.DAT").c_str(), "wb");
		const bool wrote = file && fwrite(bytes.data(), 1, bytes.size(), file) == bytes.size();
		const bool closed = file && fclose(file) == 0;
		Profiles::Initialize();
		return wrote && closed;
	};
	std::string damaged(both.begin(), both.end());
	const auto flags = damaged.find(std::string("\x03\x01\x00\x04\x01\x01", 6));
	if (flags != std::string::npos) {
		damaged[flags + 2] = 1;
		ok = install_list(damaged) && ok;
		const auto before_delete = Profile_List_Bytes();
		Profiles::Delete_Configuration(alpha.Get_Filename());
		ok = Check("delete_rejects_ambiguous_default", Profiles::Get_Configuration_Count() == 3 &&
			primary() == DIK_K && before_delete == Profile_List_Bytes() &&
			access(alpha_path.c_str(), F_OK) == 0) && ok;
		ok = install_list(std::string(both.begin(), both.end())) && ok;
	} else ok = Check("delete_default_flag_located", false) && ok;
	ok = mkdir(list_pending.c_str(), 0700) == 0 && ok;
	ok = Check_Delete_Dialog(true) && ok;
	ok = rmdir(list_pending.c_str()) == 0 && ok;
	auto unchanged = [&]() {
		return both == Profile_List_Bytes() && Profiles::Get_Configuration_Count() == 3 &&
			Profiles::Get_Current_Configuration(active) && !strcmp(active.Get_Filename(), alpha.Get_Filename()) &&
			primary() == DIK_K && access(alpha_path.c_str(), F_OK) == 0 && access(other_path.c_str(), F_OK) == 0;
	};
	ok = Check("delete_refused_keeps_bindings", unchanged()) && ok;
	Restart_Without_Shutdown();
	ok = Check("delete_refused_survives_restart", unchanged()) && ok;
	if (unchanged()) {
		const unsigned refused_before = factory.refused;
		factory.fail_list_close = true;
		Profiles::Delete_Configuration(saved.Get_Filename());
		factory.fail_list_close = false;
		ok = Check("delete_other_refused_on_close",
			factory.refused == refused_before + 1 && unchanged()) && ok;
		Restart_Without_Shutdown();
		ok = Check("delete_other_refused_survives_restart", unchanged()) && ok;
	}
	if (unchanged()) {
		ok = Check_Delete_Dialog(false) && ok;
		Restart_Without_Shutdown();
		ok = Check("delete_menu_default_after_restart", Profiles::Get_Configuration_Count() == 1 &&
			Profiles::Get_Current_Configuration(active) && active.Is_Default() && primary() == original &&
			access(alpha_path.c_str(), F_OK) != 0 && access(other_path.c_str(), F_OK) != 0) && ok;
	}
	Profiles::Shutdown();
	_TheWritingFileFactory = writing;
	for (const char *leaf : {"input01.cfg", "input02.cfg", "CONFIG.DAT"})
		remove((folder + leaf).c_str());
	return rmdir(folder.c_str()) == 0 && rmdir(root) == 0 && ok;
}

bool Check_Profile_List()
{
	using Profiles = InputConfigMgrClass;
	Renegade_File_Factory_Set_Atomic_Write_Report_Hook(Count_Profile_Write);
	const auto before = Profile_List_Bytes();
	profile_writes = 0;
	Profiles::Initialize();
	Profiles::Shutdown();
	bool valid = Check("unmodified_profile_list_untouched", profile_writes == 0 &&
		!before.empty() && before == Profile_List_Bytes());

	Profiles::Initialize();
	const int first = Profiles::Add_Configuration(L"First");
	const int active = Profiles::Add_Configuration(L"Active");
	InputConfigClass wanted, current;
	valid = Check("custom_profiles_created", first > 0 && active == first + 1 &&
		Profiles::Get_Current_Configuration(wanted) && wanted.Is_Custom()) && valid;
	const int last = Profiles::Add_Configuration(L"Last");
	Profiles::Load_Configuration(wanted);
	Profiles::Delete_Configuration(first);
	valid = Check("delete_before_active", last == active + 1 &&
		Profiles::Get_Current_Configuration_Index() == first &&
		Profiles::Get_Current_Configuration(current) &&
		!strcmp(wanted.Get_Filename(), current.Get_Filename())) && valid;
	Restart_Without_Shutdown();
	valid = Check("deletion_survives_home_close", Profiles::Get_Configuration_Count() == last &&
		Profiles::Get_Current_Configuration(current) &&
		!strcmp(wanted.Get_Filename(), current.Get_Filename())) && valid;
	// Changing only the selection must still persist through normal shutdown.
	Profiles::Load_Default_Configuration();
	Profiles::Shutdown();
	Profiles::Initialize();
	valid = Check("selection_only_survives", Profiles::Get_Current_Configuration(current) &&
		current.Is_Default()) && valid;
	Profiles::Load_Configuration(wanted);
	Profiles::Shutdown();
	Profiles::Initialize();
	valid = Check("reselect_custom_survives", Profiles::Get_Current_Configuration(current) &&
		!strcmp(wanted.Get_Filename(), current.Get_Filename())) && valid;
	Profiles::Delete_Configuration(first + 1);
	valid = Check("delete_after_active", Profiles::Get_Current_Configuration(current) &&
		!strcmp(wanted.Get_Filename(), current.Get_Filename())) && valid;
	Profiles::Delete_Configuration(wanted.Get_Filename());
	Profiles::Shutdown();
	Profiles::Initialize();
	valid = Check("delete_active_restores_default", Profiles::Get_Configuration_Count() == first &&
		Profiles::Get_Current_Configuration(current) && current.Is_Default()) && valid;
	Profiles::Shutdown();
	// Saving a new profile changes the on-disk selection immediately. Return
	// to the startup selection before shutdown, then reload the edited list.
	Profiles::Initialize();
	const int extra = Profiles::Add_Configuration(L"Temporary");
	Profiles::Load_Default_Configuration();
	Profiles::Shutdown();
	Profiles::Initialize();
	valid = Check("edit_and_restore_selection", extra == first &&
		Profiles::Get_Configuration_Count() == first + 1 &&
		Profiles::Get_Current_Configuration(current) && current.Is_Default()) && valid;
	Profiles::Delete_Configuration(extra);
	Profiles::Shutdown();
	Renegade_File_Factory_Set_Atomic_Write_Report_Hook(nullptr);
	return valid;
}

// Change settings in the Controls menu, leave it, then start again.
bool Check_Settings_Survive()
{
	// First use must create a list. An existing list must survive a no-edit
	// cycle byte for byte, even when the reader falls back to defaults.
	const bool first = Renegade_Control_List_Missing();
	const auto before = Profile_List_Bytes();
	InputConfigMgrClass::Initialize();
	InputConfigMgrClass::Shutdown();
	const auto after = Profile_List_Bytes();
	if (!Check(first ? "first_profile_created" : "existing_profile_retained",
			first ? !after.empty() : before == after)) return false;
	InputConfigMgrClass::Initialize();
	START_DIALOG(ControlsMenuClass);
	DialogBaseClass *dialog = Opened(IDD_MENU_CONTROLS);
	DialogControlClass *control = dialog != NULL ? Find(dialog, IDC_CONTROL_TABCTRL) : NULL;
	TabCtrlClass *tabs = control != NULL ? As<TabCtrlClass>(control) : NULL;
	if (tabs == NULL) return false;
	for (int tab = 0; tab < tabs->Get_Tab_Count(); ++tab) {
		tabs->Set_Curr_Tab(tab);
		Frames(2U);
		if (Find(dialog, IDC_MOUSE_SENSITIVITY_SLIDER) != NULL) break;
	}
	static const int checks[] = {IDC_INVERT_MOUSE_CHECK, IDC_LOCK_CAMERA_TO_TURRET_CHECK};
	for (int id : checks) {
		DialogControlClass *check = Find(dialog, id);
		if (check == NULL) return false;
		DialogMgrClass::Set_Focus(check);
		Press(VK_RETURN);
	}
	control = Find(dialog, IDC_MOUSE_SENSITIVITY_SLIDER);
	if (control == NULL) return false;
	As<SliderCtrlClass>(control)->Set_Pos(75);
	const bool invert = !Input::Get_Mouse_Invert();
	const bool locked = !cUserOptions::CameraLockedToTurret.Get();
	const int forward = Input::Get_Primary_Key_For_Function(INPUT_FUNCTION_MOVE_FORWARD);
	Press(VK_ESCAPE);
	Frames(120U);

	Input::Set_Mouse_Invert(!invert);
	Input::Set_Mouse_Sensitivity(0.1F);
	cUserOptions::CameraLockedToTurret.Set(!locked);
	VehicleGameObj::Set_Camera_Locked_To_Turret(!locked);
	Restart_Without_Shutdown();
	bool valid = Check("look_settings_survive", Input::Get_Mouse_Invert() == invert &&
		Input::Get_Mouse_Sensitivity() > 0.74F && Input::Get_Mouse_Sensitivity() < 0.76F);
	valid = Check("turret_camera_survives", cUserOptions::CameraLockedToTurret.Get() == locked &&
		VehicleGameObj::Get_Camera_Locked_To_Turret() == locked) && valid;
	valid = Check("bindings_survive",
		Input::Get_Primary_Key_For_Function(INPUT_FUNCTION_MOVE_FORWARD) == forward) && valid;

	valid = Check_Unwritable_Profile_List() && valid;
	InputConfigMgrClass::Load_Default_Configuration();
	valid = Check("defaults_restored", !cUserOptions::CameraLockedToTurret.Get()) && valid;
	InputConfigMgrClass::Shutdown();
	return valid;
}

// Every text of the controls page lies inside its box and on no other text, on
// the handheld and on a PSTV.
struct HelpText : DialogTextClass {
	static FontCharsClass *Font(DialogTextClass *text) { return (text->*(&HelpText::TextRenderer)).Peek_Font(); }
	// The renderer itself measures nothing without a display.
	static Vector2 Size(DialogTextClass *text)
	{
		FontCharsClass *font = (text->*(&HelpText::TextRenderer)).Peek_Font();
		Vector2 size(0, 0);
		if (font == NULL) return size;
		size.Y = font->Get_Char_Height();
		for (const WCHAR *ch = text->Get_Text(); *ch; ++ch) size.X += font->Get_Char_Spacing(*ch);
		return size;
	}
};

float Text_Width(FontCharsClass *font, const WCHAR *text, int count = -1)
{
	float width = 0;
	for (; *text != 0 && count != 0; ++text, --count) width += font->Get_Char_Spacing(*text);
	return width;
}

// Lines of a text in a box that wraps at spaces. 0: a word is too wide.
int Line_Count(FontCharsClass *font, const WCHAR *text, float room, float *widest = NULL)
{
	int lines = 1;
	float used = 0;
	if (widest != NULL) *widest = 0;
	while (*text != 0) {
		int letters = 0;
		while (text[letters] != 0 && text[letters] != L' ' && text[letters] != L'\n') ++letters;
		const float word = Text_Width(font, text, letters);
		if (word > room) return 0;
		if (used > 0 && used + word > room) { ++lines; used = 0; }
		used += word;
		if (widest != NULL) *widest = std::max(*widest, used);
		text += letters;
		while (*text == L' ') { used += font->Get_Char_Spacing(L' '); ++text; }
		if (*text == L'\n') { ++text; if (*text != 0) ++lines; used = 0; }
	}
	return lines;
}

bool Check_Help_Screen(bool pstv, const char *name)
{
	const char *const old = getenv("A31_HOST_PSTV");
	const std::string before = old != NULL ? old : "";
	setenv("A31_HOST_PSTV", pstv ? "1" : "0", 1);
	START_DIALOG(HelpScreenDialogClass);
	DialogBaseClass *dialog = Opened(IDD_HELP_SCREEN);
	if (old != NULL) setenv("A31_HOST_PSTV", before.c_str(), 1);
	else unsetenv("A31_HOST_PSTV");
	if (dialog == NULL) return false;
	bool valid = true;
	unsigned count = 0U;
	std::vector<RectClass> drawn;
	for (int index = 0; index < dialog->Get_Control_Count(); ++index) {
		DialogTextClass *text = dialog->Get_Control(index)->As_DialogTextClass();
		if (text == NULL || text->Get_Text()[0] == 0) continue;
		const RectClass &box = text->Get_Window_Rect();
		const Vector2 size = HelpText::Size(text);
		const bool one_line = (text->Get_Style() & 0xF) == SS_LEFTNOWORDWRAP || size.X <= box.Width();
		float width = size.X;
		const float lines = one_line ? 1.0F : Line_Count(HelpText::Font(text), text->Get_Text(), box.Width(), &width);
		const int justify = text->Get_Style() & 0xF;
		const float left = justify == SS_RIGHT ? box.Right - width :
			justify == SS_CENTER ? box.Center().X - width * 0.5F : box.Left;
		const RectClass ink(left, box.Top, left + width, box.Top + lines * size.Y);
		StringClass ascii;
		WideStringClass(text->Get_Text()).Convert_To(ascii);
		// The big title of the retail template is taller than its box.
		const bool title = !strcmp(ascii.Peek_Buffer(), "Help Screen");
		const bool fits = size.X > 0 && size.Y > 0 && lines != 0.0F && width <= box.Width() && (title || lines * size.Y <= box.Height() + 2.0F);
		bool free = true;
		for (const RectClass &other : drawn) free = free && !(ink.Left < other.Right - 1 &&
			other.Left < ink.Right - 1 && ink.Top < other.Bottom - 2 && other.Top < ink.Bottom - 2);
		drawn.push_back(ink);
		printf("a31.help_text %s id=%d box=%.0f,%.0f,%.0f,%.0f size=%.0f,%.0f lines=%.0f left=%.0f %s%s\"%s\"\n",
			pstv ? "pstv" : "vita", text->Get_ID(), box.Left, box.Top, box.Right, box.Bottom, size.X, size.Y,
			lines, left, fits ? "" : "TOO LONG ", free ? "" : "ON ANOTHER ", ascii.Peek_Buffer());
		valid = valid && fits && free;
		++count;
	}
	// The captions of the keyboard are gone and those of the pad are there.
	for (unsigned index = 0; index < RENEGADE_VITA_HELP_CAPTION_COUNT; ++index) {
		const RenegadeVitaHelpCaption &caption = Renegade_Vita_Help_Captions[index];
		bool there = false;
		for (int item = 0; item < dialog->Get_Control_Count(); ++item)
			there = there || WideStringClass(caption.text) == dialog->Get_Control(item)->Get_Text();
		if (!there) printf("a31.help_text caption %d was not replaced\n", caption.string_id);
		valid = valid && there;
	}
	Close(dialog);
	return Check(name, valid && count > 20U);
}

// The names with SELECT are the longest that a player can assign.
bool Check_Help_With_Long_Names(bool pstv)
{
	static const int chords[][2] = {{ DIK_M, DIK_O }, { DIK_O, DIK_T }};
	bool valid = true;
	for (const auto &chord : chords) {
		static const int pairs[][2] = {{ INPUT_FUNCTION_PREV_WEAPON, INPUT_FUNCTION_NEXT_WEAPON },
			{ INPUT_FUNCTION_ZOOM_IN, INPUT_FUNCTION_ZOOM_OUT }};
		for (const auto &pair : pairs) for (int side = 0; side < 2; ++side) {
			Input::Set_Primary_Key_For_Function(pair[side], chord[side]);
			Input::Set_Secondary_Key_For_Function(pair[side], 0);
		}
		valid = Check_Help_Screen(pstv, pstv ? "help_long_names_fit_pstv" : "help_long_names_fit") && valid;
	}
	for (int function : { INPUT_FUNCTION_FIRE_WEAPON_PRIMARY, INPUT_FUNCTION_FIRE_WEAPON_SECONDARY, INPUT_FUNCTION_JUMP,
		INPUT_FUNCTION_CROUCH, INPUT_FUNCTION_ACTION, INPUT_FUNCTION_RELOAD_WEAPON, INPUT_FUNCTION_CYCLE_POG,
		INPUT_FUNCTION_FIRST_PERSON_TOGGLE }) {
		Input::Set_Primary_Key_For_Function(function, DIK_O);
		Input::Set_Secondary_Key_For_Function(function, 0);
	}
	valid = Check_Help_Screen(pstv, pstv ? "help_all_long_names_fit_pstv" : "help_all_long_names_fit") && valid;
	A31_Interactive_Configure_Vita_Controls();
	return valid;
}

// The controls page names the buttons that are assigned when it opens.
bool Check_Help_Follows_Assignment()
{
	Input::Set_Primary_Key_For_Function(INPUT_FUNCTION_JUMP, DIK_LCONTROL);
	Input::Set_Primary_Key_For_Function(INPUT_FUNCTION_CROUCH, DIK_R);
	Input::Set_Primary_Key_For_Function(INPUT_FUNCTION_RELOAD_WEAPON, DIK_SPACE);
	Input::Set_Primary_Key_For_Function(INPUT_FUNCTION_ZOOM_IN, DIK_E);
	Input::Set_Primary_Key_For_Function(INPUT_FUNCTION_ACTION, 0);
	bool valid = Check_Help_Screen(false, "help_texts_fit");
	valid = Check_Help_Screen(true, "help_texts_fit_pstv") && valid;
	START_DIALOG(HelpScreenDialogClass);
	DialogBaseClass *dialog = Opened(IDD_HELP_SCREEN);
	const struct { int id; const char16_t *text; } wanted[] = {
		{ IDC_HELP_KEY_JUMP, u"Circle" }, { IDC_HELP_KEY_CROUCH, u"Square" }, { IDC_HELP_KEY_WALK, u"Cross" },
		{ IDC_HELP_KEY_ACTION, u"Unbound" }, { IDC_HELP_KEY_WEAPON1, u"D-pad Left/Right" }
	};
	for (const auto &key : wanted) {
		if (dialog == NULL) { valid = false; break; }
		const WCHAR *shown = dialog->Get_Dlg_Item(key.id)->Get_Text();
		int letter = 0;
		while (shown[letter] != 0 && char16_t(shown[letter]) == key.text[letter]) ++letter;
		valid = valid && shown[letter] == 0 && key.text[letter] == 0;
	}
	bool zoom = false;
	for (int index = 0; dialog != NULL && index < dialog->Get_Control_Count(); ++index) {
		StringClass ascii;
		WideStringClass(dialog->Get_Control(index)->Get_Text()).Convert_To(ascii);
		zoom = zoom || strstr(ascii.Peek_Buffer(), "Triangle/D-pad Down: zoom") != NULL;
	}
	if (dialog != NULL) Close(dialog);
	A31_Interactive_Configure_Vita_Controls();
	return Check("help_follows_assignment", valid && zoom);
}

struct Children : DialogBaseClass {
	static int Count(DialogBaseClass *dialog) { return (dialog->*(&Children::ChildDialogList)).Count(); }
	static DialogBaseClass *Get(DialogBaseClass *dialog, int index) { return (dialog->*(&Children::ChildDialogList))[index]; }
};

std::set<std::u16string> Wide_Set;

std::u16string Wide(const WCHAR *text)
{
	std::u16string wide;
	while (*text != 0) wide += char16_t(*text++);
	return wide;
}

std::string Narrow(const std::u16string &text) { return std::string(text.begin(), text.end()); }

struct TextSurvey { unsigned texts = 0, changed = 0, bad = 0; std::set<std::u16string> seen; };

void Survey_Texts(DialogBaseClass *dialog, const char *name, TextSurvey &survey)
{
	for (int index = 0; index < dialog->Get_Control_Count(); ++index) {
		DialogControlClass *control = dialog->Get_Control(index);
		if (!control->Is_Visible() || control->Get_Text()[0] == 0) continue;
		const std::u16string shown = Wide(control->Get_Text());
		survey.seen.insert(shown);
		++survey.texts;
		FontCharsClass *font = NULL;
		bool wraps = false;
		if (DialogTextClass *text = control->As_DialogTextClass()) {
			font = HelpText::Font(text);
			wraps = (text->Get_Style() & 0xF) != SS_LEFTNOWORDWRAP;
		} else if (As<InputCtrlClass>(control) != NULL || As<CheckBoxCtrlClass>(control) != NULL) {
			font = StyleMgrClass::Peek_Font(StyleMgrClass::FONT_CONTROLS);
		}
		if (font == NULL) continue;
		const RectClass &box = control->Get_Window_Rect();
		const int lines = Line_Count(font, control->Get_Text(), wraps ? box.Width() : 10000.0F);
		const float width = Text_Width(font, control->Get_Text());
		// The name of a check box stands to the right of its box.
		const bool check = As<CheckBoxCtrlClass>(control) != NULL;
		const bool fits = check ? box.Right + 8.0F + width <= Render2DClass::Get_Screen_Resolution().Width() - 20.0F : wraps ?
			lines != 0 && lines * font->Get_Char_Height() <= box.Height() + 3.0F : width <= box.Width();
		const bool changed = Wide_Set.count(shown) != 0U || As<InputCtrlClass>(control) != NULL;
		survey.changed += changed;
		survey.bad += changed && !fits;
		{
			StringClass ascii;
			WideStringClass(control->Get_Text()).Convert_To(ascii);
			printf("a31.device_text %s id=%d box=%.0f,%.0f,%.0f,%.0f width=%.0f lines=%d %s%s\"%s\"\n", name,
				control->Get_ID(), box.Left, box.Top, box.Right, box.Bottom, width, lines,
				changed ? "changed " : "", fits ? "" : "TOO LONG ", ascii.Peek_Buffer());
		}
	}
	for (int index = 0; index < Children::Count(dialog); ++index)
		if (Children::Get(dialog, index)->Is_Visible()) Survey_Texts(Children::Get(dialog, index), name, survey);
}

DialogBaseClass *Page_With_Expert_Mode(DialogBaseClass *dialog)
{
	for (int index = 0; index < Children::Count(dialog); ++index) {
		DialogBaseClass *child = Children::Get(dialog, index);
		if (child->Is_Visible() && child->Get_Dlg_Item(IDC_EXPERT_CHECK) != NULL) return child;
	}
	return NULL;
}

bool Check_Open_Texts(const char *name, DialogBaseClass *dialog, const std::vector<const char16_t *> &wanted,
	const std::vector<const char16_t *> &gone)
{
	if (dialog == NULL) {
		printf("a31.device_text %s: not opened\n", name);
		return false;
	}
	TabCtrlClass *tabs = NULL;
	for (DialogControlClass *control : Focusable(dialog))
		if (As<TabCtrlClass>(control) != NULL) tabs = As<TabCtrlClass>(control);
	TextSurvey survey;
	for (int tab = 0; tab < (tabs != NULL ? tabs->Get_Tab_Count() : 1); ++tab) {
		if (tabs != NULL) tabs->Set_Curr_Tab(tab);
		Frames(2U);
		Survey_Texts(dialog, name, survey);
		// The Performance page has more texts in its expert mode.
		if (DialogBaseClass *page = Page_With_Expert_Mode(dialog)) {
			const bool was_on = page->Is_Dlg_Button_Checked(IDC_EXPERT_CHECK);
			for (const bool on : {!was_on, was_on}) {
				page->Check_Dlg_Button(IDC_EXPERT_CHECK, on);
				page->On_Command(IDC_EXPERT_CHECK, 0, on);
				Frames(1U);
				if (on != was_on) Survey_Texts(dialog, name, survey);
			}
		}
	}
	Close(dialog);
	bool valid = survey.bad == 0U;
	for (const char16_t *text : wanted) if (survey.seen.count(text) == 0U) {
		printf("a31.device_text %s: missing \"%s\"\n", name, Narrow(text).c_str());
		valid = false;
	}
	for (const char16_t *text : gone) if (survey.seen.count(text) != 0U) {
		printf("a31.device_text %s: still there \"%s\"\n", name, Narrow(text).c_str());
		valid = false;
	}
	printf("a31.device_text %s: texts=%u changed=%u too_long=%u\n", name, survey.texts, survey.changed, survey.bad);
	return valid;
}

// One line that a running game writes into a box: every text it can write.
bool Check_Written(const char *name, DialogBaseClass *dialog, int control_id, const std::vector<const WCHAR *> &texts)
{
	DialogTextClass *control = dialog != NULL && dialog->Get_Dlg_Item(control_id) != NULL ?
		dialog->Get_Dlg_Item(control_id)->As_DialogTextClass() : NULL;
	if (control == NULL) {
		printf("a31.device_text %s: no box\n", name);
		return false;
	}
	bool valid = true;
	FontCharsClass *font = HelpText::Font(control);
	const RectClass &box = control->Get_Window_Rect();
	const bool wraps = (control->Get_Style() & 0xF) != SS_LEFTNOWORDWRAP;
	for (const WCHAR *text : texts) {
		const int lines = Line_Count(font, text, wraps ? box.Width() : 10000.0F);
		const bool fits = wraps ? lines != 0 && lines * font->Get_Char_Height() <= box.Height() + 3.0F :
			Text_Width(font, text) <= box.Width();
		printf("a31.device_text %s id=%d box=%.0f,%.0f,%.0f,%.0f width=%.0f lines=%d %s\"%s\"\n", name, control_id, box.Left,
			box.Top, box.Right, box.Bottom, Text_Width(font, text), lines, fits ? "" : "TOO LONG ", Narrow(Wide(text)).c_str());
		valid = valid && fits;
	}
	return valid;
}

// The big titles of the original are taller than their boxes. One line it is.
bool Check_Title(const char *name, DialogBaseClass *dialog)
{
	DialogTextClass *title = dialog != NULL ? dialog->Get_Dlg_Item(0xffff)->As_DialogTextClass() : NULL;
	if (title == NULL) return false;
	const float width = Text_Width(HelpText::Font(title), title->Get_Text());
	const bool fits = width > 0.0F && width <= title->Get_Window_Rect().Width();
	printf("a31.device_text %s title width=%.0f of %.0f%s\n", name, width, title->Get_Window_Rect().Width(), fits ? "" : " TOO LONG");
	return fits;
}

// The boxes of a template, for a dialog that needs a network or a battle.
template <int ID> struct TemplateProbe : MenuDialogClass { TemplateProbe() : MenuDialogClass(ID) {} };

// The server list needs the console's network; its layout does not.
struct ServerListProbe : MenuDialogClass {
	ServerListProbe() : MenuDialogClass(IDD_MP_LAN_GAME_LIST) {}
	void On_Init_Dialog() override
	{
		Renegade_Vita_Set_Up_Server_List(this);
		MenuDialogClass::On_Init_Dialog();
	}
};

// A row of the radio list is as tall as in the original while the button in it
// takes one line.
bool Check_Radio_List()
{
	EvaSettingsDefClass *settings = EvaSettingsDefClass::Get_Instance();
	FontCharsClass *font = StyleMgrClass::Peek_Font(StyleMgrClass::FONT_INGAME_TXT);
	if (settings == NULL || font == NULL) return Check("radio_list", false);
	const float room = 0.3F * settings->Get_Objectives_Text_Rect().Width() - 5.0F;
	bool valid = room > 0.0F;
	for (int index = 0; index < 10; ++index) {
		const WCHAR *label = Renegade_Vita_Radio_Command_Label(index);
		const bool fits = label[0] != 0 && Line_Count(font, label, room) == 1;
		printf("a31.device_text radio \"%s\" width=%.0f of %.0f%s\n", Narrow(Wide(label)).c_str(), Text_Width(font, label),
			room, fits ? "" : " TOO LONG");
		valid = valid && fits;
	}
	return valid;
}

bool Check_Message_Box(const char *name, int title, int text)
{
	DlgMsgBox::DoDialog(title, text);
	return Check_Open_Texts(name, Opened(IDD_MESSAGEBOX_OK), {}, {});
}

template <class DIALOG>
bool Check_Texts(const char *name, int id, std::vector<const char16_t *> wanted, std::vector<const char16_t *> gone)
{
	START_DIALOG(DIALOG);
	return Check_Open_Texts(name, Opened(id), wanted, gone);
}

// Every text of every loading picture is readable: on no other text, on no
// key cap, and inside the frame that the picture has for it.
bool Check_Loading_Pictures()
{
	unsigned pictures = 0U, texts = 0U, bad = 0U;
	std::set<std::string> models;
	for (int state = 0; state < 100; ++state) {
		CampaignManager::Select_Backdrop_Number(state);
		std::string model;
		for (int line = 0; line < CampaignManager::Get_Backdrop_Description_Count(); ++line) {
			char name[64];
			if (sscanf(CampaignManager::Get_Backdrop_Description(line), " Model %63s", name) == 1) model = name;
		}
		if (model.empty() || !models.insert(model).second) continue;
		LoadingScreenClass *screen = new LoadingScreenClass;
		const RenegadeVitaLoadingLayout &layout = screen->Get_Text_Layout();
		++pictures;
		for (int index = 0; index < layout.Get_Count(); ++index) texts += layout.Get(index).text.Get_Length() != 0;
		std::vector<RectClass> inks;
		for (int index = 0; index < layout.Get_Line_Count(); ++index) {
			const RenegadeVitaLoadingLine &line = layout.Get_Line(index);
			int above = 0, below = 0;
			bad += !RenegadeVita_Font_Line_Rows(RenegadeVitaLoadingLayout::Font(), line.size, &above, &below);
			const float width = RenegadeVita_Font_Line_Width(RenegadeVitaLoadingLayout::Font(), line.size, line.weight,
				reinterpret_cast<const uint16_t *>(line.letters), line.length);
			inks.push_back(RectClass(line.x, line.baseline - above, line.x + width, line.baseline + below));
		}
		for (int index = 0; index < layout.Get_Line_Count(); ++index) {
			const RenegadeVitaLoadingLine &line = layout.Get_Line(index);
			const RectClass &ink = inks[index];
			const char *fault = ink.Width() > 1.0F ? "" : "WITHOUT LETTERS ";
			if (line.text >= 0) {
				const int number = layout.Get(line.text).frame;
				if (number < 0) fault = "WITHOUT A FRAME ";
				else {
					const RenegadeVitaLoadingFrame &frame = Renegade_Vita_Loading_Frames[number];
					if (ink.Left < frame.left || ink.Right > frame.right || ink.Top < frame.top || ink.Bottom > frame.bottom + 1)
						fault = "OUTSIDE ";
				}
			}
			bool on_key = false;
			for (unsigned cap = 0; cap < RENEGADE_VITA_LOADING_CAP_COUNT; ++cap) {
				const RenegadeVitaLoadingCap &key = Renegade_Vita_Loading_Caps[cap];
				if (model != key.model || ink.Left >= key.right || key.left >= ink.Right ||
					ink.Top >= key.bottom || key.top >= ink.Bottom) continue;
				on_key = true;
				if (line.text < 0 && (ink.Left < key.left + 3 || ink.Right > key.right - 3 || ink.Top < key.top + 3 ||
					ink.Bottom > key.bottom - 5)) fault = "TOO LONG FOR ITS KEY ";
			}
			if (on_key != (line.text < 0)) fault = "ON A KEY ";
			for (int other = 0; other < layout.Get_Line_Count(); ++other) {
				const RectClass &second = inks[other];
				if (other != index && ink.Left < second.Right && second.Left < ink.Right && ink.Top < second.Bottom &&
					second.Top < ink.Bottom) fault = "ON ANOTHER ";
			}
			bad += *fault != 0;
			if (*fault != 0 || model == "IF_LVL90LOAD") {
				WideStringClass letters;
				for (int letter = 0; letter < line.length; ++letter) letters += line.letters[letter];
				printf("a31.device_text picture %s %s%.0f,%.0f,%.0f,%.0f size=%d \"%s\"\n", model.c_str(), fault,
					ink.Left, ink.Top, ink.Right, ink.Bottom, line.size, Narrow(Wide(letters)).c_str());
			}
		}
		delete screen;
	}
	CampaignManager::Select_Backdrop_Number(0);
	printf("a31.device_text pictures=%u texts=%u bad=%u\n", pictures, texts, bad);
	return pictures >= 13U && bad == 0U;
}

// Every string comes from the database as it was, except for the table.
bool Check_Device_Texts()
{
	const bool pstv = Renegade_Vita_Is_PSTV();
	unsigned retail = 0U, changed = 0U, wrong = 0U, tall = 0U;
	FontCharsClass *hint = StyleMgrClass::Peek_Font(StyleMgrClass::FONT_INGAME_TXT);
	Wide_Set.clear();
	for (int index = 0; index < TranslateDBClass::Get_Object_Count(); ++index) {
		TDBObjClass *entry = TranslateDBClass::Get_Object(index);
		if (entry == NULL) continue;
		const WideStringClass &database = entry->Get_String(TranslateDBClass::LANGID_ENGLISH);
		const WideStringClass *device = Renegade_Vita_Text(entry->Get_ID(), TranslateDBClass::LANGID_ENGLISH);
		const WCHAR *shown = TranslateDBClass::Get_String(entry->Get_ID());
		if (device == NULL) {
			// The very same object, so the same bytes.
			++retail;
			wrong += &entry->Get_String() != &database || Wide(shown) != Wide(database);
			continue;
		}
		++changed;
		wrong += &entry->Get_String() != device || Wide(shown) != Wide(*device);
		wrong += entry->Get_English_String().Get_Length() != 0 && Wide(database).empty();
		if (Wide(shown).size() > 0U) Wide_Set.insert(Wide(shown));
		// The hints of a loading picture stand over each other, two lines each.
		if (strnicmp(entry->Get_ID_Desc(), "IDS_LoadScreen", 14) == 0 &&
			Line_Count(hint, shown, 300.0F) > std::max(Line_Count(hint, database, 300.0F), 2)) {
			printf("a31.device_text loading hint %u is taller than the original\n", unsigned(entry->Get_ID()));
			++tall;
		}
	}
	printf("a31.device_text database: retail=%u changed=%u wrong=%u tall=%u pstv=%d\n", retail, changed, wrong, tall, pstv);
	bool valid = wrong == 0U && tall == 0U && retail > 11000U && changed > 80U;

	// Every button name in the wide boxes of the Controls menu.
	FontCharsClass *bold = StyleMgrClass::Peek_Font(StyleMgrClass::FONT_CONTROLS);
	for (int key = 0; key < 0x7010; ++key) {
		const WCHAR *label = Renegade_Vita_Key_Label(key);
		if (label == NULL || Text_Width(bold, label) <= 130.0F) continue;
		printf("a31.device_text label of key %d is %.0f pixels wide\n", key, Text_Width(bold, label));
		valid = false;
	}
	// The runtime presents a loading picture at 640 x 480 and menus at 800 x 600.
	const RectClass before = Render2DClass::Get_Screen_Resolution();
	Render2DClass::Set_Screen_Resolution(RectClass(0, 0, 640, 480));
	valid = Check_Loading_Pictures() && valid;
	valid = Render2DClass::Get_Screen_Resolution().Width() == 640.0F && valid;
	Render2DClass::Set_Screen_Resolution(RectClass(0, 0, 800, 600));
	valid = Check_Texts<TechOptionsMenuClass>("tech_options", IDD_OPTIONS_TECH,
		{pstv ? u"PlayStation TV" : u"PlayStation Vita", u"960 x 544", u"Device:", u"Resolution:",
			u"*Lighting and texture filtering use fixed settings in this version."},
		{u"Current Bit Depth:", u"Driver:", u"Fixed", u"32"}) && valid;
	valid = Check_Texts<ControlsMenuClass>("controls", IDD_MENU_CONTROLS,
		{u"Cross", u"Circle", u"Triangle", u"Square", u"SELECT+D-pad Up", pstv ? u"R1" : u"R", u"Invert Look"},
		{u"Mouse Sensitivity:"}) && valid;
	valid = Check_Texts<QuitVerificationDialogClass>("quit", IDD_QUIT_TO_DESKTOP,
		{u"Are you sure you want to Quit the Game?"}, {}) && valid;
	A31_Interactive_Configure_Vita_Controls();
	// The console build adds the keys of a network game to these.
	static const int network_keys[][2] = {
		{INPUT_FUNCTION_TEAM_INFO_TOGGLE, DIK_F7}, {INPUT_FUNCTION_BATTLE_INFO_TOGGLE, DIK_F8},
		{INPUT_FUNCTION_BEGIN_PUBLIC_MESSAGE, DIK_T}, {INPUT_FUNCTION_BEGIN_TEAM_MESSAGE, DIK_Y}
	};
	int keys_before[4];
	for (int index = 0; index < 4; ++index) {
		keys_before[index] = Input::Get_Primary_Key_For_Function(network_keys[index][0]);
		Input::Set_Primary_Key_For_Function(network_keys[index][0], network_keys[index][1]);
	}
	valid = Check_Texts<CnCReferenceMenuClass>("reference", IDD_MENU_CNC_REFERENCE,
		{u"SELECT+Square", u"SELECT+Cross", u"SELECT+Triangle", u"SELECT+Circle", u"SELECT", u"Radio Commands:"},
		{u"Ctrl", u"Alt", u"and/or", u"0", u"9"}) && valid;
	for (int index = 0; index < 4; ++index)
		Input::Set_Primary_Key_For_Function(network_keys[index][0], keys_before[index]);
	valid = Check_Message_Box("save_message", IDS_MENU_SAVE_NO_DISK_SPACE_TITLE, IDS_MENU_SAVE_NO_DISK_SPACE_MSG) && valid;
	valid = Check_Message_Box("lan_message", IDS_MP_UNABLE_INITIALIZE_LAN, IDS_MP_NO_LAN_IP_ADDRESSES_FOUND) && valid;
	valid = Check_Texts<TemplateProbe<IDD_CNC_PURCHASE_MAIN_SCREEN> >("purchase_main", IDD_CNC_PURCHASE_MAIN_SCREEN, {}, {}) && valid;
	valid = Check_Texts<TemplateProbe<IDD_CNC_PURCHASE_SCREEN> >("purchase", IDD_CNC_PURCHASE_SCREEN, {}, {}) && valid;
	valid = Check_Radio_List() && valid;
	const int first_static = 0xffff;	// IDC_STATIC as a template stores it
	RenegadeVitaDirectIPDialog::Open_Address(L"");
	DialogBaseClass *dialog = Opened(IDD_MP_CHANGE_LAN_NICKNAME);
	valid = Check_Written("address", dialog, first_static, {RENEGADE_VITA_ADDRESS_FORMAT, RENEGADE_VITA_ADDRESS_READY,
		RENEGADE_VITA_ADDRESS_NEEDS_IDENTITY, L"Connecting to server...", L"Circle to cancel"}) && valid;
	if (dialog != NULL) Close(dialog);
	START_DIALOG(ServerListProbe);
	dialog = Opened(IDD_MP_LAN_GAME_LIST);
	valid = Check_Written("servers", dialog, IDC_MP_NICKNAME_STATIC, {RENEGADE_VITA_SERVERS_NEED_CA, RENEGADE_VITA_SERVERS_UNAVAILABLE,
		RENEGADE_VITA_SERVERS_LOADING, RENEGADE_VITA_SERVERS_READY, RENEGADE_VITA_SERVERS_NONE}) && valid;
	valid = Check_Title("servers", dialog) && valid;
	if (dialog != NULL) Close(dialog);
	Render2DClass::Set_Screen_Resolution(before);
	return Check(pstv ? "device_texts_pstv" : "device_texts", valid);
}

// The template of the pause screen without its tabs, which need a mission.
struct PauseScreenProbe : MenuDialogClass {
	PauseScreenProbe() : MenuDialogClass(IDD_MENU_EVA_ENCYCLOPEDIA) {}
};

bool Check_Host_Setup()
{
	using namespace RenegadeMatchBots;
	cGameData *previous = PTheGameData;
	PTheGameData = cGameData::Create_Game_Of_Type(cGameData::GAME_TYPE_CNC);
	The_Game()->Set_Max_Players(4);
	The_Game()->Set_Map_Name("C&C_Field.mix");
	The_Game()->Set_Map_Cycle(0, "C&C_Field.mix");
	The_Game()->Set_Map_Cycle(1, "C&C_Walls.mix");
	auto *host = new MPLanHostOptionsMenuClass;
	host->Start_Dialog();
	bool valid = Opened(IDD_MP_LAN_HOST_OPTIONS) == host;
	auto *start = host->Get_Dlg_Item(IDC_MENU_MP_LAN_START_BUTTON);
	auto *bots = host->Get_Dlg_Item(HostCountID);
	auto *back = host->Get_Dlg_Item(IDC_MENU_BACK_BUTTON);
	auto *save = host->Get_Dlg_Item(IDC_SAVELOAD_BUTTON);
	auto *tab = host->Get_Dlg_Item(IDC_TABCTRL);
	if (valid && start && bots && back && save && tab && tab->As_TabCtrlClass()) {
		auto *tabs = tab->As_TabCtrlClass();
		const auto &box = bots->Get_Window_Rect();
		valid = Check("inline_button", bots->Is_Visible() && bots->Is_Enabled() &&
			bots->As_ButtonCtrlClass() && box.Left > back->Get_Window_Rect().Right &&
			box.Right < save->Get_Window_Rect().Left && box.Top == start->Get_Window_Rect().Top &&
			Wide(bots->Get_Text()) == u"Bot Count   < 0 >") && valid;
		// Feed the actual DirectInput-to-WWUI dispatch. Each release inside
		// adjusts once, even if WWUI classifies a rapid tap as a double-click.
		auto pointer = [&](float fraction, bool down, bool steer = false) {
			DirectInput::Reset_Cursor_Pos(Vector2(box.Left + box.Width() * fraction, box.Top + box.Height() * 0.5f));
			A31_Host_Set_Menu_Pad(true, steer ? 195 : 128, 128, down, 0, 0.016f);
			WW3D::Sync(WW3D::Get_Sync_Time() + 16U);
			Input::Update();
			A4_Frontend_Pump_WWUI_Key_Transitions();
			DialogMgrClass::On_Frame_Update();
			DialogMgrClass::Render();
		};
		Input::Menu_Enable(true);
		pointer(0.75f, false, true);
		for (float at : {0.75f, 0.75f, 0.25f}) {
			pointer(at, true);
			pointer(at, false);
		}
		pointer(0.75f, true);
		pointer(-0.1f, false);
		valid = Check("inline_pointer", Wide(bots->Get_Text()) == u"Bot Count   < 1 >" &&
			!DialogMgrClass::Get_Capture() && DialogMgrClass::Get_Active_Dialog() == host) && valid;
		pointer(0.25f, true);
		pointer(0.25f, false);
		A31_Host_Set_Menu_Pad(false, 128, 128, false, 0, 0.0f);
		valid = Check("inline_pointer_zero", Wide(bots->Get_Text()) == u"Bot Count   < 0 >") && valid;
		start->Set_Focus();
		Press(VK_DOWN);
		Press(VK_LEFT);
		Frames(4);
		valid = Check("inline_wrap", DialogMgrClass::Get_Focus() == bots &&
			Wide(bots->Get_Text()) == u"Bot Count   < 24 >   High load" &&
			Selected(Mode::LAN) == 0 && Selected(Mode::Practice) == 0) && valid;
		// A held key cannot wrap an end stop or change the active match.
		Handle_Host_Key(*host, NULL, VK_RIGHT, 0x40000000U);
		Apply_Host_Count(*host, 4);
		valid = Check("inline_limit", Selected(Mode::LAN) == 24 &&
			The_Game()->Get_Max_Players() == 4) && valid;
		Limit_Host_Count(*host, 126);
		Apply_Host_Count(*host, 126);
		valid = Check("inline_capacity", Selected(Mode::LAN) == 1 &&
			Wide(bots->Get_Text()) == u"Bot Count   < 1 >   Max 1") && valid;
		Limit_Host_Count(*host, 0);
		Limit_Host_Count(*host, 4);
		valid = Check("inline_restore", Wide(bots->Get_Text()) == u"Bot Count   < 24 >   High load") && valid;
		Press(VK_RIGHT);
		Press(VK_RETURN);
		Apply_Host_Count(*host, 4);
		valid = Check("inline_accept", DialogMgrClass::Get_Focus() == start &&
			DialogMgrClass::Get_Active_Dialog() == host && Selected(Mode::LAN) == 0) && valid;
		Press(VK_PRIOR);
		Press(VK_DOWN);
		auto *available = Find(host, IDC_AVAILABLE_MAP_LIST_CTRL);
		auto *cycle = Find(host, IDC_MAP_CYCLE_LIST_CTRL);
		valid = Check("inline_map_tab", tabs->Get_Curr_Tab() == tabs->Get_Tab_Count() - 1 &&
			available && cycle && DialogMgrClass::Get_Focus() == available) && valid;
		if (available && cycle && available->As_ListCtrlClass() && cycle->As_ListCtrlClass()) {
			auto *left = available->As_ListCtrlClass();
			auto *right = cycle->As_ListCtrlClass();
			int before = left->Get_Entry_Count();
			printf("a31.lan_lists available=%d cycle=%d\n", before, right->Get_Entry_Count());
			if (before > 0 && right->Get_Entry_Count() == 2) {
				const auto added = Wide(left->Get_Entry_Text(0, 0));
				Press(VK_RETURN);
				Press(VK_RIGHT);
				valid = Check("inline_map_add", DialogMgrClass::Get_Focus() == cycle &&
					right->Get_Entry_Count() == 3 && left->Get_Entry_Count() == before - 1 &&
					Wide(right->Get_Entry_Text(2, 0)) == added) && valid;
				Press(VK_NEXT);
				valid = Check("inline_move_map", right->Get_Curr_Sel() == 1 &&
					Wide(right->Get_Entry_Text(0, 0)) == u"C&C_Walls.mix" &&
					Wide(right->Get_Entry_Text(1, 0)) == u"C&C_Field.mix") && valid;
				Press(VK_DOWN);
				Press(VK_RETURN);
				valid = Check("inline_map_remove", left->Get_Entry_Count() == before &&
					right->Get_Entry_Count() == 2) && valid;
				valid = Check("inline_map_apply", tabs->Apply_Changes_On_Tabs() &&
					!stricmp(The_Game()->Get_Map_Name(), "C&C_Walls.mix") &&
					!stricmp(The_Game()->Get_Map_Cycle(0), "C&C_Walls.mix") &&
					!stricmp(The_Game()->Get_Map_Cycle(1), "C&C_Field.mix") &&
					The_Game()->Get_Map_Cycle(2).Is_Empty()) && valid;
			} else valid = false;
		} else valid = false;
	} else valid = false;
	Close(host);
	host->Release_Ref();
	delete PTheGameData;
	PTheGameData = previous;
	return valid;
}

bool Check_Bot_Dialog()
{
	using namespace RenegadeMatchBots;
	struct StartProbe : PopupDialogClass {
		StartProbe() : PopupDialogClass(IDD_QUIT_TO_DESKTOP) {}
		int Confirmations = 0;
		int Transitions = 0;
		// The retail menu normally animates when the selector closes.
		// Even a single transition frame defers WWUI activation.
		DialogTransitionClass *Get_Transition_In(DialogBaseClass *previous) override
		{
			if (previous && previous->Get_Dlg_ID() == IDD_MP_CHANGE_LAN_NICKNAME &&
				!Confirming_Practice(this, previous)) {
				++Transitions;
				return new DialogTransitionClass(DialogTransitionClass::SCREEN_IN);
			}
			return nullptr;
		}
		void On_Command(int button, int message, DWORD) override
		{
			if (button == IDC_MENU_START_PRACTICE_GAME_BUTTON && message == Confirmed) ++Confirmations;
		}
	};
	// Cancel from Practice must go back to the actual menu without starting.
	auto *menu = DialogMgrClass::Get_Active_Dialog();
	if (!menu || menu->Get_Dlg_ID() != IDD_MENU_MAIN) return false;
	menu->On_Command(IDC_MENU_START_PRACTICE_GAME_BUTTON, 0, 0);
	auto *dialog = Opened(IDD_MP_CHANGE_LAN_NICKNAME);
	if (!dialog) return false;
	Press(VK_RIGHT);
	bool valid = Wide(dialog->Get_Dlg_Item_Text(IDC_MP_NICKNAME_STATIC)) == u"<  1 extra bot  >" &&
		Capacity(1) == MaxExtra && Capacity(4) == MaxExtra && Capacity(126) == 1 &&
		!Capacity(127) && !Capacity(128) && !Capacity(0);
	Press(VK_ESCAPE);
	valid = Opened(IDD_MENU_MAIN) == menu && Selected(Mode::Practice) == 0 && valid;

	auto *owner = new StartProbe;
	owner->Start_Dialog();
	valid = Opened(IDD_QUIT_TO_DESKTOP) == owner && valid;
	auto choose = [&](int key, int exit, int expected, int commands) {
		Choose_Practice(*owner, IDC_MENU_START_PRACTICE_GAME_BUTTON);
		auto *popup = Opened(IDD_MP_CHANGE_LAN_NICKNAME);
		if (!popup) return false;
		auto *edit = popup->Get_Dlg_Item(IDC_NICKNAME_EDIT);
		bool ok = edit && !edit->Is_Visible() && !edit->Is_Enabled() &&
			DialogMgrClass::Get_Focus() == popup->Get_Dlg_Item(IDOK);
		if (Selected(Mode::Practice) == 0 && key == VK_LEFT) {
			for (int i = 0; i < 8; ++i) Press(VK_RIGHT);
			Frames(3);
			ok = Wide(popup->Get_Dlg_Item_Text(IDC_MP_NICKNAME_STATIC)) == u"<  8 extra bots  >" &&
				Wide(popup->Get_Dlg_Item_Text(0xffff)) == u"Left / Right    Recommended" &&
				Check_Written("match_bots", popup, 0xffff, { popup->Get_Dlg_Item_Text(0xffff) }) && ok;
			for (int i = 0; i < 8; ++i) Press(VK_LEFT);
		}
		Press(key);
		Frames(3);
		for (int id : { IDC_MP_NICKNAME_STATIC, 0xffff }) {
			ok = Check_Written("match_bots", popup, id, { popup->Get_Dlg_Item_Text(id) }) && ok;
		}
		Press(exit);
		return Opened(IDD_QUIT_TO_DESKTOP) == owner && ok && Selected(Mode::Practice) == expected &&
			Selected(Mode::LAN) == 0 && owner->Confirmations == commands;
	};
	valid = choose(VK_LEFT, VK_RETURN, MaxExtra, 1) && valid;
	valid = choose(VK_LEFT, VK_ESCAPE, MaxExtra, 1) && valid;
	valid = choose(VK_RIGHT, VK_RETURN, 0, 2) && valid;
	valid = owner->Transitions == 1 && valid;
	Close(owner);
	owner->Release_Ref();
	return valid;
}

bool Check_Start_Leaves_Pause_Screen()
{
	A4_Frontend_Begin_Pause_Loop();
	START_DIALOG(PauseScreenProbe);
	Hold(VK_PAUSE, true);	// no pause screen yet: the press that opens it
	DialogBaseClass *dialog = Opened(IDD_MENU_EVA_ENCYCLOPEDIA);
	A4_Frontend_Prime_WWUI_Key_Transitions();
	Hold(VK_PAUSE, false);
	Frames(120U);
	bool valid = Check("start_release_keeps_pause_screen", dialog != NULL &&
		DialogMgrClass::Get_Active_Dialog() == dialog);
	if (dialog == NULL) return false;
	Hold(VK_PAUSE, true);
	Frames(120U);
	valid = Check("start_waits_for_release", DialogMgrClass::Get_Active_Dialog() == dialog) && valid;
	Hold(VK_PAUSE, false);
	Frames(120U);
	const bool closed = DialogMgrClass::Get_Active_Dialog() != dialog;
	valid = Check("start_leaves_pause_screen", closed) && valid;
	if (!closed) Close(dialog);

	// Only the pause screen. A popup keeps its own choices.
	START_DIALOG(DeathOptionsPopupClass);
	dialog = Opened(IDD_DEATH_OPTIONS);
	Press(VK_PAUSE);
	Frames(120U);
	valid = Check("start_keeps_death_popup", dialog != NULL &&
		DialogMgrClass::Get_Active_Dialog() == dialog) && valid;
	if (dialog != NULL) Close(dialog);
	return valid;
}

} // namespace

bool Host_Validate_Dialog_Controls()
{
	bool valid = true;
	if (::getenv("RENEGADE_HOST_DEVICE_TEXT") != NULL) return Check("valid", Check_Device_Texts());
	valid = Check("match_bots", Check_Bot_Dialog()) && valid;
	valid = Check("lan_host_setup", Check_Host_Setup()) && valid;
	START_DIALOG(ControlsMenuClass);
	DialogBaseClass *controls = Opened(IDD_MENU_CONTROLS);
	valid = Check("controls_opened", controls != NULL) && valid;
	if (controls != NULL) {
		DialogControlClass *control = Find(controls, IDC_CONTROL_TABCTRL);
		TabCtrlClass *tabs = control != NULL ? As<TabCtrlClass>(control) : NULL;
		if (tabs != NULL) {
			char name[32];
			for (int tab = 0; tab < tabs->Get_Tab_Count(); ++tab) {
				tabs->Set_Curr_Tab(tab);
				Frames(2U);
				if (Find(controls, IDC_MOUSE_SENSITIVITY_SLIDER) != NULL)
					valid = Check_Look_Tab(controls) && valid;
				if (tab == 0) valid = Check_Bindings(controls) && valid;
				snprintf(name, sizeof(name), "controls_tab_%d", tab);
				valid = Unreachable(controls, name) == 0U && valid;
			}
		} else valid = false;
		Close(controls);
	}
	valid = Survey<OptionsMenuClass>("options", IDD_MENU_OPTIONS) && valid;
	valid = Survey<TechOptionsMenuClass>("tech_options", IDD_OPTIONS_TECH) && valid;
	valid = Survey<ControlSaveLoadMenuClass>("control_save_load", IDD_MENU_CONTROL_SAVELOAD) && valid;
	valid = Survey<LoadSPGameMenuClass>("load_game", IDD_MENU_LOAD_SP_GAME) && valid;
	valid = Survey<SaveGameMenuClass>("save_game", IDD_MENU_SAVE_GAME) && valid;
	valid = Survey<MovieOptionsMenuClass>("movies", IDD_OPTIONS_MOVIES) && valid;
	valid = Survey<StartSPGameDialogClass>("start_game", IDD_MENU_START_SP) && valid;
	valid = Survey<DifficultyMenuClass>("difficulty", IDD_MENU_DIFFICULTY) && valid;
	valid = Survey<DeathOptionsPopupClass>("death", IDD_DEATH_OPTIONS) && valid;
	valid = Survey<FailedOptionsPopupClass>("failed", IDD_FAILED_OPTIONS) && valid;
	valid = Survey<HelpScreenDialogClass>("help", IDD_HELP_SCREEN) && valid;
	valid = Check_Help_Screen(false, "help_texts_fit") && valid;
	valid = Check_Help_Screen(true, "help_texts_fit_pstv") && valid;
	valid = Check_Help_With_Long_Names(false) && valid;
	valid = Check_Help_With_Long_Names(true) && valid;
	valid = Check_Help_Follows_Assignment() && valid;
	valid = Check_Device_Texts() && valid;
	valid = Survey<QuitVerificationDialogClass>("quit", IDD_QUIT_TO_DESKTOP) && valid;
	valid = MapProbe().Check_Keys() && valid;
	valid = Check("pictures_take_no_focus", !ImageCtrlClass().Wants_Focus()) && valid;
	valid = Check_Load_Menu() && valid;
	valid = Check_Settings_Survive() && valid;
	valid = Check_Profile_List() && valid;
	valid = Check_Profile_Recovery() && valid;
	valid = Check_Start_Leaves_Pause_Screen() && valid;
	return Check("valid", valid);
}

// Exercise real score controls in a private profile. A repeated question
// must be a new dialog even when WWUI reuses both the address and focus.
extern StringClass _SSStats_map_name;
static bool Check_Rank_Prompt()
{
	using namespace RenegadeMissionRanks;
	std::string original, key;
	{
		Lock lock;
		original = State().path;
		key = State().key;
	}
	char temp[] = "/tmp/renegade-rank-dialog-XXXXXX";
	if (original.empty() || key.empty() || !mkdtemp(temp)) return false;
	const std::string path = std::string(temp) + "/test.cfg";
	const std::string scratch = path + ".tmp", offline = path + ".offline";
	const std::string level = _SSStats_map_name.Peek_Buffer();
	const std::string mission = level.substr(0, level.find_last_of('.'));
	enum Scenario { Decline, Escape, Shutdown, Retry, Reopen };
	const char *labels[] = {"rank_declined", "rank_escape", "rank_shutdown", "rank_retry_saved", "rank_reopened"};
	bool valid = true;
	for (int test = Decline; valid && test <= Reopen; ++test) {
		valid = Configure(path.c_str(), key.c_str()) && Set("TEST", 4);
		if (test == Reopen) {
			valid = valid && rename(path.c_str(), offline.c_str()) == 0 && mkdir(path.c_str(), 0700) == 0 &&
				!Configure(path.c_str(), key.c_str()) && !Get_Status().ready;
		} else valid = valid && mkdir(scratch.c_str(), 0700) == 0;
		if (!valid) break;
		unsigned generation = RenegadeRankWarning::Prompt_Generation();
		START_DIALOG(ScoreScreenDialogClass);
		DialogBaseClass *score = DialogMgrClass::Get_Active_Dialog();
		valid = score && score->Get_Dlg_ID() == IDD_SCORE_SCREEN;
		const int controls[] = {IDC_MISSION_EVAL_STAR_1, IDC_MISSION_EVAL_STAR_2, IDC_MISSION_EVAL_STAR_3,
			IDC_MISSION_EVAL_STAR_4, IDC_MISSION_EVAL_STAR_5};
		int earned = 0;
		for (int id : controls) {
			DialogControlClass *star = valid ? score->Get_Dlg_Item(id) : NULL;
			if (!star) valid = false;
			else if (star->Is_Visible()) ++earned;
		}
		valid = valid && earned >= 1 && earned <= 5;
		for (int press = 0; valid && press < (test == Decline ? 2 : 1); ++press) {
			const int choice = press == 0 ? IDYES : IDNO;
			DialogBaseClass *popup = Opened(IDD_MESSAGEBOX_YESNO);
			DialogControlClass *button = popup ? popup->Get_Dlg_Item(choice) : NULL;
			const WCHAR *text = popup ? popup->Get_Dlg_Item_Text(IDC_MESSAGE) : NULL;
			valid = button && button->Is_Enabled() && button->Is_Visible() && text &&
				Wide(text) == Wide(RenegadeRankWarning::Text(TranslateDBClass::Get_Current_Language())) &&
				RenegadeRankWarning::Prompt_Generation() == ++generation &&
				(test == Reopen ? !Get_Status().ready :
					(Get_Status().count == 1 && !Get_Status().last_write_ok && Get("TEST") == 4));
			if (!Check("rank_warning", valid) || test == Shutdown) break;
			if (test == Retry) valid = rmdir(scratch.c_str()) == 0;
			if (test == Reopen) valid = rmdir(path.c_str()) == 0 && rename(offline.c_str(), path.c_str()) == 0;
			DialogMgrClass::Set_Focus(button);
			Press(test == Escape ? VK_ESCAPE : VK_RETURN);
			Frames(12U);
		}
		if (test != Shutdown) valid = valid && DialogMgrClass::Get_Active_Dialog() == score;
		ScoreScreenDialogClass::Set_Forced_Teardown(true);
		DialogMgrClass::Flush_Dialogs();
		ScoreScreenDialogClass::Set_Forced_Teardown(false);
		const bool saved = test == Retry || test == Reopen;
		valid = valid && !DialogMgrClass::Get_Active_Dialog() && Configure(path.c_str(), key.c_str()) &&
			Get("TEST") == 4 && Get_Status().count == (saved ? 2U : 1U) &&
			Get(mission.c_str(), 0) == (saved ? earned : 0);
		if (!saved) valid = rmdir(scratch.c_str()) == 0 && valid;
		valid = remove(path.c_str()) == 0 && valid;
		Check(labels[test], valid);
	}
	const bool restored = Configure(original.c_str(), key.c_str());
	rmdir(scratch.c_str());
	rmdir(path.c_str());
	remove(path.c_str());
	remove(offline.c_str());
	return rmdir(temp) == 0 && restored && valid;
}

// The pause screen with its seven tabs and the score screen need a mission.
bool Host_Validate_Mission_Dialog_Controls()
{
	A4_Frontend_Begin_Pause_Loop();
	bool valid = Survey<EVAEncyclopediaMenuClass>("eva", IDD_MENU_EVA_ENCYCLOPEDIA);

	START_DIALOG(EVAEncyclopediaMenuClass);
	DialogBaseClass *eva = Opened(IDD_MENU_EVA_ENCYCLOPEDIA);
	if (eva != NULL) {
		TabCtrlClass *tabs = As<TabCtrlClass>(eva->Get_Dlg_Item(IDC_GENERIC_TABCTRL));
		printf("a31.dialog_controls eva: order");
		for (DialogControlClass *control : Focusable(eva)) printf(" %s:%d", Kind(control), control->Get_ID());
		printf(" (resume %d save %d)\n", int(IDC_MENU_BACK_BUTTON), int(IDC_MENU_SAVE_SP_GAME_BUTTON));
		// It opens on Resume, and Save is a few steps along the same row.
		DialogControlClass *first = DialogMgrClass::Get_Focus();
		valid = Check("eva_opens_on_resume", first != NULL && first->Get_ID() == IDC_MENU_BACK_BUTTON) && valid;
		unsigned along = 0U;
		while (along < 8U && DialogMgrClass::Get_Focus() != NULL &&
			DialogMgrClass::Get_Focus()->Get_ID() != IDC_MENU_SAVE_SP_GAME_BUTTON) {
			Press(VK_RIGHT);
			++along;
		}
		printf("a31.dialog_controls eva: right %u times to save\n", along);
		valid = Check("eva_row_reaches_save", along < 8U) && valid;
		Press(VK_RETURN);
		DialogBaseClass *save = Opened(IDD_MENU_SAVE_GAME);
		valid = Check("eva_save_opens", save != NULL) && valid;
		if (save != NULL) Close(save);
		valid = Check("eva_returns_from_save", DialogMgrClass::Get_Active_Dialog() == eva) && valid;
		// The first thing a player presses is down. On every page it has to
		// lead out of the tabs and through the page to the row at the bottom.
		for (int tab = 0; tab < tabs->Get_Tab_Count(); ++tab) {
			tabs->Set_Curr_Tab(tab);
			Frames(2U);
			DialogMgrClass::Set_Focus(tabs);
			unsigned presses = 0U;
			DialogControlClass *focus = tabs;
			while (presses < 200U && focus != NULL && As<MenuEntryCtrlClass>(focus) == NULL) {
				Press(VK_DOWN);
				++presses;
				focus = DialogMgrClass::Get_Focus();
			}
			const bool arrived = focus != NULL && As<MenuEntryCtrlClass>(focus) != NULL;
			printf("a31.dialog_controls eva: tab %d down %u times ends on %s %d\n", tab, presses,
				Kind(focus), focus != NULL ? focus->Get_ID() : 0);
			valid = arrived && valid;
			// Along the row to Save.
			unsigned steps = 0U;
			while (arrived && steps < 12U && focus != NULL && focus->Get_ID() != IDC_MENU_SAVE_SP_GAME_BUTTON) {
				Press(VK_RIGHT);
				++steps;
				focus = DialogMgrClass::Get_Focus();
			}
			valid = Check("eva_down_reaches_save", focus != NULL &&
				focus->Get_ID() == IDC_MENU_SAVE_SP_GAME_BUTTON) && valid;
		}
		tabs->Set_Curr_Tab(0);
		Frames(2U);
		// The entries form one row along the bottom.
		DialogControlClass *back = Find(eva, IDC_MENU_BACK_BUTTON);
		DialogMgrClass::Set_Focus(back);
		Press(VK_DOWN);
		valid = Check("down_reaches_eva_tabs", back != NULL && DialogMgrClass::Get_Focus() == tabs) && valid;
		tabs->Set_Curr_Tab(1);
		Frames(2U);
		DialogControlClass *map = Find(eva, IDC_MAP_CTRL);
		DialogControlClass *text = Find(eva, IDC_OBJECT_DESC_LIST);
		valid = Check("eva_map_takes_focus", map != NULL) && valid;
		if (map != NULL && text != NULL) {
			DialogMgrClass::Set_Focus(map);
			Press(VK_RETURN);
			valid = Check("eva_map_describes_marker",
				As<ListCtrlClass>(text)->Get_Entry_Count() > 0) && valid;
		}
		Press(VK_PAUSE);
		Frames(120U);
		const bool closed = DialogMgrClass::Get_Active_Dialog() != eva;
		valid = Check("start_leaves_eva", closed) && valid;
		if (!closed) Close(eva);
		// The button for the map opens the same menu on another page.
		EVAEncyclopediaMenuClass::Display(EVAEncyclopediaMenuClass::TAB_MAP);
		DialogBaseClass *map_menu = Opened(IDD_MENU_EVA_ENCYCLOPEDIA);
		DialogControlClass *map_focus = DialogMgrClass::Get_Focus();
		valid = Check("eva_map_opens_on_resume", map_menu != NULL && map_focus != NULL &&
			map_focus->Get_ID() == IDC_MENU_BACK_BUTTON) && valid;
		if (map_menu != NULL) Close(map_menu);
	} else valid = false;

	ScoreScreenGameModeClass().Save_Stats();
	valid = Check_Rank_Prompt() && valid;
	ScoreScreenDialogClass::Set_Forced_Teardown(true);
	valid = Survey<ScoreScreenDialogClass>("score", IDD_SCORE_SCREEN) && valid;
	ScoreScreenDialogClass::Set_Forced_Teardown(false);
	A4_Frontend_End_Menu_Loop();
	return Check("mission_valid", valid);
}
