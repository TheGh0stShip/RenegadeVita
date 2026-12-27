// The grid of moving objects: every lookup returns what the walk over all the
// cells returned, in the same order, and opens only the cells which hold something.
#include "gridcull.h"
#include "chunkio.h"
#include "ramfile.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <vector>

int g_grid_leaf_calls = 0;		// counted in the copy of gridcull.cpp the test builds
int g_grid_box_tests = 0;		// and there the full tests of an oriented box

class Thing : public CullableClass
{
};

class Grid : public TypedGridCullSystemClass<Thing>
{
public:
	typedef std::vector<CullableClass *> List;

	template <class SHAPE> List Lookup(const SHAPE &shape)
	{
		Reset_Collection();
		g_grid_leaf_calls = g_grid_box_tests = 0;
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

int main(void)
{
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
