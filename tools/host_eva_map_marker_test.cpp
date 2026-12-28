// Record just the UI effects of the original map tab's initialization and
// hover callbacks. The test includes those methods directly from staging.
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <vector>

using uint32 = uint32_t;
using WCHAR = wchar_t;
static_assert(sizeof(WCHAR) == 2 && sizeof(int) == 4 && sizeof(void *) == 8);
struct Vector3 {
	int x, y, z;
	Vector3(int x = 0, int y = 0, int z = 0) : x(x), y(y), z(z) {}
	bool operator==(const Vector3 &v) const { return x == v.x && y == v.y && z == v.z; }
};
struct Target {
	Vector3 position;
	void Get_Position(Vector3 *out) { *out = position; }
};
struct RectClass { RectClass(int, int, int, int) {} };
struct StringClass { bool Is_Empty() const { return true; } };
struct WideStringClass {
	const WCHAR *text;
	WideStringClass(const WCHAR *value = nullptr) : text(value) {}
	void Format(const WCHAR *, const WCHAR *value) { text = value; }
	operator const WCHAR *() const { return text; }
};

enum { IDD_ENCYCLOPEDIA_MAP_TAB, IDC_MAP_TITLE, IDC_MAP_CTRL, IDC_OBJECT_DESC_LIST, IDC_IMAGE };
const WCHAR *const IDS_MENU_NAME_HAVOC = L"player";
const WCHAR *const IDS_MENU_HAVOC = L"marker";
const WCHAR *const IDS_MENU_NAME_FORMAT = L"name";
const WCHAR *const IDS_MENU_PRIORITY_FORMAT = L"priority";
const WCHAR *const IDS_MENU_STATUS_FORMAT = L"status";
#define TRANSLATE(value) (value)
#define VRGB_TO_INT32(value) (value)

struct Objective {
	int ID;
	const WCHAR *ShortDescriptionID;
	const char *HUDPogTextureName;
	int Status = 0, LongDescriptionID = 0;
	Vector3 Position;
	struct {
		Target *target = nullptr;
		Target *Get_Ptr() { return target; }
	} Object;
	Vector3 Get_Position();
	int Type_To_Color() const { return 0; }
	const WCHAR *Type_To_Name() const { return L"type"; }
	const WCHAR *Status_To_Name() const { return L"status"; }
};
namespace ObjectiveManager {
constexpr int STATUS_IS_PENDING = 0;
std::vector<Objective *> items;
int Get_Objective_Count() { return static_cast<int>(items.size()); }
Objective *Get_Objective(int i) { return items.at(i); }
}
struct Star { void Get_Position(Vector3 *) {} } star;
Star *COMBAT_STAR = &star;
namespace MapMgrClass {
bool visible;
bool Is_Player_Marker_Visible() { return visible; }
constexpr int CLOUD_WIDTH = 1, CLOUD_HEIGHT = 1;
const WCHAR *Get_Map_Title() { return L"title"; }
int Get_Map_Center() { return 0; }
int Get_Map_Scale() { return 1; }
bool Is_Cell_Visible(int, int) { return true; }
void Get_Map_Texture_Filename(StringClass &) {}
}
struct MapMarkerClass {
	uint32 data = 0;
	void Set_Name(const WCHAR *) {}
	Vector3 position;
	void Set_Position(const Vector3 &value) { position = value; }
	void Set_Rect(const RectClass &) {}
	void Set_Color(int) {}
	void Set_User_Data(uint32 value) { data = value; }
	uint32 Get_User_Data() const { return data; }
};
struct MapCtrlClass {
	struct {
		std::vector<MapMarkerClass> entries;
		bool fail_next = false;
		bool Add(const MapMarkerClass &m) {
			if (fail_next) { fail_next = false; return false; }
			entries.push_back(m);
			return true;
		}
		int Count() const { return static_cast<int>(entries.size()); }
		MapMarkerClass &operator[](int i) { return entries.at(i); }
	} MarkerList;
	int centered = -1;
	void Center_View_About_Marker(int i) { centered = i; }
	int Add_Marker(const WCHAR *, const Vector3 &, const RectClass &, int = -1);
	int Get_Marker_Count() const { return MarkerList.Count(); }
	uint32 Get_Marker_Data(int);
	void Set_Marker_Data(int, uint32);
	void Set_Map_Texture(StringClass &) {}
	void Set_Marker_Texture(const char *) {}
	void Set_Map_Center(int) {}
	void Set_Map_Scale(int) {}
	void Initialize_Cloud(int, int) {}
	void Set_Cloud_Cell(int, int, bool) {}
};
struct ListCtrlClass {
	std::vector<const WCHAR *> rows;
	void Add_Column(const WCHAR *, float, Vector3) {}
	void Delete_All_Entries() { rows.clear(); }
	void Insert_Entry(int index, const WCHAR *text) {
		assert(index == static_cast<int>(rows.size()));
		rows.push_back(text);
	}
	void Set_Entry_Color(int, int, int) {}
};
struct ImageCtrlClass {
	const char *texture = nullptr;
	void Set_Texture(const char *name) { texture = name; }
};
struct TDBObjClass { const WCHAR *Get_String() { return L"details"; } };
namespace TranslateDBClass { TDBObjClass *Find_Object(int) { return nullptr; } }
struct ChildDialogClass {
	MapCtrlClass map;
	ListCtrlClass list;
	ImageCtrlClass image;
	explicit ChildDialogClass(int) {}
	void *Get_Dlg_Item(int id) {
		if (id == IDC_MAP_CTRL) return &map;
		if (id == IDC_IMAGE) return &image;
		assert(id == IDC_OBJECT_DESC_LIST);
		return &list;
	}
	void Set_Dlg_Item_Text(int, const WCHAR *) {}
	void On_Init_Dialog() {}
};

#include "eva_callbacks.inc"

struct TestMap : EvaMapTabClass {
	using EvaMapTabClass::On_Init_Dialog;
	void Hover(int i) { On_MapCtrl_Marker_Hilighted(&map, IDC_MAP_CTRL, i); }
	void Expect_Objective(int i, const Objective &expected) {
		Hover(i);
		assert(list.rows.size() == 4 && list.rows[0] == expected.ShortDescriptionID);
		assert(image.texture == expected.HUDPogTextureName);
	}
};

int main()
{
	Objective zero{0, L"zero", "zero"};
	Objective high{INT32_MIN, L"high", "high"};
	Objective hidden{9, L"hidden", "hidden", 3};
	auto *removed = new Objective{-1, L"removed", "removed"};
	ObjectiveManager::items = {nullptr, &hidden, &zero, removed, &high};
	TestMap tab;
	tab.On_Init_Dialog();
	assert(tab.map.centered == -1 && tab.map.Get_Marker_Count() == 3);
	tab.Expect_Objective(0, zero);
	tab.Expect_Objective(1, *removed);
	ObjectiveManager::items = {&high, nullptr, &zero};
	delete removed;
	tab.Expect_Objective(0, zero);
	tab.Expect_Objective(2, high);
	for (int index : {1, -1, 3}) {
		tab.Hover(index);
		assert(tab.list.rows.empty() && !tab.image.texture);
	}
	MapMgrClass::visible = true;
	tab.map = {};
	tab.On_Init_Dialog();
	assert(tab.map.centered == 0 && tab.map.Get_Marker_Count() == 3);
	tab.Expect_Objective(2, zero);
	tab.Hover(0);
	assert(tab.list.rows.size() == 1 && tab.list.rows[0] == IDS_MENU_NAME_HAVOC && !tab.image.texture);
	tab.map = {};
	tab.map.MarkerList.fail_next = true;
	tab.On_Init_Dialog();
	assert(tab.map.centered == -1 && tab.map.Get_Marker_Count() == 2);
	tab.Expect_Objective(0, high);
	COMBAT_STAR = nullptr;
	tab.map = {};
	tab.map.MarkerList.fail_next = true;
	tab.On_Init_Dialog();
	assert(tab.map.centered == -1 && tab.map.Get_Marker_Count() == 1);
	tab.Expect_Objective(0, zero);
	Objective fixed{203, L"fixed", "fixed"}, attached{1004, L"attached", "attached"};
	fixed.Position = Vector3(16, 25, 4);
	Target live{Vector3(-17, 32, 8)};
	attached.Object.target = &live;
	ObjectiveManager::items = {&fixed, &hidden, &attached};
	for (int visit = 0; visit < 3; ++visit) {
		if (visit == 1) live.position = Vector3(34, -6, 2);
		if (visit == 2) attached.Object.target = nullptr;
		TestMap opened;
		opened.On_Init_Dialog();
		assert(opened.map.Get_Marker_Count() == 2);
		opened.Expect_Objective(0, fixed);
		opened.Expect_Objective(1, attached);
		assert(opened.map.MarkerList[0].position == fixed.Position);
		assert(opened.map.MarkerList[1].position == (visit == 2 ? attached.Position : live.position));
	}
	std::puts("EVA marker callbacks PASS");
}
