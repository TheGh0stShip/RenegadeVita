/*
**	Command & Conquer Renegade(tm)
**	Copyright 2025 Electronic Arts Inc.
**
**	This program is free software: you can redistribute it and/or modify
**	it under the terms of the GNU General Public License as published by
**	the Free Software Foundation, either version 3 of the License, or
**	(at your option) any later version.
**
**	This program is distributed in the hope that it will be useful,
**	but WITHOUT ANY WARRANTY; without even the implied warranty of
**	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
**	GNU General Public License for more details.
**
**	You should have received a copy of the GNU General Public License
**	along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

/***********************************************************************************************
 ***              C O N F I D E N T I A L  ---  W E S T W O O D  S T U D I O S               ***
 ***********************************************************************************************
 *                                                                                             *
 *                 Project Name : WWMath                                                       *
 *                                                                                             *
 *                     $Archive:: /Commando/Code/wwmath/gridcull.cpp                          $*
 *                                                                                             *
 *                       Author:: Greg Hjelstrom                                               *
 *                                                                                             *
 *                     $Modtime:: 4/27/00 7:00p                                               $*
 *                                                                                             *
 *                    $Revision:: 18                                                          $*
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 *   GridCullSystemClass::GridCullSystemClass -- Constructor                                   *
 *   GridCullSystemClass::~GridCullSystemClass -- Destructor                                   *
 *   GridCullSystemClass::Collect_Objects -- Collect all objects touching the given point      *
 *   GridCullSystemClass::Collect_Objects -- Collect all objects touching the given AABox      *
 *   GridCullSystemClass::Collect_Objects -- Collect all objects touching the given OBBox      *
 *   GridCullSystemClass::Collect_Objects -- Collect all objects touching the given Frustum    *
 *   GridCullSystemClass::Re_Partition -- re-compute grid parameters for the given volume      *
 *   GridCullSystemClass::Collect_And_Unlink_All -- collects all objects and removes them from *
 *   GridCullSystemClass::Update_Culling -- updates an objects position in the grid            *
 *   GridCullSystemClass::Load -- load function                                                *
 *   GridCullSystemClass::Save -- Save function                                                *
 *   GridCullSystemClass::Reset_Statistics -- reset debugging stats                            *
 *   GridCullSystemClass::Get_Statistics -- returns reference to the statistics structure      *
 *   GridCullSystemClass::Add_Object_Internal -- links an object into the system               *
 *   GridCullSystemClass::Remove_Object_Internal -- unlinks an object from the system          *
 *   GridCullSystemClass::link_object -- figures out which cell the object is in and links it  *
 *   GridCullSystemClass::unlink_object -- unlinks the object from the cell it is in           *
 *   GridCullSystemClass::link_object_to_list -- grid list link function                       *
 *   GridCullSystemClass::unlink_object_from_list -- grid list unlink function                 *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */


#include "gridcull.h"
#include "chunkio.h"
#include "iostruct.h"
#include "colmath.h"
#include "colmathinlines.h"
#include <new>
#include <cfloat>

// Short lists stay on the original links. Crowded cells keep an optional
// copy of the boxes in insertion order. Walk backwards to preserve the exact
// linked-list order, including equal-distance ties and collection prepends.
// Links own membership. No object references or cache state are serialized.
struct GridBoxList
{
	using Entry = GridListIterator::BoxRow;
	enum { Threshold = 32, MaxEntries = 4096 };
	Entry *Rows;
	unsigned Used, Live, Capacity;

	// One conservative bound over the current rows. Expanding on motion
	// keeps a moving object immediately visible. A removal, a repack or
	// a batch of updates makes the next query tighten the bound again.
	Vector3 Low, High, Reach;
	unsigned UpdatesUntilRefresh = 0;
	bool Bounded = false;

	void Include(const AABoxClass &box)
	{
		if (!box.Center.Is_Valid() || !box.Extent.Is_Valid()) {
			Bounded = false;
			return;
		}
		Low.Update_Min(box.Center);
		High.Update_Max(box.Center);
		Reach.Update_Max(box.Extent);
	}

	void Set_Box(unsigned i,const AABoxClass &box)
	{
		Rows[i].Box = box;
		if (!UpdatesUntilRefresh) return;
		--UpdatesUntilRefresh;
		if (UpdatesUntilRefresh && Bounded) Include(box);
	}

	void Refresh()
	{
		Low.Set(FLT_MAX,FLT_MAX,FLT_MAX);
		High.Set(-FLT_MAX,-FLT_MAX,-FLT_MAX);
		Reach.Set(0,0,0);
		Bounded = true;
		for (unsigned i=0; i<Used && Bounded; ++i) {
			if (Rows[i].Object) Include(Rows[i].Box);
		}
		UpdatesUntilRefresh = 64;  // bounds can only widen until the next refresh
	}

	bool Outside(const AABoxClass &box)
	{
		if (!UpdatesUntilRefresh) Refresh();
		if (!Bounded) return false;
		// Same extent sum and subtraction order as Overlap_Test. Even
		// the closest possible center must be too far for the largest
		// extent. A box which just touches must take the ordinary path.
		for (int a=0; a<3; ++a) {
			const float sum = box.Extent[a] + Reach[a];
			if (sum < Low[a] - box.Center[a] || sum < -(High[a] - box.Center[a])) return true;
		}
		return false;
	}

	GridBoxList() : Rows(NULL), Used(0), Live(0), Capacity(0) {}
	~GridBoxList() { delete[] Rows; }

	static GridLinkClass *Link(CullableClass *obj)
	{
		return static_cast<GridLinkClass *>(obj->Get_Cull_Link());
	}

	// Discarding the mirror never changes the authoritative links.
	static void Discard(GridBoxList *list, CullableClass *head, unsigned count)
	{
		for (CullableClass *p = head; p; p = Link(p)->Next) Link(p)->Boxes = NULL;
		if (head) Link(head)->BoxIndex = count;
		delete list;
	}

	// Rebuild from the actual links, never from stale entries. One pass
	// handles promotion, compaction, growth and shrinkage.
	static void Rebuild(GridBoxList *list, CullableClass *head, unsigned count, unsigned capacity)
	{
		if (capacity != list->Capacity) {
			Entry *rows = capacity <= MaxEntries ? new (std::nothrow) Entry[capacity] : NULL;
			if (!rows) {
				Discard(list, head, count);
				return;
			}
			delete[] list->Rows;
			list->Rows = rows;
			list->Capacity = capacity;
		}
		unsigned i = count;
		for (CullableClass *p = head; p; p = Link(p)->Next) {
			GridLinkClass *member = Link(p);
			member->Boxes = list;
			member->BoxIndex = --i;
			list->Rows[i].Object = p;
			list->Rows[i].Box = p->Get_Cull_Box();
		}
		WWASSERT(i == 0);
		list->Used = list->Live = count;
		list->UpdatesUntilRefresh = 0;
	}

	static void Insert(CullableClass *obj, GridLinkClass *link)
	{
		GridLinkClass *old = link->Next ? Link(link->Next) : NULL;
		GridBoxList *list = old ? old->Boxes : NULL;
		if (!list) {
			// On an unpacked list only the head stores the current length.
			link->BoxIndex = old ? old->BoxIndex + 1 : 1;
			if (link->BoxIndex != Threshold) return;
			list = new (std::nothrow) GridBoxList;
			if (!list) return;
			Rebuild(list, obj, Threshold, Threshold * 2);
			return;
		}
		if (list->Used == list->Capacity) {
			const bool grow = list->Live > list->Capacity * 3 / 4;
			Rebuild(list, obj, list->Live + 1, grow ? list->Capacity * 2 : list->Capacity);
			return;
		}
		link->Boxes = list;
		link->BoxIndex = list->Used++;
		++list->Live;
		list->Rows[link->BoxIndex].Object = obj;
		list->Set_Box(link->BoxIndex,obj->Get_Cull_Box());
	}

	static void Remove(GridLinkClass *link, CullableClass *old_head, CullableClass *head)
	{
		GridBoxList *list = link->Boxes;
		if (!list) {
			if (head) Link(head)->BoxIndex = Link(old_head)->BoxIndex - 1;
			return;
		}
		list->Rows[link->BoxIndex].Object = NULL;
		list->UpdatesUntilRefresh = 0;
		link->Boxes = NULL;
		--list->Live;
		while (list->Used && !list->Rows[list->Used - 1].Object) --list->Used;
		// Removing the oldest objects can leave holes at the start even
		// if nothing is inserted again. Keep at most two rows per live scan.
		if (list->Live < Threshold / 2) {
			Discard(list, head, list->Live);
		} else if (list->Capacity > Threshold * 2 && list->Live <= list->Capacity / 4) {
			Rebuild(list, head, list->Live, list->Capacity / 2);
		} else if (list->Used > list->Live * 2) {
			Rebuild(list, head, list->Live, list->Capacity);
		}
	}
};

const GridListIterator::BoxRow *GridListIterator::Peek_Box_Rows(CullableClass *head,unsigned &used)
{
	const GridBoxList *list = GridBoxList::Link(head)->Boxes;
	if (!list) return NULL;
	used = list->Used;
	return list->Rows;
}

void GridLinkClass::Restore_Cull_Box(const AABoxClass &box)
{
	if (Boxes) Boxes->Set_Box(BoxIndex,box);
	Track_Growth(*static_cast<GridCullSystemClass *>(Get_Culling_System()),box);
}

void GridLinkClass::Remove_Growing()
{
	if (!GrowingPrev) return;
	*GrowingPrev = GrowingNext;
	if (GrowingNext) GrowingNext->GrowingPrev = GrowingPrev;
	GrowingPrev = NULL;
	GrowingNext = NULL;
}

void GridLinkClass::Track_Growth(GridCullSystemClass &grid,const AABoxClass &box)
{
	if (GridAddress == GridCullSystemClass::UNGRIDDED_ADDRESS) return;
	if (!(box.Extent.X > grid.MaxObjExtent || box.Extent.Y > grid.MaxObjExtent ||
			box.Extent.Z > grid.MaxObjExtent)) {
		Remove_Growing();
		return;
	}
	if (GrowingPrev) return;
	GrowingPrev = &grid.Growing;
	GrowingNext = grid.Growing;
	if (GrowingNext) GrowingNext->GrowingPrev = &GrowingNext;
	grid.Growing = this;
}

static inline bool Grid_Overlap(const Vector3 &point,const AABoxClass &box)
{
	return box.Contains(point);
}

static inline bool Grid_Overlap(const FrustumClass &frustum,const AABoxClass &box)
{
	return !CollisionMath::Box_Outside_Frustum(frustum,box);
}

template<class Shape> static inline bool Grid_Overlap(const Shape &shape,const AABoxClass &box)
{
	return CollisionMath::Overlap_Test(shape,box) != CollisionMath::OUTSIDE;
}

// The ordinary volume assumes no object inside a cell reaches farther
// than MaxObjExtent. Use the original cell address even on a saved-link
// restore. The normal x/y/z walk and per-leaf tests still run exactly once.
template<class Shape>
void GridCullSystemClass::include_growing(const Shape &shape,VolumeStruct *volume)
{
	for (GridLinkClass *p = Growing; p; p = p->GrowingNext) {
		if (!Grid_Overlap(shape,p->Owner->Get_Cull_Box())) continue;
		const int row = p->GridAddress / CellCount[0];
		const int cell[3] = {p->GridAddress % CellCount[0],row % CellCount[1],row / CellCount[1]};
		for (int axis = 0; axis < 3; ++axis) {
			if (cell[axis] < volume->Min[axis]) volume->Min[axis] = cell[axis];
			if (cell[axis] >= volume->Max[axis]) volume->Max[axis] = cell[axis] + 1;
		}
	}
}

template void GridCullSystemClass::include_growing(const AABoxClass &,VolumeStruct *);
template void GridCullSystemClass::include_growing(const OBBoxClass &,VolumeStruct *);
template void GridCullSystemClass::include_growing(const FrustumClass &,VolumeStruct *);




/*
** Declare the pool for GridLinks
*/
DEFINE_AUTO_POOL(GridLinkClass,256);


/*
** Current version of the file format
*/
const uint32 GRID_CURRENT_VERSION = 0x00010000;


/*
** Chunk Id's used by the aabtree code to save itself into a file
*/
enum 
{
	GRID_CHUNK_VERSION					= 0x00000001,	// version wrapper, contains 32bit version #
	GRID_CHUNK_PARAMETERS				= 0x00000100,	// parameters for the grid cull system
};


/*
** IOGridParametersStruct
** Data structure for the contents of a node in the AAB-Tree
*/
struct IOGridParametersStruct
{
	IOVector3Struct	MinCellSize;	
	IOVector3Struct	Origin;
	IOVector3Struct	CellDim;
	uint32				CellCount[3];
	float32				MaxObjExtent;
};


/*************************************************************************
**
** Utility functions for walking the object list in an AABTree Node
**
*************************************************************************/
static inline CullableClass * get_next_object(CullableClass * obj)
{
	return ((GridLinkClass *)obj->Get_Cull_Link())->Next;
}

/*************************************************************************
**
** GridLinkClass Implementation
**
*************************************************************************/
GridLinkClass::GridLinkClass(GridCullSystemClass * system) :
	CullLinkClass(system),
	GridAddress(-1),
	Prev(NULL),
	Next(NULL)
{
}

GridLinkClass::~GridLinkClass(void)
{
}





/*************************************************************************
**
** GridCullSystemClass Implementation
**
*************************************************************************/


/***********************************************************************************************
 * GridCullSystemClass::GridCullSystemClass -- Constructor                                     *
 *                                                                                             *
 * INPUT:                                                                                      *
 *                                                                                             *
 * OUTPUT:                                                                                     *
 *                                                                                             *
 * WARNINGS:                                                                                   *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   4/27/2000  gth : Created.                                                                 *
 *=============================================================================================*/
GridCullSystemClass::GridCullSystemClass(void) :
	MinCellSize(10,10,10),
	MaxObjExtent(15),
	Origin(-100,-100,-100),
	CellDim(10,10,10),
	Cells(NULL),
	UsedCells(NULL),
	NoGridList(NULL),
	ObjCount(0),
	TerminationCellCount(TERMINATION_CELL_COUNT)
{
	CellCount[0] = CellCount[1] = CellCount[2] = 0;
	Re_Partition(Vector3(-100,-100,-100),Vector3(100,100,100),15);
	Reset_Statistics();
}


/***********************************************************************************************
 * GridCullSystemClass::~GridCullSystemClass -- Destructor                                     *
 *                                                                                             *
 * INPUT:                                                                                      *
 *                                                                                             *
 * OUTPUT:                                                                                     *
 *                                                                                             *
 * WARNINGS:                                                                                   *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   4/27/2000  gth : Created.                                                                 *
 *=============================================================================================*/
GridCullSystemClass::~GridCullSystemClass(void)
{
	if (Cells != NULL) {
		delete[] Cells;
		Cells = NULL;
	}
	delete[] UsedCells;
	UsedCells = NULL;
}


/***********************************************************************************************
 * GridCullSystemClass::Collect_Objects -- Collect all objects touching the given point        *
 *                                                                                             *
 * INPUT:                                                                                      *
 *                                                                                             *
 * OUTPUT:                                                                                     *
 *                                                                                             *
 * WARNINGS:                                                                                   *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   4/27/2000  gth : Created.                                                                 *
 *=============================================================================================*/
void GridCullSystemClass::Collect_Objects(const Vector3 & point)
{
	/*
	** Collect the objects in the grid
	*/
	VolumeStruct vol;
	init_volume(point,point,&vol);
	if (Growing) include_growing(point,&vol);
	if (!vol.Is_Empty()) {

		int delta_x = vol.Max[0] - vol.Min[0];		
		int j,k;
		int address = map_indices_to_address(vol.Min[0],vol.Min[1],vol.Min[2]);
		
		for (k=vol.Min[2]; k<vol.Max[2]; k++) {
			for (j=vol.Min[1]; j<vol.Max[1]; j++) {
				const int row_end = address + delta_x;
				GRIDCULL_ROW_TRIVIALLY_ACCEPTED(delta_x);
				for (int cell=next_used_cell(address,row_end); cell<row_end; cell=next_used_cell(cell+1,row_end)) {
					collect_objects_in_leaf(point,Cells[cell]);
				}
				address += CellCount[0];
			}
			address = map_indices_to_address(vol.Min[0],vol.Min[1],k+1);
		}
	}

	/*
	** Collect the objects in the no-grid-list
	*/
	collect_objects_in_leaf(point,NoGridList);
}


/***********************************************************************************************
 * GridCullSystemClass::Collect_Objects -- Collect all objects touching the given AABox        *
 *                                                                                             *
 * INPUT:                                                                                      *
 *                                                                                             *
 * OUTPUT:                                                                                     *
 *                                                                                             *
 * WARNINGS:                                                                                   *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   4/27/2000  gth : Created.                                                                 *
 *=============================================================================================*/
void GridCullSystemClass::Collect_Objects(const AABoxClass & box)
{
	/*
	** Collect the objects in the grid
	*/
	VolumeStruct vol;
	init_volume(box,&vol);

	if (!vol.Is_Empty()) {

		int delta_x = vol.Max[0] - vol.Min[0];		
		int j,k;
		int address = map_indices_to_address(vol.Min[0],vol.Min[1],vol.Min[2]);
		
		for (k=vol.Min[2]; k<vol.Max[2]; k++) {
			for (j=vol.Min[1]; j<vol.Max[1]; j++) {
				const int row_end = address + delta_x;
				GRIDCULL_ROW_TRIVIALLY_ACCEPTED(delta_x);
				for (int cell=next_used_cell(address,row_end); cell<row_end; cell=next_used_cell(cell+1,row_end)) {
					collect_objects_in_leaf(box,Cells[cell]);
				}
				address += CellCount[0];
			}
			address = map_indices_to_address(vol.Min[0],vol.Min[1],k+1);
		}
	}
	
	/*
	** Collect the objects in the no-grid-list
	*/
	collect_objects_in_leaf(box,NoGridList);
}


/***********************************************************************************************
 * GridCullSystemClass::Collect_Objects -- Collect all objects touching the given OBBox        *
 *                                                                                             *
 * INPUT:                                                                                      *
 *                                                                                             *
 * OUTPUT:                                                                                     *
 *                                                                                             *
 * WARNINGS:                                                                                   *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   4/27/2000  gth : Created.                                                                 *
 *=============================================================================================*/
void GridCullSystemClass::Collect_Objects(const OBBoxClass & box)
{
	/*
	** Collect the objects in the grid
	*/
	VolumeStruct vol;
	init_volume(box,&vol);

	if (!vol.Is_Empty()) {

		int delta_x = vol.Max[0] - vol.Min[0];		
		int j,k;
		int address = map_indices_to_address(vol.Min[0],vol.Min[1],vol.Min[2]);

		for (k=vol.Min[2]; k<vol.Max[2]; k++) {
			for (j=vol.Min[1]; j<vol.Max[1]; j++) {
				const int row_end = address + delta_x;
				GRIDCULL_ROW_TRIVIALLY_ACCEPTED(delta_x);
				for (int cell=next_used_cell(address,row_end); cell<row_end; cell=next_used_cell(cell+1,row_end)) {
					collect_objects_in_leaf(box,Cells[cell]);
				}
				address += CellCount[0];
			}
			address = map_indices_to_address(vol.Min[0],vol.Min[1],k+1);
		}
	}

	/*
	** Collect the objects in the no-grid-list
	*/
	collect_objects_in_leaf(box,NoGridList);
}


/***********************************************************************************************
 * GridCullSystemClass::Collect_Objects -- Collect all objects touching the given Frustum      *
 *                                                                                             *
 * INPUT:                                                                                      *
 *                                                                                             *
 * OUTPUT:                                                                                     *
 *                                                                                             *
 * WARNINGS:                                                                                   *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   4/27/2000  gth : Created.                                                                 *
 *=============================================================================================*/
void GridCullSystemClass::Collect_Objects(const FrustumClass & frustum)
{
	/*
	** Collect the objects in the grid
	*/
	VolumeStruct vol;
	init_volume(frustum,&vol);

	if (!vol.Is_Empty()) {

		int delta_x = vol.Max[0] - vol.Min[0];		
		int j,k;
		int address = map_indices_to_address(vol.Min[0],vol.Min[1],vol.Min[2]);
		
		for (k=vol.Min[2]; k<vol.Max[2]; k++) {
			for (j=vol.Min[1]; j<vol.Max[1]; j++) {
				const int row_end = address + delta_x;
				GRIDCULL_ROW_TRIVIALLY_ACCEPTED(delta_x);
				for (int cell=next_used_cell(address,row_end); cell<row_end; cell=next_used_cell(cell+1,row_end)) {
					collect_objects_in_leaf(frustum,Cells[cell]);
				}
				address += CellCount[0];
			}
			address = map_indices_to_address(vol.Min[0],vol.Min[1],k+1);
		}
	}
	
	/*
	** Collect the objects in the no-grid-list
	*/
	collect_objects_in_leaf(frustum,NoGridList);
}


/***********************************************************************************************
 * GridCullSystemClass::Re_Partition -- re-compute grid parameters for the given volume        *
 *                                                                                             *
 *                                                                                             *
 *                                                                                             *
 *                                                                                             *
 * INPUT:                                                                                      *
 * input_min - 'min' corner of the world                                                       *
 * input_max - 'max' corner of the world                                                       *
 * objdim - largest object dimesion that will be allowed in the grid                           *
 *                                                                                             *
 * OUTPUT:                                                                                     *
 *                                                                                             *
 * WARNINGS:                                                                                   *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   4/27/2000  gth : Created.                                                                 *
 *=============================================================================================*/
void GridCullSystemClass::Re_Partition(const Vector3 & input_min,const Vector3 & input_max,float objdim)
{
	/*
	** grab all objects into the collection list and unlink them from the grid
	*/
	Reset_Collection();
	Collect_And_Unlink_All();

	/*
	** Do a sanity check on the input parameters
	*/
	Vector3 min = input_min;
	Vector3 max = input_max;

	if (max.X - min.X < 1.0f) {
		max.X += MinCellSize.X;
		min.X -= MinCellSize.X;
	}
	if (max.Y - min.Y < 1.0f) {
		max.Y += MinCellSize.Y;
		min.Y -= MinCellSize.Y;
	}
	if (max.Z - min.Z < 1.0f) {
		max.Z += MinCellSize.Z;
		min.Z -= MinCellSize.Z;
	}

	/*
	** Compute the grid parameters
	*/
	Origin = min;
	Vector3 world_dim = max - min;
	MaxObjExtent = objdim;

	WWASSERT(world_dim.X > 0.0f);
	WWASSERT(world_dim.Y > 0.0f);
	WWASSERT(world_dim.Z > 0.0f);

	/*
	** how many cells should we use on each dimension?
	*/
	CellCount[0] = CellCount[1] = CellCount[2] = 1;
	CellDim = world_dim;
	bool done = false;

	while (!done) {

		/*
		** find biggest dimension
		*/
		int bigdim = 0;
		if (CellDim[1]/MinCellSize[1] > CellDim[bigdim]/MinCellSize[bigdim]) bigdim = 1;
		if (CellDim[2]/MinCellSize[2] > CellDim[bigdim]/MinCellSize[bigdim]) bigdim = 2;

		/*
		** split dimension in two if possible
		*/
		if (CellDim[bigdim] >= 2.0f * MinCellSize[bigdim]) {
			CellDim[bigdim] /= 2.0f;
			CellCount[bigdim] *= 2;
		}

		/*
		** check termination conditions
		*/
		if (total_cell_count() >= TerminationCellCount) {
			done = true;
		}

		if (	(CellDim[0] < 2.0*MinCellSize[0]) &&
				(CellDim[1] < 2.0*MinCellSize[1]) &&
				(CellDim[2] < 2.0*MinCellSize[2]) ) {
			done = true;
		}
	}

	OOCellDim.X = 1.0f / CellDim.X;
	OOCellDim.Y = 1.0f / CellDim.Y;
	OOCellDim.Z = 1.0f / CellDim.Z;

	allocate_cells();

	/*
	** iterate the collection list and re-insert all objects into the grid
	*/
	CullableClass * obj;
	for (	obj = Get_First_Collected_Object_Internal(); 
			obj != NULL; 
			obj = Get_Next_Collected_Object_Internal(obj)) 
	{
		link_object(obj);
	}
}


/***********************************************************************************************
 * GridCullSystemClass::allocate_cells -- empty cells for the current CellCount                *
 *=============================================================================================*/
void GridCullSystemClass::allocate_cells(void)
{
	delete[] Cells;
	delete[] UsedCells;

	int cells = total_cell_count();
	Cells = new CullableClass * [cells];
	memset(Cells,0,cells * sizeof(CullableClass *));

	int words = (cells + 31) / 32;
	UsedCells = new unsigned int [words];
	memset(UsedCells,0,words * sizeof(unsigned int));
}


/***********************************************************************************************
 * GridCullSystemClass::Collect_And_Unlink_All -- collects all objects and removes them from t *
 *                                                                                             *
 * This is used when re-partitioning the grid.  All objects are pulled out and linked into     *
 * the collection list.  When the grid has been re-initialized, the objects are put back in.   *
 *                                                                                             *
 * INPUT:                                                                                      *
 *                                                                                             *
 * OUTPUT:                                                                                     *
 *                                                                                             *
 * WARNINGS:                                                                                   *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   4/27/2000  gth : Created.                                                                 *
 *=============================================================================================*/
void GridCullSystemClass::Collect_And_Unlink_All(void)
{
	Reset_Collection();

	/*
	** pull all objects out of the grid
	*/
	for (int k=0; k<CellCount[2]; k++) {
		for (int j=0; j<CellCount[1]; j++) {
			for (int i=0; i<CellCount[0]; i++) {

				/*
				** collect and unlink all objects in cell(i,j,k)
				*/
				CullableClass * obj = Cells[map_indices_to_address(i,j,k)];
				while (obj) {
					CullableClass * nextobj = get_next_object(obj);
				
					unlink_object(obj);
					Add_To_Collection(obj);

					obj = nextobj;
				}

			}
		}
	}

	/*
	** pull all objects out of the "no-grid" list
	*/
	CullableClass * obj = NoGridList;
	while (obj) {
		CullableClass * nextobj = get_next_object(obj);
	
		unlink_object(obj);
		Add_To_Collection(obj);

		obj = nextobj;
	}
}


/***********************************************************************************************
 * GridCullSystemClass::Update_Culling -- updates an objects position in the grid              *
 *                                                                                             *
 * INPUT:                                                                                      *
 *                                                                                             *
 * OUTPUT:                                                                                     *
 *                                                                                             *
 * WARNINGS:                                                                                   *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   4/27/2000  gth : Created.                                                                 *
 *=============================================================================================*/
void GridCullSystemClass::Update_Culling(CullableClass * obj)
{
	WWASSERT(obj);
	WWASSERT(obj->Get_Culling_System() == this);
	
	int address;
	GridLinkClass * link = (GridLinkClass *)obj->Get_Cull_Link();
	map_point_to_address(obj->Get_Cull_Box().Center,address);
	
	if (address != link->GridAddress) {
		unlink_object(obj);
		link_object(obj,address);
	} else {
		link->Track_Growth(*this,obj->Get_Cull_Box());
		if (link->Boxes) link->Boxes->Set_Box(link->BoxIndex,obj->Get_Cull_Box());
	}
}


/***********************************************************************************************
 * GridCullSystemClass::Load -- load function                                                  *
 *                                                                                             *
 * INPUT:                                                                                      *
 *                                                                                             *
 * OUTPUT:                                                                                     *
 *                                                                                             *
 * WARNINGS:                                                                                   *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   4/27/2000  gth : Created.                                                                 *
 *=============================================================================================*/
void GridCullSystemClass::Load(ChunkLoadClass & cload)
{
	/*
	** read the version chunk
	*/ 
	uint32 version;
	cload.Open_Chunk();
	WWASSERT(cload.Cur_Chunk_ID() == GRID_CHUNK_VERSION);
	cload.Read(&version,sizeof(version));
	cload.Close_Chunk();

	/*
	** read the parameters chunk
	*/
	IOGridParametersStruct params;
	memset(&params,0,sizeof(params));
	cload.Open_Chunk();
	WWASSERT(cload.Cur_Chunk_ID() == GRID_CHUNK_PARAMETERS);
	cload.Read(&params,sizeof(params));
	cload.Close_Chunk();

	/*
	** unlink all objects
	*/
	Collect_And_Unlink_All();

	/*
	** partition the grid according to the loaded parameters
	*/
	CellCount[0]		= params.CellCount[0];
	CellCount[1]		= params.CellCount[1];
	CellCount[2]		= params.CellCount[2];
	CellDim.X			= params.CellDim.X;
	CellDim.Y			= params.CellDim.Y;
	CellDim.Z			= params.CellDim.Z;
	MaxObjExtent		= params.MaxObjExtent;
	MinCellSize.X		= params.MinCellSize.X;
	MinCellSize.Y		= params.MinCellSize.Y;
	MinCellSize.Z		= params.MinCellSize.Z;
	Origin.X				= params.Origin.X;
	Origin.Y				= params.Origin.Y;
	Origin.Z				= params.Origin.Z;

	OOCellDim.X = 1.0f / CellDim.X;
	OOCellDim.Y = 1.0f / CellDim.Y;
	OOCellDim.Z = 1.0f / CellDim.Z;

	allocate_cells();

	/*
	** re-link the objects in
	*/
	CullableClass * obj;
	for (	obj = Get_First_Collected_Object_Internal(); 
			obj != NULL; 
			obj = Get_Next_Collected_Object_Internal(obj)) 
	{
		link_object(obj);
	}
}


/***********************************************************************************************
 * GridCullSystemClass::Save -- Save function                                                  *
 *                                                                                             *
 * INPUT:                                                                                      *
 *                                                                                             *
 * OUTPUT:                                                                                     *
 *                                                                                             *
 * WARNINGS:                                                                                   *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   4/27/2000  gth : Created.                                                                 *
 *=============================================================================================*/
void GridCullSystemClass::Save(ChunkSaveClass & csave)
{	
	/*
	** write the version chunk
	*/
	uint32 version = GRID_CURRENT_VERSION;
	csave.Begin_Chunk(GRID_CHUNK_VERSION);
	csave.Write(&version,sizeof(version));
	csave.End_Chunk();

	/*
	** write the grid parameters
	*/
	IOGridParametersStruct params;
	memset(&params,0,sizeof(params));
	params.CellCount[0] = CellCount[0];
	params.CellCount[1] = CellCount[1];
	params.CellCount[2] = CellCount[2];
	params.CellDim.X = CellDim.X;
	params.CellDim.Y = CellDim.Y;
	params.CellDim.Z = CellDim.Z;
	params.MaxObjExtent = MaxObjExtent;
	params.MinCellSize.X = MinCellSize.X;
	params.MinCellSize.Y = MinCellSize.Y;
	params.MinCellSize.Z = MinCellSize.Z;
	params.Origin.X = Origin.X;
	params.Origin.Y = Origin.Y;
	params.Origin.Z = Origin.Z;

	csave.Begin_Chunk(GRID_CHUNK_PARAMETERS);
	csave.Write(&params,sizeof(params));
	csave.End_Chunk();
}


/***********************************************************************************************
 * GridCullSystemClass::Reset_Statistics -- reset debugging stats                              *
 *                                                                                             *
 * INPUT:                                                                                      *
 *                                                                                             *
 * OUTPUT:                                                                                     *
 *                                                                                             *
 * WARNINGS:                                                                                   *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   4/27/2000  gth : Created.                                                                 *
 *=============================================================================================*/
void GridCullSystemClass::Reset_Statistics(void)
{
	// number of (virtual) nodes = 2n-1
	Stats.NodeCount = 2 * (CellCount[0] * CellCount[1] * CellCount[2]) - 1;
	Stats.NodesAccepted = 0;
	Stats.NodesTriviallyAccepted = 0;
	Stats.NodesRejected = 0;
}


/***********************************************************************************************
 * GridCullSystemClass::Get_Statistics -- returns reference to the statistics structure        *
 *                                                                                             *
 * INPUT:                                                                                      *
 *                                                                                             *
 * OUTPUT:                                                                                     *
 *                                                                                             *
 * WARNINGS:                                                                                   *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   4/27/2000  gth : Created.                                                                 *
 *=============================================================================================*/
const GridCullSystemClass::StatsStruct & GridCullSystemClass::Get_Statistics(void)
{
	return Stats;
}


/***********************************************************************************************
 * GridCullSystemClass::Add_Object_Internal -- links an object into the system                 *
 *                                                                                             *
 * INPUT:                                                                                      *
 *                                                                                             *
 * OUTPUT:                                                                                     *
 *                                                                                             *
 * WARNINGS:                                                                                   *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   4/27/2000  gth : Created.                                                                 *
 *=============================================================================================*/
void GridCullSystemClass::Add_Object_Internal(CullableClass * obj)
{
	WWASSERT(obj);
	WWASSERT(obj->Get_Culling_System() == NULL);

	GridLinkClass * link = new GridLinkClass(this);
	link->Owner = obj;
	obj->Set_Cull_Link(link);
	link_object(obj);
	
	ObjCount++;
	obj->Add_Ref();
}


/***********************************************************************************************
 * GridCullSystemClass::Remove_Object_Internal -- unlinks an object from the system            *
 *                                                                                             *
 * INPUT:                                                                                      *
 *                                                                                             *
 * OUTPUT:                                                                                     *
 *                                                                                             *
 * WARNINGS:                                                                                   *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   4/27/2000  gth : Created.                                                                 *
 *=============================================================================================*/
void GridCullSystemClass::Remove_Object_Internal(CullableClass * obj)
{
	WWASSERT(obj);
	WWASSERT(obj->Get_Culling_System() == this);
	GridLinkClass * link = (GridLinkClass *)obj->Get_Cull_Link();

	unlink_object(obj);
	link->Set_Culling_System(NULL);
	delete link;
	obj->Set_Cull_Link(NULL);

	ObjCount--;
	obj->Release_Ref();
}


/***********************************************************************************************
 * GridCullSystemClass::link_object -- figures out which cell the object is in and links it    *
 *                                                                                             *
 * INPUT:                                                                                      *
 *                                                                                             *
 * OUTPUT:                                                                                     *
 *                                                                                             *
 * WARNINGS:                                                                                   *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   4/27/2000  gth : Created.                                                                 *
 *=============================================================================================*/
void GridCullSystemClass::link_object(CullableClass * obj)
{
	WWASSERT(obj);
	WWASSERT(obj->Get_Culling_System() == this);

	int address;
	map_point_to_address(obj->Get_Cull_Box().Center,address);

	link_object(obj,address);
}

void GridCullSystemClass::link_object(CullableClass * obj,int address)
{
	WWASSERT(obj);
	WWASSERT(obj->Get_Culling_System() == this);
	GridLinkClass * link = (GridLinkClass *)obj->Get_Cull_Link();
	WWASSERT(link != NULL);

	/*
	** if obj cannot be inserted into the grid, add it to the NoGridList
	** otherwise, insert it into the cell
	*/
	const AABoxClass & box = obj->Get_Cull_Box();
	if (	
			(box.Extent.X > MaxObjExtent) || 
			(box.Extent.Y > MaxObjExtent) || 
			(box.Extent.Z > MaxObjExtent) ||
			(address == UNGRIDDED_ADDRESS)
		) 
	{
		link->GridAddress = UNGRIDDED_ADDRESS;	
		link_object_to_list(&NoGridList,obj);
	} else {
		link->GridAddress = address;
		link_object_to_list(&(Cells[address]),obj);
		UsedCells[address >> 5] |= 1u << (address & 31);
	}
}

/***********************************************************************************************
 * GridCullSystemClass::unlink_object -- unlinks the object from the cell it is in             *
 *                                                                                             *
 * INPUT:                                                                                      *
 *                                                                                             *
 * OUTPUT:                                                                                     *
 *                                                                                             *
 * WARNINGS:                                                                                   *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   4/27/2000  gth : Created.                                                                 *
 *=============================================================================================*/
void GridCullSystemClass::unlink_object(CullableClass * obj)
{
	WWASSERT(obj);
	WWASSERT(obj->Get_Culling_System() == this);
	GridLinkClass * link = (GridLinkClass *)obj->Get_Cull_Link();
	link->Remove_Growing();

	if (link->GridAddress == UNGRIDDED_ADDRESS) {
		unlink_object_from_list(&NoGridList,obj);
	} else {
		int address = link->GridAddress;
		unlink_object_from_list(&(Cells[address]),obj);
		if (Cells[address] == NULL) {
			UsedCells[address >> 5] &= ~(1u << (address & 31));
		}
	}
}


/***********************************************************************************************
 * GridCullSystemClass::link_object_to_list -- grid list link function                         *
 *                                                                                             *
 * INPUT:                                                                                      *
 *                                                                                             *
 * OUTPUT:                                                                                     *
 *                                                                                             *
 * WARNINGS:                                                                                   *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   4/27/2000  gth : Created.                                                                 *
 *=============================================================================================*/
void GridCullSystemClass::link_object_to_list(CullableClass ** head,CullableClass * obj)
{
	WWASSERT(obj);
	WWASSERT(obj->Get_Culling_System() == this);
	GridLinkClass * link = (GridLinkClass *)obj->Get_Cull_Link();

	/*
	** Insert this object as the new head of the list.
	*/
	link->Next = *head;
	link->Prev = NULL;

	if (link->Next != NULL) {
		GridLinkClass * next_link = (GridLinkClass *)link->Next->Get_Cull_Link();
		WWASSERT(next_link != NULL);
		next_link->Prev = obj;
	}

	*head = obj;
	GridBoxList::Insert(obj,link);
}


/***********************************************************************************************
 * GridCullSystemClass::unlink_object_from_list -- grid list unlink function                   *
 *                                                                                             *
 * INPUT:                                                                                      *
 *                                                                                             *
 * OUTPUT:                                                                                     *
 *                                                                                             *
 * WARNINGS:                                                                                   *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   4/27/2000  gth : Created.                                                                 *
 *=============================================================================================*/
void GridCullSystemClass::unlink_object_from_list(CullableClass ** head,CullableClass * obj)
{
	WWASSERT(obj);
	WWASSERT(obj->Get_Culling_System() == this);
	GridLinkClass * link = (GridLinkClass *)obj->Get_Cull_Link();

	/*
	** check to see that the object is actually in this list
	*/
#ifdef WWDEBUG
	CullableClass * tmp = *head;
	bool found = false;
	while (tmp && !found) {
		if (tmp == obj) found = true;
		tmp = ((GridLinkClass *)(tmp->Get_Cull_Link()))->Next;
	}
	WWASSERT(found);
#endif

	/*
	** If we were the head of the list, make the head point to the next object
	*/
	CullableClass *old_head = *head;
	if (obj == *head) {
		*head = link->Next;
	}
	
	/*
	** Link the object previous to us to our next...
	*/
	if (link->Prev) {
		GridLinkClass * prev_link = (GridLinkClass *)link->Prev->Get_Cull_Link();
		prev_link->Next = link->Next;
	}

	/*
	** Link the objects after us to our previous...
	*/
	if (link->Next) {
		GridLinkClass * next_link = (GridLinkClass *)link->Next->Get_Cull_Link();
		next_link->Prev = link->Prev;
	}

	GridBoxList::Remove(link,old_head,*head);
	link->Prev = NULL;
	link->Next = NULL;
}



/*************************************************************************
**
** GridCullSystem Internal Leaf-iterating collection functions
**
*************************************************************************/
void GridCullSystemClass::collect_objects_in_leaf(const Vector3 & point,CullableClass * head)
{
	if (head != NULL) {
		GridListIterator it(head);
		for (;!it.Is_Done(); it.Next()) {
			CullableClass * obj = it.Peek_Obj();
			if (obj->Get_Cull_Box ().Contains (point) == true) {
				Add_To_Collection(obj);
			}
		}
	}
}

void GridCullSystemClass::collect_objects_in_leaf(const AABoxClass & box,CullableClass * head)
{
	if (!head) return;
	GridBoxList *list = GridBoxList::Link(head)->Boxes;
	if (list && list->Outside(box)) return;
	GridListIterator::Visit_Boxes(head,[&](CullableClass *obj,const AABoxClass &bounds) {
		if (CollisionMath::Overlap_Test(box,bounds) != CollisionMath::OUTSIDE)
			Add_To_Collection(obj);
	});
}

void GridCullSystemClass::collect_objects_in_leaf(const OBBoxClass & obbox,CullableClass * head)
{
	if (head != NULL) {
		/*
		** The reach of the box along the axes of the world is the same for every object. A gap
		** along one of these axes is a gap for Overlap_Test as well, which takes the same sums,
		** so only the objects without one need it. Anything that is not finite is left to it.
		*/
		Vector3 reach;
		obbox.Compute_Axis_Aligned_Extent(&reach);
		const float reach_sum = reach.X + reach.Y + reach.Z;
		const bool finite = (reach_sum - reach_sum == 0.0f);

		const auto check = [&](CullableClass *obj,const AABoxClass &box) {
			const float dx = box.Center.X - obbox.Center.X;
			const float dy = box.Center.Y - obbox.Center.Y;
			const float dz = box.Center.Z - obbox.Center.Z;
			if (	((box.Extent.X > 0.0f) && (WWMath::Fabs(dx) > reach.X + box.Extent.X)) ||
					((box.Extent.Y > 0.0f) && (WWMath::Fabs(dy) > reach.Y + box.Extent.Y)) ||
					((box.Extent.Z > 0.0f) && (WWMath::Fabs(dz) > reach.Z + box.Extent.Z))	)
			{
				const float sum = dx + dy + dz;
				if (finite && (sum - sum == 0.0f)) {
					return;
				}
			}
			if (CollisionMath::Overlap_Test(obbox,box) != CollisionMath::OUTSIDE) {
				Add_To_Collection(obj);
			}
		};
		GridListIterator::Visit_Boxes(head,check);
	}
}

void GridCullSystemClass::collect_objects_in_leaf(const FrustumClass & frustum,CullableClass * head)
{
	GridListIterator::Visit_Boxes(head,[&](CullableClass *obj,const AABoxClass &bounds) {
		if (!CollisionMath::Box_Outside_Frustum(frustum,bounds))
			Add_To_Collection(obj);
	});
}
