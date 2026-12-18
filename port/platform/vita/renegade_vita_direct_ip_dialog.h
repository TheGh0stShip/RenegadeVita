#ifndef RENEGADE_VITA_DIRECT_IP_DIALOG_H
#define RENEGADE_VITA_DIRECT_IP_DIALOG_H

class RenegadeVitaDirectIPDialog {
public:
	static bool DoDialog();
	static bool Open_Address(const wchar_t *address);
private:
	static bool Open_Server_Browser();
public:
	static bool Take_Cancel_Request();
	static void Finish_Connection();
};

#endif
