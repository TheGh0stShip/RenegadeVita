#pragma once
// Right stick as the menu pointer, through the original dialogs. A synthetic
// pad enters DirectInput::Read(); from there Input::Update, the WWUI key pump,
// RenegadeUIInputClass, DialogMgrClass and the controls are the game's own.
// Included by a31_interactive_main.cpp inside its anonymous namespace.

struct MenuPointerProbe
{
	float seconds = 1.0F / 60.0F;
	bool passed = true;

	void Check(const char *name, bool ok)
	{
		printf("a31.menu_pointer %s fps=%d ok=%d\n", name, int(1.0F / seconds + 0.5F), int(ok));
		passed = passed && ok;
	}
	void Frame(int rx = 128, int ry = 128, bool cross = false, int key = 0)
	{
		A31_Host_Set_Menu_Pad(true, (unsigned char)rx, (unsigned char)ry, cross, key, seconds);
		WW3D::Sync(WW3D::Get_Sync_Time() + unsigned(seconds * 1000.0F));
		Input::Update();
		A4_Frontend_Pump_WWUI_Key_Transitions();
		DialogMgrClass::On_Frame_Update();
		DialogMgrClass::Render();
	}
	// Dialog transitions and the pushed glow run on the wall clock.
	template<class Condition> bool Wait(Condition condition, bool cross = false)
	{
		for (int i = 0; i < 600; ++i) {
			if (condition()) return true;
			Frame(128, 128, cross);
			usleep(5000);
		}
		return condition();
	}
	bool Settle(int dialog_id)
	{
		return Wait([&] {
			DialogBaseClass *dialog = DialogMgrClass::Get_Active_Dialog();
			return dialog && dialog->Get_Dlg_ID() == dialog_id;
		});
	}
	static Vector2 Cursor()
	{
		Vector3 pos;
		DirectInput::Get_Cursor_Pos(&pos);
		return Vector2(pos.X, pos.Y);
	}
	void Tap(int key) { Frame(128, 128, false, key); Frame(); }
	void Click() { Frame(128, 128, true); Frame(128, 128, true); Frame(); }

	// Look at the pointer, tilt towards the target, release on top of it.
	bool Steer(const Vector2 &target, bool cross = false)
	{
		for (int i = 0; i < 900; ++i) {
			const Vector2 at = Cursor();
			const RectClass &screen = Render2DClass::Get_Screen_Resolution();
			const float dx = (target.X - at.X) * 960.0F / screen.Width();
			const float dy = (target.Y - at.Y) * 544.0F / screen.Height();
			const float distance = WWMath::Sqrt(dx * dx + dy * dy);
			if (distance < 3.0F) { Frame(128, 128, cross); return true; }
			const float tilt = WWMath::Clamp(distance / 160.0F, 0.34F, 1.0F);
			Frame(128 + int(dx / distance * tilt * 127.0F),
				128 + int(dy / distance * tilt * 127.0F), cross);
		}
		return false;
	}
	static Vector2 Center(DialogControlClass *control)
	{
		return control->Get_Window_Rect().Center();
	}

	void Movement()
	{
		const RectClass &screen = Render2DClass::Get_Screen_Resolution();
		DirectInput::Reset_Cursor_Pos(Vector2(100, 300));
		DialogControlClass *focus = DialogMgrClass::Get_Focus();
		for (int i = 0; i < 300; ++i)
			Frame(128 + (i * 7919) % 25 - 12, 128 + (i * 104729) % 25 - 12);
		Check("noise_keeps_pointer_and_focus", Cursor().X == 100 && Cursor().Y == 300 &&
			DialogMgrClass::Get_Focus() == focus);

		const int half_second = int(0.5F / seconds + 0.5F);
		for (int i = 0; i < half_second; ++i) Frame(255, 128);
		Frame();
		// 720 panel pixels per second after a 0.3 s ramp from 35 %.
		const float travelled = (Cursor().X - 100) * 960.0F / screen.Width();
		printf("a31.menu_pointer travelled=%.2f\n", travelled);
		Check("half_second_distance", WWMath::Fabs(travelled - 289.8F) < 1.0F &&
			WWMath::Fabs(Cursor().Y - 300) < 1.0F);

		for (int i = 0; i < 4 * half_second; ++i) Frame(255, 255);
		Check("clamped_bottom_right", Cursor().X == screen.Right - 5 && Cursor().Y == screen.Bottom - 5);
		for (int i = 0; i < 6 * half_second; ++i) Frame(0, 0);
		Check("clamped_top_left", Cursor().X == screen.Left && Cursor().Y == screen.Top);
		Frame();
	}

	// MenuEntryCtrlClass::On_Create takes the clickable width from
	// Get_Text_Extents, which is zero without a graphics device, as on the
	// host. Give the entry the width that the same font yields on a device.
	static void Lay_Out_Entry(DialogControlClass *entry)
	{
		RectClass rect = entry->Get_Window_Rect();
		if (rect.Width() > 0) return;
		FontCharsClass *font = StyleMgrClass::Get_Font(StyleMgrClass::FONT_MENU);
		if (!font) return;
		for (const WCHAR *text = entry->Get_Text(); text && *text; ++text)
			rect.Right += font->Get_Char_Spacing(*text);
		rect.Right += font->Get_Char_Spacing((WCHAR)'W');
		font->Release_Ref();
		entry->Set_Window_Rect(rect);
	}

	void Main_Menu()
	{
		DialogBaseClass *menu = DialogMgrClass::Get_Active_Dialog();
		DialogControlClass *options = menu->Get_Dlg_Item(IDC_MENU_OPTIONS_BUTTON);
		if (!options) { Check("options_entry", false); return; }
		Lay_Out_Entry(options);
		Check("steer_to_options", Steer(Center(options)));
		Check("hover_focuses_entry", DialogMgrClass::Get_Focus() == options);

		// Focus navigation takes over and a resting pointer leaves it alone.
		Tap(VK_DOWN);
		DialogControlClass *navigated = DialogMgrClass::Get_Focus();
		for (int i = 0; i < 30; ++i) Frame(131, 125);
		Check("dpad_wins_over_resting_pointer", navigated && navigated != options &&
			DialogMgrClass::Get_Focus() == navigated);

		// A click on the background drops the focus; the D-pad must bring it back.
		Steer(Vector2(Render2DClass::Get_Screen_Resolution().Right - 12, 12));
		Click();
		Check("background_click_opens_nothing", DialogMgrClass::Get_Active_Dialog() == menu);
		Tap(VK_DOWN);
		Check("dpad_after_background_click", DialogMgrClass::Get_Focus() != NULL);

		Steer(Center(options));
		Click();
		Check("click_opens_options", Settle(IDD_MENU_OPTIONS));
		DialogBaseClass *dialog = DialogMgrClass::Get_Active_Dialog();
		if (dialog && dialog != menu) dialog->End_Dialog();
		Check("back_to_main", Settle(IDD_MENU_MAIN));
	}

	void Confirmation()
	{
		for (int pass = 0; pass < 2; ++pass) {
			ConfirmationChoiceProbe observer;
			if (!DlgMsgBox::DoDialog(L"Pointer test", L"Select No", DlgMsgBox::YesNo, &observer)) {
				Check("confirmation", false);
				return;
			}
			DialogBaseClass *dialog = DialogMgrClass::Get_Active_Dialog();
			dialog->Add_Ref();
			DialogControlClass *yes = dialog->Get_Dlg_Item(IDYES);
			DialogControlClass *no = dialog->Get_Dlg_Item(IDNO);
			Frame();
			Steer(Center(no));
			DialogMgrClass::Set_Focus(yes);
			if (pass == 1) { Tap(VK_RIGHT); DialogMgrClass::Set_Focus(yes); }
			Click();
			Wait([&] { return observer.choice != DlgMsgBoxEvent::None; });
			// Stick last: the button under the pointer. D-pad last: the focus.
			Check(pass == 0 ? "stick_last_clicks_pointer" : "dpad_last_confirms_focus",
				observer.choice == (pass == 0 ? DlgMsgBoxEvent::No : DlgMsgBoxEvent::Yes));
			if (observer.choice == DlgMsgBoxEvent::None) dialog->End_Dialog();
			REF_PTR_RELEASE(dialog);
			Settle(IDD_MENU_MAIN);
		}
	}

	// Click a row to focus it, click again to make it wait, then Cross is the
	// new button. A click elsewhere must still work while a row has the focus.
	void Key_Bindings()
	{
		START_DIALOG(ControlsMenuClass);
		const bool open = Settle(IDD_MENU_CONTROLS);
		DialogBaseClass *dialog = DialogMgrClass::Get_Active_Dialog();
		DialogControlClass *row = NULL, *other = NULL;
		for (DialogControlClass *control = NULL; open;) {
			control = dialog->Find_Next_Control(control, 1);
			if (!control || control == row) break;
			if (!control->As_InputCtrlClass()) continue;
			if (!row) row = control;
			else { other = control; break; }
		}
		Check("binding_rows", row && other);
		if (row && other) {
			const int function = int(row->As_InputCtrlClass()->Get_User_Data()) - 1;
			const int before = Input::Get_Primary_Key_For_Function(function);
			Steer(Center(row));
			Click();
			Check("click_focuses_row", DialogMgrClass::Get_Focus() == row &&
				!row->As_InputCtrlClass()->Is_Waiting_For_Key());
			Steer(Center(other));
			Click();
			Check("click_leaves_focused_row", DialogMgrClass::Get_Focus() == other);
			Steer(Center(row));
			Click();
			// The row ignores the button for half a second after it got the focus.
			for (int i = 0; i < 60; ++i) { Frame(); usleep(10000); }
			Click();
			Check("second_click_waits", row->As_InputCtrlClass()->Is_Waiting_For_Key() &&
				Input::Get_Primary_Key_For_Function(function) == before);
			DirectInput::Set_Last_Key_Pressed(DIK_SPACE); // what Read() publishes on Cross
			Click();
			Check("cross_reaches_waiting_row", !row->As_InputCtrlClass()->Is_Waiting_For_Key() &&
				DialogMgrClass::Get_Capture() == NULL);
			// Cross already jumps, so the original asks before it moves.
			DialogBaseClass *prompt = NULL;
			Wait([&] { prompt = DialogMgrClass::Get_Active_Dialog(); return prompt && prompt != dialog; });
			DialogControlClass *no = prompt && prompt != dialog ? prompt->Get_Dlg_Item(IDNO) : NULL;
			Check("used_button_prompts", no != NULL);
			if (no) { Steer(Center(no)); Click(); }
			Check("declined_prompt_keeps_binding", Settle(IDD_MENU_CONTROLS) &&
				Input::Get_Primary_Key_For_Function(function) == before);
			A31_Interactive_Configure_Vita_Controls();
		}
		if (open) dialog->End_Dialog();
		Settle(IDD_MENU_MAIN);
	}

	void Slider_And_Tabs()
	{
		SettingsDialogProbe *dialog = new SettingsDialogProbe;
		dialog->Start_Dialog();
		Wait([&] { return DialogMgrClass::Get_Active_Dialog() == dialog; });
		TabCtrlClass *tabs = static_cast<TabCtrlClass *>(dialog->Get_Dlg_Item(IDC_TABCTRL));
		ChildDialogClass *audio = dialog->Find_Tab(IDD_CONFIG_AUDIO);
		SliderCtrlClass *slider = audio ? static_cast<SliderCtrlClass *>(
			audio->Get_Dlg_Item(IDC_SOUND_EFFECTS_SLIDER)) : NULL;
		bool reached = false;
		for (int tab = 0; tabs && slider && tab < tabs->Get_Tab_Count() && !reached; ++tab) {
			tabs->Set_Curr_Tab(tab);
			Frame();
			reached = audio->Is_Visible();
		}
		if (!reached) { Check("audio_tab", false); }
		else {
			const RectClass rect = slider->Get_Window_Rect();
			slider->Set_Pos(0);
			Steer(Vector2(rect.Left + rect.Width() * 0.25F, rect.Center().Y));
			Frame(128, 128, true);
			const int pressed = slider->Get_Pos();
			Steer(Vector2(rect.Left + rect.Width() * 0.75F, rect.Center().Y), true);
			const int dragged = slider->Get_Pos();
			Frame();
			printf("a31.menu_pointer slider=%d/%d\n", pressed, dragged);
			Check("cross_drags_slider", dragged > pressed + 20);
		}
		dialog->End_Dialog();
		REF_PTR_RELEASE(dialog);
		Settle(IDD_MENU_MAIN);
	}
};

bool Validate_Menu_Pointer()
{
	ConsoleBox.Set_Exclusive(false);
	A4_Frontend_Reset_Trace();
	A4_Frontend_Begin_Menu_Loop();
	RenegadeDialogMgrClass::Initialize();
	MenuGameModeClass2 menu_mode;
	GameModeManager::Add(&menu_mode);
	RenegadeDialogMgrClass::Goto_Location(RenegadeDialogMgrClass::LOC_MAIN_MENU);
	Input::Menu_Enable(true);
	MenuPointerProbe probe;
	for (int fps : {60, 30}) {
		probe.seconds = 1.0F / fps;
		probe.Check("main_menu", probe.Settle(IDD_MENU_MAIN));
		if (!probe.passed) break;
		probe.Movement();
		probe.Main_Menu();
		probe.Confirmation();
		probe.Slider_And_Tabs();
		probe.Key_Bindings();
	}
	A31_Host_Set_Menu_Pad(false, 128, 128, false, 0, 0.0F);
	Input::Menu_Enable(false);
	menu_mode.Deactivate();
	GameModeManager::Safely_Deactivate();
	GameModeManager::Remove(&menu_mode);
	RenegadeDialogMgrClass::Shutdown();
	A4_Frontend_End_Menu_Loop();
	ConsoleBox.Set_Exclusive(true);
	return probe.passed;
}
