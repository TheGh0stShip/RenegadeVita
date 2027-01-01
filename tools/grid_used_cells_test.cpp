// The grid of moving objects: every lookup returns what the walk over all the
// cells returned, in the same order, and opens only the cells which hold something.
#include "gridcull.h"
#include "colmathinlines.h"
#include "chunkio.h"
#include "ramfile.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <vector>

int g_grid_leaf_calls = 0;		// counted in the copy of gridcull.cpp the test builds
int g_grid_box_tests = 0;		// and there the full tests of an oriented box
int g_grid_aa_tests = 0;

class Thing : public CullableClass
{
public:
	Thing *Get_Vis_Object_ID() { return this; }
};

class Grid : public TypedGridCullSystemClass<Thing>
{
public:
	typedef std::vector<CullableClass *> List;

	template <class SHAPE> List Lookup(const SHAPE &shape)
	{
		Reset_Collection();
		g_grid_leaf_calls = g_grid_box_tests = g_grid_aa_tests = 0;
		Collect_Objects(shape);
		return Collected();
	}

	// The original walk: each cell of the volume, x first, then the big ones.
	template <class SHAPE> List Walk(const SHAPE &shape,int *used,int *all)
	{
		VolumeStruct vol;
		Volume(shape,&vol);
		Reset_Collection();
		*used = *all = 0;
		if (!vol.Is_Empty()) {
			for (int k=vol.Min[2]; k<vol.Max[2]; k++) {
				for (int j=vol.Min[1]; j<vol.Max[1]; j++) {
					for (int i=vol.Min[0]; i<vol.Max[0]; i++) {
						CullableClass *head = Cells[map_indices_to_address(i,j,k)];
						All_In_List(shape,head);
						*used += (head != NULL);
						(*all)++;
					}
				}
			}
		}
		All_In_List(shape,NoGridList);
		return Collected();
	}

	int Cell_Count(void) { return total_cell_count(); }

#ifdef GRID_TEST_MIRRORS
	// Independent of the query volume, the occupancy bits and the box mirror.
	template<class Shape> List Exhaustive(const Shape &shape)
	{
		Reset_Collection();
		for (int i=0; i<Cell_Count(); ++i) All_In_List(shape,Cells[i]);
		All_In_List(shape,NoGridList);
		return Collected();
	}

	bool In_Cell(Thing *obj)
	{
		auto *link = static_cast<GridLinkClass *>(obj->Get_Cull_Link());
		return link && link->GridAddress != UNGRIDDED_ADDRESS;
	}

	// The real engine may refresh an object's ID on demand. Reject a
	// shortcut that tests the camera before asking for visibility.
	using PhysClass = Thing;
	struct VisTableClass {
		List requests;
		bool Get_Bit(Thing *object) {
			requests.push_back(object);
			return requests.size() % 3 != 0;
		}
	};

	void Original_Leaf(const FrustumClass &frustum,VisTableClass &pvs,int address)
#include "leaf-original.inc"
	void Current_Leaf(const FrustumClass &frustum,VisTableClass &pvs,int address)
#include "leaf-current.inc"

	bool Same_Visible_Objects(const FrustumClass &frustum)
	{
		VisTableClass before,after;
		Reset_Collection();
		for (int i=0; i<Cell_Count(); ++i) Original_Leaf(frustum,before,i);
		const List expected = Collected();
		Reset_Collection();
		for (int i=0; i<Cell_Count(); ++i) Current_Leaf(frustum,after,i);
		return Collected() == expected && after.requests == before.requests;
	}
#endif

private:
	static bool Touches(const Vector3 &point,const AABoxClass &box) { return box.Contains(point); }
	template <class SHAPE> static bool Touches(const SHAPE &shape,const AABoxClass &box)
	{
		return CollisionMath::Overlap_Test(shape,box) != CollisionMath::OUTSIDE;
	}

	template <class SHAPE> void All_In_List(const SHAPE &shape,CullableClass *head)
	{
		for (GridListIterator it(head); !it.Is_Done(); it.Next()) {
			if (Touches(shape,it.Peek_Obj()->Get_Cull_Box())) {
				Add_To_Collection(it.Peek_Obj());
			}
		}
	}

	void Volume(const Vector3 &point,VolumeStruct *vol) { init_volume(point,point,vol); }
	template <class SHAPE> void Volume(const SHAPE &shape,VolumeStruct *vol) { init_volume(shape,vol); }

	List Collected(void)
	{
		List list;
		for (Thing *obj=Get_First_Collected_Object(); obj != NULL; obj=Get_Next_Collected_Object(obj)) {
			list.push_back(obj);
		}
		return list;
	}
};

static std::mt19937 g_random(45);

static float Between(float low,float high)
{
	return low + (high - low) * (float)(g_random() % 100001) / 100000.0f;
}

static void Require(bool ok,const char *what)
{
	if (!ok) {
		printf("FAIL %s\n",what);
		fflush(stdout);
		exit(1);
	}
}

static long long g_used = 0, g_all = 0, g_hits = 0, g_box_tests = 0, g_box_lookups = 0;

template <class SHAPE> static void Compare(Grid &grid,const SHAPE &shape)
{
	int used = 0, all = 0;
	const Grid::List expected = grid.Walk(shape,&used,&all);
	const Grid::List found = grid.Lookup(shape);
	Require(found == expected,"same objects in the same order");
	Require(g_grid_leaf_calls == used + 1,"only cells which hold something are opened");
	g_used += used;
	g_all += all;
	g_hits += (long long)found.size();
}

static Vector3 Somewhere(void)
{
	return Vector3(Between(-230,230),Between(-170,170),Between(-40,60));	// also outside
}

static Vector3 Whole(const Vector3 &v)
{
	return Vector3(floorf(v.X),floorf(v.Y),floorf(v.Z));
}

static void Look_Around(Grid &grid,int rounds)
{
	for (int round=0; round<rounds; round++) {
		Compare(grid,Somewhere());
		Compare(grid,AABoxClass(Somewhere(),Vector3(Between(0,60),Between(0,60),Between(0,20))));
		Matrix3D turn(true);
		turn.Rotate_Z(Between(-3,3));
		turn.Rotate_X(Between(-1,1));
		g_grid_box_tests = 0;
		Compare(grid,OBBoxClass(Somewhere(),Vector3(Between(0,40),Between(0,40),Between(0,10)),Matrix3(turn)));
		g_box_tests += g_grid_box_tests;
		g_box_lookups++;
		// a zone along the axes, whose sides meet the sides of objects exactly
		const float turned = (g_random() % 2) ? 1.0f : 0.0f;
		const Matrix3 square(turned,turned - 1.0f,0, 1.0f - turned,turned,0, 0,0,1);
		Compare(grid,OBBoxClass(Whole(Somewhere()),Whole(Vector3(Between(0,40),Between(0,40),Between(0,10))),square));
		Matrix3D camera(true);
		camera.Set_Translation(Somewhere());
		camera.Rotate_X(Between(0,3));
		camera.Rotate_Y(Between(-3,3));
		FrustumClass frustum;
		frustum.Init(camera,Vector2(-0.6f,-0.4f),Vector2(0.6f,0.4f),-0.2f,-Between(20,150));
		Compare(grid,frustum);
#ifdef GRID_TEST_MIRRORS
		if (round == 0) Require(grid.Same_Visible_Objects(frustum),"PVS lookup and result order");
#endif
	}
}

static AABoxClass Some_Box(void)
{
	const float size = (g_random() % 12 == 0) ? Between(15,40) : Between(0,3);	// some do not fit a cell
	AABoxClass box(Somewhere(),Vector3(size,size,size));
	switch (g_random() % 8) {
		case 0: case 1: case 2:
			box.Center = Whole(box.Center);
			box.Extent = Whole(box.Extent);		// also flat ones
			break;
		case 3:
			if (g_random() % 4 == 0) {
				const float broken[3] = { INFINITY, -INFINITY, NAN };
				box.Center[g_random() % 3] = broken[g_random() % 3];
				box.Extent.Set(60,60,60);		// never in a cell, but beside most lookups
			}
			break;
	}
	return box;
}

#ifdef GRID_TEST_MIRRORS
extern bool fail_list, fail_rows;
extern bool Check_List(CullableClass *, unsigned live, unsigned capacity);

static void Check_Growing_Objects()
{
	Grid grid;
	grid.Set_Termination_Count(4096);
	grid.Re_Partition(Vector3(-80,-80,-80),Vector3(80,80,80),5);
	const AABoxClass home(Vector3(2,2,2),Vector3(.25f,.25f,.25f));
	Thing *items[40];
	for (Thing *&item : items) {
		item = new Thing;
		item->Set_Cull_Box(home);
		grid.Add_Object(item);
	}
	auto check = [&](const auto &query,size_t count) {
		const auto expected = grid.Exhaustive(query);
		Require(expected.size() == count,"independent count in expanded cells");
		Require(grid.Lookup(query) == expected,"all grown objects in original link order");
	};
	for (int axis=0; axis<3; ++axis) {
		AABoxClass large = home;
		large.Extent[axis] = 58;
		// Change order and update some objects without re-linking on load.
		for (int i : {8,1,14,7}) {
			items[i]->Set_Cull_Box(large,i == 14);
			items[i]->Set_Cull_Box(large,i == 1);
			Require(grid.In_Cell(items[i]),"growth preserves the visibility owner");
		}
		for (float sign : {-1.f,1.f}) {
			Vector3 point = home.Center;
			point[axis] += sign * 55;
			check(point,4);
			check(AABoxClass(point,home.Extent),4);
			check(OBBoxClass(point,home.Extent,Matrix3(true)),4);
			Matrix3D camera(true);
			camera.Set_Translation(point + Vector3(0,0,3));
			FrustumClass frustum;
			frustum.Init(camera,Vector2(-.12f,-.12f),Vector2(.12f,.12f),-.25f,-6.f);
			check(frustum,4);
			Require(grid.Same_Visible_Objects(frustum),"grown visibility lookup order");
		}
		for (int i : {14,7,1,8}) items[i]->Set_Cull_Box(home,i == 7);
		Vector3 far = home.Center;
		far[axis] += 55;
		check(far,0);
		check(home,40);
	}
	AABoxClass extended(home.Center,Vector3(64,1,1));
	for (Thing *item : items) item->Set_Cull_Box(extended);
	const Vector3 far(57,2,2);
	check(far,40);
	for (int i : {0,39,22}) {
		grid.Remove_Object(items[i]);
		items[i]->Release_Ref();
		items[i] = NULL;
	}
	check(far,37);
	items[1]->Set_Cull_Box(AABoxClass(Vector3(45,2,2),extended.Extent));
	Require(!grid.In_Cell(items[1]),"movement reclassifies a large object");
	check(far,37);
	grid.Re_Partition(Vector3(-100,-100,-100),Vector3(100,100,100),7);
	check(far,37);
	for (Thing *item : items) if (item) {
		grid.Remove_Object(item);
		item->Release_Ref();
	}
	check(far,0);
	printf("PASS growing grid\n");
}

static void Check_Dense_Lists()
{
	Grid grid;
	grid.Re_Partition(Vector3(-80,-80,-80),Vector3(80,80,80),10);
	std::vector<Thing *> objects;
	const AABoxClass home(Vector3(2,2,2),Vector3(.25f,.25f,.25f));
	const AABoxClass away(Vector3(3,2,2),home.Extent);
	auto grow = [&](size_t n) {
		while (objects.size() < n) {
			auto item = new Thing;
			item->Set_Cull_Box(home);
			objects.push_back(item);
			grid.Add_Object(item);
		}
	};
	auto remove = [&](Thing *item) {
		grid.Remove_Object(item);
		item->Release_Ref();
	};
	auto trim = [&](size_t n) {
		while (objects.size() > n) {
			remove(objects.back());
			objects.pop_back();
		}
	};
	auto check = [&](unsigned capacity) {
		Require(Check_List(objects.back(),objects.size(),capacity),"bounded storage and reverse indices");
		Matrix3D camera(true);
		camera.Set_Translation(Vector3(2,2,5));
		FrustumClass frustum;
		frustum.Init(camera,Vector2(-.12f,-.12f),Vector2(.12f,.12f),-.25f,-10.0f);
		Compare(grid,frustum);
		Require(grid.Same_Visible_Objects(frustum),"dense PVS lookup and result order");
		Compare(grid,home);
		Compare(grid,away);
		Compare(grid,home.Center);
		Compare(grid,OBBoxClass(Vector3(2.5f,2,2),home.Extent,Matrix3(true)));
	};

	// Both failures during promotion, followed by a retry from the plain head.
	grow(31);
	check(0);
	fail_list = true;
	grow(32);
	check(0);
	trim(31);
	fail_list = false;
	fail_rows = true;
	grow(32);
	check(0);
	trim(31);
	fail_rows = false;
	grow(32);
	check(64);
	Require(grid.Lookup(away).empty() && g_grid_leaf_calls > 1 && g_grid_aa_tests == 0,
		"a gap rejects the occupied list before visiting its rows");
	Require(grid.Lookup(home).size() == objects.size() && g_grid_aa_tests == 32,
		"possible overlaps retain the exact original walk");
	for (int axis=0; axis<3; ++axis) {
		for (int sign : {-1,1}) {
			AABoxClass touching = home;
			touching.Center[axis] += sign * .5f;
			Compare(grid,touching);
			Require(g_grid_aa_tests == 32,"touching faces must visit the rows");
			touching.Center[axis] = std::nextafter(touching.Center[axis],sign * INFINITY);
			Compare(grid,touching);
			Require(g_grid_aa_tests == 0,"one representable step beyond contact");
		}
	}

	// Widen, then tighten after repeated moves and restores in the same cell.
	for (unsigned i=0; i<260; ++i) {
		AABoxClass moved = home;
		moved.Center[i%3] += (i%2 ? 1.f : -1.f);
		moved.Extent[(i+1)%3] = 1.5f;
		Thing *item = objects[i%objects.size()];
		item->Set_Cull_Box(moved,i%2 != 0);
		AABoxClass query = moved;
		query.Center[(i+1)%3] += 1.75f;
		Compare(grid,query);
		Require(grid.Lookup(query).size() == 1,"new center and reach must participate immediately");
		item->Set_Cull_Box(home,i%2 == 0);
		Compare(grid,query);
	}
	// A restored non-finite coordinate must fall back to the scalar test.
	AABoxClass uncertain = home;
	uncertain.Center.X = NAN;
	objects[2]->Set_Cull_Box(uncertain,true);
	Compare(grid,away);
	Require(g_grid_aa_tests == 32,"uncertain bounds require a full walk");
	for (int i=0; i<70; ++i) objects[2]->Set_Cull_Box(home,true);
	Compare(grid,away);
	Require(g_grid_aa_tests == 0,"finite bounds recover after a refresh");
	grow(33);
	objects.back()->Set_Cull_Box(away);
	Compare(grid,away);
	trim(32);
	Compare(grid,away);
	Require(g_grid_aa_tests == 0,"removal tightens the list");

	// One ordinary update and one restored box that bypasses Update_Culling.
	objects[0]->Set_Cull_Box(away);
	objects[15]->Set_Cull_Box(away,true);
	check(64);
	Require(grid.Lookup(away).size() == 2,"restored and moving boxes are both visible");
	objects[0]->Set_Cull_Box(home);
	objects[15]->Set_Cull_Box(home,true);
	check(64);

	fail_rows = true;
	grow(65);
	check(0);
	fail_rows = false;
	trim(31);
	grow(65);
	check(128);
	fail_rows = true;
	trim(32);
	check(0);
	fail_rows = false;
	trim(31);
	grow(4096);
	check(4096);
	// Remove the oldest entries first. Trimming only the high end cannot reclaim these.
	for (int i=0; i<4080; ++i) {
		remove(objects[i]);
		// Half full triggers compaction before the first quarter-full shrink.
		if (i == 2048) {
			Require(Check_List(objects.back(),2047,4096),"bounded storage before shrink");
			Compare(grid,home);
		}
	}
	objects.erase(objects.begin(),objects.begin()+4080);
	check(64);
	trim(15);
	check(0);
	grow(4097);
	check(0);
	trim(31);
	grow(96);
	check(128);

	// Exercise holes, another dense cell, the overflow list and a repartition.
	for (int i=0; i<96; ++i) {
		if (i%3 == 0) objects[i]->Set_Cull_Box(AABoxClass(Vector3(45,2,2),home.Extent));
		// Update_Culling tests the center address before it checks the size.
		if (i%3 == 1) objects[i]->Set_Cull_Box(AABoxClass(Vector3(-45,2,2),Vector3(30,30,30)));
	}
	Require(Check_List(objects[93],32,64) && Check_List(objects[94],32,64),"second and overflow lists");
	for (int i=1; i<96; i+=3) objects[i]->Set_Cull_Box(AABoxClass(away.Center,Vector3(31,31,31)));
	Compare(grid,AABoxClass(home.Center,Vector3(60,60,60)));
	Look_Around(grid,32);
	grid.Re_Partition(Vector3(-90,-90,-90),Vector3(90,90,90),12);
	Look_Around(grid,32);
	// Load replacement dimensions while all three lists are populated.
	char bytes[4096];
	RAMFileClass file(bytes,sizeof(bytes));
	Grid saved;
	saved.Re_Partition(Vector3(-80,-80,-80),Vector3(80,80,80),10);
	file.Open(FileClass::WRITE);
	ChunkSaveClass writer(&file);
	saved.Save(writer);
	file.Close();
	file.Open(FileClass::READ);
	ChunkLoadClass reader(&file);
	grid.Load(reader);
	file.Close();
	Require(grid.Cell_Count() == saved.Cell_Count(),"restored dense grid dimensions");
	Compare(grid,AABoxClass(home.Center,Vector3(60,60,60)));
	Look_Around(grid,32);
	for (Thing *item : objects) item->Set_Cull_Box(home);
	Compare(grid,home);
	trim(0);
	Require(grid.Get_Object_Count() == 0,"dense grid empty after teardown");
	printf("PASS dense grid\n");
}
#endif

int main(void)
{
#ifdef GRID_TEST_MIRRORS
	Check_Growing_Objects();
	Check_Dense_Lists();
	g_random.seed(45);
#endif
	Grid grid;
	Look_Around(grid,20);			// nothing in it

	grid.Set_Termination_Count(16384);
	grid.Re_Partition(Vector3(-200,-150,-20),Vector3(200,150,40),15);
	Look_Around(grid,20);

	std::vector<Thing *> things;
	for (int index=0; index<160; index++) {
		Thing *thing = new Thing;
		thing->Set_Cull_Box(Some_Box());
		grid.Add_Object(thing);
		things.push_back(thing);
	}

	std::vector<bool> inside(things.size(),true);
	for (int step=0; step<600; step++) {
		for (int change=0; change<20; change++) {
			const size_t index = g_random() % things.size();
			Thing *thing = things[index];
			if (g_random() % 5 == 0) {
				if (inside[index]) {
					grid.Remove_Object(thing);
				} else {
					grid.Add_Object(thing);
				}
				inside[index] = !inside[index];
			} else if (g_random() % 3 == 0) {
				// several in one cell
				AABoxClass box = things[g_random() % things.size()]->Get_Cull_Box();
				thing->Set_Cull_Box(box);
			} else {
				thing->Set_Cull_Box(Some_Box());
			}
		}
		Look_Around(grid,2);

		if (step % 97 == 96) {
			const float edge = Between(60,300);
			// small cells: more than 32 in a row, so that rows cross the words of the bits
			const float cell = (step / 97) % 2 ? 10.0f : 3.0f;
			grid.Set_Min_Cell_Size(Vector3(cell,cell,cell));
			grid.Re_Partition(Vector3(-edge,-edge,-20),Vector3(edge,edge,Between(0,60)),Between(5,20));
			Look_Around(grid,5);
		}
		if (step % 151 == 150) {
			// the cells of a saved level, over the ones in use
			static char memory[4096];
			RAMFileClass file(memory,sizeof(memory));
			Grid other;
			other.Re_Partition(Vector3(-210,-90,-20),Vector3(210,190,50),12);
			file.Open(FileClass::WRITE);
			ChunkSaveClass csave(&file);
			other.Save(csave);
			file.Close();
			file.Open(FileClass::READ);
			ChunkLoadClass cload(&file);
			grid.Load(cload);
			file.Close();
			Require(grid.Cell_Count() == other.Cell_Count(),"the grid was loaded");
			Look_Around(grid,5);
		}
	}

	// A sound listener's lookup in a level like the ones of the campaign.
	grid.Set_Min_Cell_Size(Vector3(10,10,10));
	grid.Re_Partition(Vector3(-200,-150,-20),Vector3(200,150,40),50);
	g_used = g_all = g_box_tests = g_box_lookups = 0;
	const long long hits = g_hits;
	Look_Around(grid,200);
	Require(g_hits > hits + 100,"something is found");
	Require(g_all > 8 * g_used,"most cells are empty");
	Require(g_box_tests < 20 * g_box_lookups,"a gap along the axes of the world needs no full test");
	printf("PASS cells=%lld with objects=%lld found=%lld full box tests=%lld in %lld lookups\n",
		g_all,g_used,g_hits - hits,g_box_tests,g_box_lookups);

	for (size_t index=0; index<things.size(); index++) {
		if (inside[index]) {
			grid.Remove_Object(things[index]);
		}
		things[index]->Release_Ref();
	}
	Look_Around(grid,5);
	Require(grid.Get_Object_Count() == 0,"empty again");
	return 0;
}
