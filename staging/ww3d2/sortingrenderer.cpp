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

#include "sortingrenderer.h"
#include "meshgeometry.h"
#include "dx8vertexbuffer.h"
#include "dx8indexbuffer.h"
#include "dx8wrapper.h"
#include "vertmaterial.h"
#include "texture.h"
#include "d3d8.h"
#include "statistics.h"
#include <wwprofile.h>
#include "simplevec.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <new>

bool SortingRendererClass::_EnableTriangleDraw=true;

struct ShortVectorIStruct
{
	unsigned short i;
	unsigned short j;
	unsigned short k;

	ShortVectorIStruct(unsigned short i_,unsigned short j_,unsigned short k_) : i(i_),j(j_),k(k_) {}
	ShortVectorIStruct() {}
};

struct TempIndexStruct
{
	ShortVectorIStruct tri;
	unsigned idx;

	TempIndexStruct() {}
	TempIndexStruct(const ShortVectorIStruct& tri_, unsigned idx_)
		:
		tri(tri_),
		idx(idx_)
	{
	}
};

// ----------------------------------------------------------------------------
//
// InsertionSort (T* array, K *keys, int l, int r)
// Performs insertion sort on array 'array' elements [l-r]. Uses values from array
// 'keys' as sort keys.
//
// ----------------------------------------------------------------------------

template <class T, class K>
void InsertionSort (
	T* array,		// array to sort
	K* keys,			// sort keys
	int l,			//	first item
	int r)			//	last item
{
	for (int i = l+1; i < r; i++) {
		K v=keys[i];
		T tv=array[i];
		int j=i;

		while (keys[j-1] > v) {
			keys[j]=keys[j-1];
			array[j]=array[j-1];
			j--;
			if (j == l) break;
		};
		keys[j]=v;
		array[j]=tv;
	}
}

// ----------------------------------------------------------------------------
//
//	QuickSort (T* array, K* a, int l, int r)
//
//	Performs quicksort on array 'array'. Uses values from array 'keys' as sort keys.
//
// Once the length of the array to be sorted is less than 8, the routine calls
// InsertionSort() to perform the actual sorting work.
//
// ----------------------------------------------------------------------------

template <class T, class K>
void QuickSort (
	T* array,		//	array to sort
	K* keys,			// sort keys
	int l,			// first element
	int r)			// last element
{
	if (r-l <= 8) {
		InsertionSort(array,keys,l,r+1);
		return;
	}

	K t;
	K v=keys[r];
	T ttemp;
	int i=l-1;
	int j=r;

	do {
		do { i++; } while (i<r && keys[i]<v);
		do { j--; } while (j>0 && keys[j]>v);
		
		WWASSERT(j>=0);
		WWASSERT(i<=r);

		ttemp=array[i]; array[i]=array[j]; array[j]=ttemp;
		t=keys[i]; keys[i]=keys[j]; keys[j]=t;
	} while (j>i);

	array[j]=array[i];
	array[i]=array[r];
	array[r]=ttemp;
	keys[j]=keys[i];
	keys[i]=keys[r];
	keys[r]=t;
	
	if (i-1>l) QuickSort(array,keys,l,i-1);
	if (r>i+1) QuickSort(array,keys,i+1,r);
}

// ----------------------------------------------------------------------------
//
// Sorts and array. Uses values from array 'keys' as sort keys.
//
// ----------------------------------------------------------------------------

template <class T, class K>
void Sort (
	T* array,		// array to sort
	K *keys,	// sort keys
	int count)		// array element count
{
	bool do_insertion = false;

	if (count<=1) return;									// only one element.. return..

	int c=0;														// count number of rise pairs
	int i;
	for (i = 1; i < count; i++)
	if (keys[i] >= keys[i-1]) c++;

	if (c+1 == count) return;								// array already sorted
	if (c<50) do_insertion=true;							// array smaller than 50 should use insertion sort

	if (c<count/3) {											// if array is not rising
		T tmp;
		K tval;

		for (i=0;i<count/2;i++) {
			int neg = count-1-i;

			tmp=array[i]; array[i]=array[neg]; array[neg]=tmp;
			tval=keys[i]; keys[i] = keys[neg]; keys[neg]=tval;
		}

		if (!c) return;

		do_insertion = true;
	}
	if (do_insertion) InsertionSort(array,keys,0,count);
	else QuickSort(array,keys,0,count-1);			// quick sort
}

#if defined(RENEGADE_VITA_PORT)
// ----------------------------------------------------------------------------
//
// Depth_Sort (TempIndexStruct* array, float* keys, unsigned count)
//
// Sort() above falls back to an insertion sort, or to a quicksort with the
// last element as pivot, both of which degrade to O(n^2) (the quicksort also
// to O(n) recursion depth) when overlapping particle emitters interleave
// their polygons. This stable LSD radix sort on the depth bits produces the
// same ascending order in O(n). Only polygons of exactly equal depth may be
// ordered differently: in submission order instead of an arbitrary one.
//
// ----------------------------------------------------------------------------

static unsigned* radix_key_array;
static unsigned* radix_key_scratch;
static unsigned* radix_order_array;
static unsigned* radix_order_scratch;
static TempIndexStruct* radix_item_scratch;
static unsigned radix_array_count;

static void Release_Radix_Arrays()
{
	delete[] radix_key_array;
	delete[] radix_key_scratch;
	delete[] radix_order_array;
	delete[] radix_order_scratch;
	delete[] radix_item_scratch;
	radix_key_array=NULL;
	radix_key_scratch=NULL;
	radix_order_array=NULL;
	radix_order_scratch=NULL;
	radix_item_scratch=NULL;
	radix_array_count=0;
}

// Order-preserving map from float to unsigned: negative values reverse,
// positive values rise above them. It is exactly invertible.
static unsigned Depth_To_Radix_Key(float depth)
{
	unsigned bits;
	memcpy(&bits,&depth,sizeof(bits));
	return (bits&0x80000000U) ? ~bits : (bits|0x80000000U);
}

static float Radix_Key_To_Depth(unsigned key)
{
	const unsigned bits=(key&0x80000000U) ? (key&0x7fffffffU) : ~key;
	float depth;
	memcpy(&depth,&bits,sizeof(depth));
	return depth;
}

static void Depth_Sort(TempIndexStruct* array, float* keys, unsigned count)
{
	if (count<=1) return;
	// Already ascending: keep the original's early return (same predicate).
	unsigned i;
	for (i=1;i<count;++i) if (!(keys[i]>=keys[i-1])) break;
	if (i==count) return;

	if (count>radix_array_count) {
		// The native target builds without exceptions. Allocate a complete
		// replacement before releasing the usable workspace; if memory is
		// tight, preserve correctness with the original sorter.
		unsigned* new_key=new (std::nothrow) unsigned[count];
		unsigned* new_key_scratch=new (std::nothrow) unsigned[count];
		unsigned* new_order=new (std::nothrow) unsigned[count];
		unsigned* new_order_scratch=new (std::nothrow) unsigned[count];
		TempIndexStruct* new_items=new (std::nothrow) TempIndexStruct[count];
		if (new_key==NULL || new_key_scratch==NULL || new_order==NULL ||
			new_order_scratch==NULL || new_items==NULL) {
			delete[] new_key;
			delete[] new_key_scratch;
			delete[] new_order;
			delete[] new_order_scratch;
			delete[] new_items;
			Sort<TempIndexStruct,float>(array,keys,static_cast<int>(count));
			return;
		}
		Release_Radix_Arrays();
		radix_key_array=new_key;
		radix_key_scratch=new_key_scratch;
		radix_order_array=new_order;
		radix_order_scratch=new_order_scratch;
		radix_item_scratch=new_items;
		radix_array_count=count;
	}
	unsigned* key=radix_key_array;
	unsigned* key_next=radix_key_scratch;
	unsigned* order=radix_order_array;
	unsigned* order_next=radix_order_scratch;
	for (i=0;i<count;++i) {
		key[i]=Depth_To_Radix_Key(keys[i]);
		order[i]=i;
	}
	for (unsigned shift=0;shift<32;shift+=8) {
		unsigned offsets[256];
		memset(offsets,0,sizeof(offsets));
		for (i=0;i<count;++i) ++offsets[(key[i]>>shift)&0xffU];
		// A digit shared by every key does not reorder anything.
		if (offsets[(key[0]>>shift)&0xffU]==count) continue;
		unsigned total=0;
		for (unsigned digit=0;digit<256;++digit) {
			const unsigned bucket=offsets[digit];
			offsets[digit]=total;
			total+=bucket;
		}
		for (i=0;i<count;++i) {
			const unsigned slot=offsets[(key[i]>>shift)&0xffU]++;
			key_next[slot]=key[i];
			order_next[slot]=order[i];
		}
		unsigned* swap=key; key=key_next; key_next=swap;
		swap=order; order=order_next; order_next=swap;
	}
	for (i=0;i<count;++i) radix_item_scratch[i]=array[order[i]];
	for (i=0;i<count;++i) {
		array[i]=radix_item_scratch[i];
		keys[i]=Radix_Key_To_Depth(key[i]);
	}
}
#endif

// ----------------------------------------------------------------------------

struct SortingNodeStruct : DLNodeClass<SortingNodeStruct>
{
	RenderStateStruct sorting_state;

	SphereClass bounding_sphere;

	Vector3 transformed_center;
	unsigned short start_index;			// First index used in the ib
	unsigned short polygon_count;			// Polygon count to process (3 indices = one polygon)
	unsigned short min_vertex_index;		// First index used in the vb
	unsigned short vertex_count;			// Number of vertices used in vb
};

static DLListClass<SortingNodeStruct> sorted_list;
static DLListClass<SortingNodeStruct> clean_list;
static unsigned total_sorting_vertices;

static SortingNodeStruct* Get_Sorting_Struct()
{

	SortingNodeStruct* state=clean_list.Head();
	if (state) {
		state->Remove();
		return state;
	}
	state=new SortingNodeStruct();
	return state;
}

// ----------------------------------------------------------------------------
//
// Temporary arrays for the sorting system
//
// ----------------------------------------------------------------------------

static float* vertex_z_array;
static float* polygon_z_array;
static unsigned * node_id_array;
static unsigned * sorted_node_id_array;
static ShortVectorIStruct* polygon_index_array;
static unsigned vertex_z_array_count;
static unsigned polygon_z_array_count;
static unsigned node_id_array_count;
static unsigned sorted_node_id_array_count;
static unsigned polygon_index_array_count;
TempIndexStruct* temp_index_array;
unsigned temp_index_array_count;

static TempIndexStruct* Get_Temp_Index_Array(unsigned count)
{
	if (count>temp_index_array_count) {
		delete[] temp_index_array;
		temp_index_array=new TempIndexStruct[count];
		temp_index_array_count=count;
	}
	return temp_index_array;
}

static float* Get_Vertex_Z_Array(unsigned count)
{
	if (count>vertex_z_array_count) {
		delete[] vertex_z_array;
		vertex_z_array=new float[count];
		vertex_z_array_count=count;
	}
	return vertex_z_array;
}

static float* Get_Polygon_Z_Array(unsigned count)
{
	if (count>polygon_z_array_count) {
		delete[] polygon_z_array;
		polygon_z_array=new float[count];
		polygon_z_array_count=count;
	}
	return polygon_z_array;
}

#if defined(RENEGADE_ORIGINAL_SORTING)
// The Vita immediate mesh boundary needs the same camera-space ordering
// as Flush_Sorting_Pool, but still owns each face's texture and material.
bool WW3D_Order_Rigid_Faces(const Matrix4 &view, const Matrix4 &world,
	const Vector3 *vertices, unsigned vertex_count, const TriIndex *faces,
	unsigned count, uint32 *order)
{
	Matrix4 transform;
	Matrix4::Multiply(view, world, &transform);
	float *z = Get_Vertex_Z_Array(vertex_count);
	float *depths = Get_Polygon_Z_Array(count);
	TempIndexStruct *items = Get_Temp_Index_Array(count);
	for (unsigned v = 0; v < vertex_count; ++v) {
		z[v] = transform[2][0]*vertices[v].X + transform[2][1]*vertices[v].Y +
			transform[2][2]*vertices[v].Z + transform[2][3];
	}
	for (unsigned i = 0; i < count; ++i) {
		const TriIndex &t = faces[i];
		if (t.I >= vertex_count || t.J >= vertex_count || t.K >= vertex_count) return false;
		depths[i] = (z[t.I] + z[t.J] + z[t.K]) / 3.0f;
		items[i] = TempIndexStruct(ShortVectorIStruct(t.I, t.J, t.K), i);
	}
	Depth_Sort(items, depths, count);
	for (unsigned i = 0; i < count; ++i) order[i] = items[i].idx;
	return true;
}
#endif

static unsigned * Get_Node_Id_Array(unsigned count)
{
	if (count>node_id_array_count) {
		delete[] node_id_array;
		node_id_array=new unsigned[count];
		node_id_array_count=count;
	}
	return node_id_array;
}

static unsigned * Get_Sorted_Node_Id_Array(unsigned count)
{
	if (count>sorted_node_id_array_count) {
		delete[] sorted_node_id_array;
		sorted_node_id_array=new unsigned[count];
		sorted_node_id_array_count=count;
	}
	return sorted_node_id_array;
}

static ShortVectorIStruct* Get_Polygon_Index_Array(unsigned count)
{
	if (count>polygon_index_array_count) {
		delete[] polygon_index_array;
		polygon_index_array=new ShortVectorIStruct[count];
		polygon_index_array_count=count;
	}
	return polygon_index_array;
}


// ----------------------------------------------------------------------------
//
// Insert triangles to the sorting system.
//
// ----------------------------------------------------------------------------

void SortingRendererClass::Insert_Triangles(
	const SphereClass& bounding_sphere,
	unsigned short start_index, 
	unsigned short polygon_count,
	unsigned short min_vertex_index,
	unsigned short vertex_count)
{
	if (!polygon_count) return;
	if (!WW3D::Is_Sorting_Enabled()) {
		DX8Wrapper::Draw_Triangles(start_index,polygon_count,min_vertex_index,vertex_count);
		return;
	}

	DX8_RECORD_SORTING_RENDER(polygon_count,vertex_count);

	SortingNodeStruct* state=Get_Sorting_Struct();

	DX8Wrapper::Get_Render_State(state->sorting_state);

 	WWASSERT(
		((state->sorting_state.index_buffer_type==BUFFER_TYPE_SORTING || state->sorting_state.index_buffer_type==BUFFER_TYPE_DYNAMIC_SORTING) &&
		(state->sorting_state.vertex_buffer_type==BUFFER_TYPE_SORTING || state->sorting_state.vertex_buffer_type==BUFFER_TYPE_DYNAMIC_SORTING)));

	state->bounding_sphere=bounding_sphere;
	state->start_index=start_index;
	state->polygon_count=polygon_count;
	state->min_vertex_index=min_vertex_index;
	state->vertex_count=vertex_count;

	SortingVertexBufferClass* vertex_buffer=static_cast<SortingVertexBufferClass*>(state->sorting_state.vertex_buffer);
	WWASSERT(vertex_buffer);
	WWASSERT(state->vertex_count<=vertex_buffer->Get_Vertex_Count());

	// Transform the center point to view space for sorting

	// DX8 stores row-vector matrices; WWMath uses column vectors.
	Matrix4 mtx;
	Matrix4::Multiply(state->sorting_state.view.Transpose(),
		state->sorting_state.world.Transpose(), &mtx);
	Matrix4::Transform_Vector(mtx, state->bounding_sphere.Center,
		&state->transformed_center);

	SortingNodeStruct* node=sorted_list.Head();
	while (node) {
		if (state->transformed_center.Z>node->transformed_center.Z) {
			if (sorted_list.Head()==sorted_list.Tail())
				sorted_list.Add_Head(state);
			else
				state->Insert_Before(node);
			break;
		}
		node=node->Succ();
	}
	if (!node) sorted_list.Add_Tail(state);

#ifdef WWDEBUG
	unsigned short* indices=NULL;
	SortingIndexBufferClass* index_buffer=static_cast<SortingIndexBufferClass*>(state->sorting_state.index_buffer);
	WWASSERT(index_buffer);
	indices=index_buffer->index_buffer;
	WWASSERT(indices);
	indices+=state->start_index;
	indices+=state->sorting_state.iba_offset;

	for (int i=0;i<state->polygon_count;++i) {
		unsigned short idx1=indices[i*3]-state->min_vertex_index;
		unsigned short idx2=indices[i*3+1]-state->min_vertex_index;
		unsigned short idx3=indices[i*3+2]-state->min_vertex_index;
		WWASSERT(idx1<state->vertex_count);
		WWASSERT(idx2<state->vertex_count);
		WWASSERT(idx3<state->vertex_count);
	}
#endif
}

// ----------------------------------------------------------------------------
//
// Insert triangles to the sorting system, with no bounding information.
//
// ----------------------------------------------------------------------------

void SortingRendererClass::Insert_Triangles(
	unsigned short start_index, 
	unsigned short polygon_count,
	unsigned short min_vertex_index,
	unsigned short vertex_count)
{
	SphereClass sphere(Vector3(0.0f,0.0f,0.0f),0.0f);
	Insert_Triangles(sphere,start_index,polygon_count,min_vertex_index,vertex_count);
}

// ----------------------------------------------------------------------------
//
// Flush all sorting polygons.
//
// ----------------------------------------------------------------------------

void Release_Refs(SortingNodeStruct* state)
{
	REF_PTR_RELEASE(state->sorting_state.vertex_buffer);
	REF_PTR_RELEASE(state->sorting_state.index_buffer);
	REF_PTR_RELEASE(state->sorting_state.material);
	for (unsigned i=0;i<MAX_TEXTURE_STAGES;++i) {
		REF_PTR_RELEASE(state->sorting_state.Textures[i]);
	}
}

static unsigned overlapping_node_count;
static unsigned overlapping_polygon_count;
static unsigned overlapping_vertex_count;
static SimpleDynVecClass<SortingNodeStruct*> overlapping_nodes;

// ----------------------------------------------------------------------------

void SortingRendererClass::Insert_To_Sorting_Pool(SortingNodeStruct* state)
{
	if (!overlapping_nodes.Add(state)) {
		fprintf(stderr, "SortingRenderer: allocation failed for %u queued nodes\n", overlapping_node_count+1);
		abort();
	}
	overlapping_vertex_count+=state->vertex_count;
	overlapping_polygon_count+=state->polygon_count;
	overlapping_node_count++;
}

// ----------------------------------------------------------------------------

static void Apply_Render_State(RenderStateStruct& render_state)
{
/*	state->sorting_state.shader.Apply();
*/
	DX8Wrapper::Set_Shader(render_state.shader);

/*	if (render_state.material) render_state.material->Apply();
*/
	DX8Wrapper::Set_Material(render_state.material);

/*	if (render_state.Textures[2]) render_state.Textures[2]->Apply();
	if (render_state.Textures[3]) render_state.Textures[3]->Apply();
	if (render_state.Textures[4]) render_state.Textures[4]->Apply();
	if (render_state.Textures[5]) render_state.Textures[5]->Apply();
	if (render_state.Textures[6]) render_state.Textures[6]->Apply();
	if (render_state.Textures[7]) render_state.Textures[7]->Apply();
*/
	for (unsigned i=0;i<MAX_TEXTURE_STAGES;++i) {
		DX8Wrapper::Set_Texture(i,render_state.Textures[i]);
	}

#if defined(RENEGADE_VITA_PORT)
	for (unsigned i=0; i<4; ++i) {
		DX8Wrapper::Set_Light(i, render_state.LightEnable[i] ? &render_state.Lights[i] : NULL);
	}
	// The CPU-backed draw boundary consumes wrapper state, not just device state.
	DX8Wrapper::Set_Transform(D3DTS_WORLD, render_state.world.Transpose());
	DX8Wrapper::Set_Transform(D3DTS_VIEW, render_state.view.Transpose());
#else
	if (render_state.LightEnable[0]) {
		DX8Wrapper::Set_DX8_Light(0,&render_state.Lights[0]);
		if (render_state.LightEnable[1]) {
			DX8Wrapper::Set_DX8_Light(1,&render_state.Lights[1]);
			if (render_state.LightEnable[2]) {
				DX8Wrapper::Set_DX8_Light(2,&render_state.Lights[2]);
				if (render_state.LightEnable[3]) {
					DX8Wrapper::Set_DX8_Light(3,&render_state.Lights[3]);
				}
				else {
					DX8Wrapper::Set_DX8_Light(3,NULL);
				}
			}
			else {
				DX8Wrapper::Set_DX8_Light(2,NULL);
			}
		}
		else {
			DX8Wrapper::Set_DX8_Light(1,NULL);
		}
	}
	else {
		DX8Wrapper::Set_DX8_Light(0,NULL);
	}

//	Matrix4 mtx;
//	mtx=render_state.world.Transpose();
//	DX8Wrapper::Set_Transform(D3DTS_WORLD,mtx);
//	mtx=render_state.view.Transpose();
//	DX8Wrapper::Set_Transform(D3DTS_VIEW,mtx);

	DX8Wrapper::_Set_DX8_Transform(D3DTS_WORLD,render_state.world);
	DX8Wrapper::_Set_DX8_Transform(D3DTS_VIEW,render_state.view);
#endif
}

#if defined(RENEGADE_VITA_PORT)
// Two nodes draw identically when every input the draw boundary reads is
// equal: shader, material, textures, transforms and, for lit materials only,
// the lights. Consecutive sorted runs of such nodes are one draw of the same
// triangles in the same order.
static bool Same_Draw_State(const RenderStateStruct& a, const RenderStateStruct& b)
{
	if (a.shader.Get_Bits()!=b.shader.Get_Bits() || a.material!=b.material) return false;
	for (unsigned i=0;i<MAX_TEXTURE_STAGES;++i) {
		if (a.Textures[i]!=b.Textures[i]) return false;
	}
	if (memcmp(&a.world,&b.world,sizeof(a.world))!=0 ||
		memcmp(&a.view,&b.view,sizeof(a.view))!=0) return false;
	if (a.material!=NULL && a.material->Get_Lighting()) {
		for (unsigned i=0;i<4;++i) {
			if (a.LightEnable[i]!=b.LightEnable[i]) return false;
			if (a.LightEnable[i] && memcmp(&a.Lights[i],&b.Lights[i],sizeof(a.Lights[i]))!=0) return false;
		}
	}
	return true;
}
#endif

// ----------------------------------------------------------------------------

void SortingRendererClass::Flush_Sorting_Pool()
{
	if (!overlapping_node_count) return;
	bool enable_triangle_draw=DX8Wrapper::_Is_Triangle_Draw_Enabled();
	DX8Wrapper::_Enable_Triangle_Draw(_Is_Triangle_Draw_Enabled());
	unsigned node_id;

	if (overlapping_vertex_count > 65535U || overlapping_polygon_count > 65535U / 3U) {
		// Keep the same global depth sort, but retain node-local 16-bit indices.
		// Only oversized pools use this path; ordinary batches keep one VB/IB.
		TempIndexStruct* tris = Get_Temp_Index_Array(overlapping_polygon_count);
		float* depths = Get_Polygon_Z_Array(overlapping_polygon_count);
		unsigned polygon_offset = 0;
		for (node_id=0; node_id<overlapping_node_count; ++node_id) {
			SortingNodeStruct* state = overlapping_nodes[node_id];
			SortingVertexBufferClass* vb = static_cast<SortingVertexBufferClass*>(state->sorting_state.vertex_buffer);
			SortingIndexBufferClass* ib = static_cast<SortingIndexBufferClass*>(state->sorting_state.index_buffer);
			const VertexFormatXYZNDUV2* vertices = vb->VertexBuffer + state->sorting_state.vba_offset +
				state->sorting_state.index_base_offset + state->min_vertex_index;
			const unsigned short* indices = ib->index_buffer + state->sorting_state.iba_offset + state->start_index;
			float* vertex_depths = Get_Vertex_Z_Array(state->vertex_count);
			Matrix4 transform;
			Matrix4::Multiply(state->sorting_state.view.Transpose(), state->sorting_state.world.Transpose(), &transform);
			for (unsigned v=0; v<state->vertex_count; ++v) {
				vertex_depths[v] = transform[2][0]*vertices[v].x + transform[2][1]*vertices[v].y +
					transform[2][2]*vertices[v].z + transform[2][3];
			}
			for (unsigned p=0; p<state->polygon_count; ++p) {
				ShortVectorIStruct tri(indices[p*3]-state->min_vertex_index,
					indices[p*3+1]-state->min_vertex_index, indices[p*3+2]-state->min_vertex_index);
				tris[polygon_offset] = TempIndexStruct(tri, node_id);
				depths[polygon_offset++] = (vertex_depths[tri.i]+vertex_depths[tri.j]+vertex_depths[tri.k])/3.0f;
			}
		}
#if defined(RENEGADE_VITA_PORT)
		Depth_Sort(tris, depths, overlapping_polygon_count);
#else
		Sort<TempIndexStruct,float>(tris, depths, overlapping_polygon_count);
#endif
		for (unsigned first=0; first<overlapping_polygon_count;) {
			node_id = tris[first].idx;
			unsigned end = first+1;
			while (end<overlapping_polygon_count && tris[end].idx==node_id && end-first<65535U/3U) ++end;
			SortingNodeStruct* state = overlapping_nodes[node_id];
			DynamicVBAccessClass vb(BUFFER_TYPE_DYNAMIC_DX8, dynamic_fvf_type, state->vertex_count);
			{
				DynamicVBAccessClass::WriteLockClass lock(&vb);
				SortingVertexBufferClass* source = static_cast<SortingVertexBufferClass*>(state->sorting_state.vertex_buffer);
				const VertexFormatXYZNDUV2* vertices = source->VertexBuffer + state->sorting_state.vba_offset +
					state->sorting_state.index_base_offset + state->min_vertex_index;
				memcpy(lock.Get_Formatted_Vertex_Array(), vertices, sizeof(*vertices)*state->vertex_count);
			}
			DynamicIBAccessClass ib(BUFFER_TYPE_DYNAMIC_DX8, (end-first)*3);
			{
				DynamicIBAccessClass::WriteLockClass lock(&ib);
				ShortVectorIStruct* indices = reinterpret_cast<ShortVectorIStruct*>(lock.Get_Index_Array());
				for (unsigned p=first; p<end; ++p) indices[p-first] = tris[p].tri;
			}
			DX8Wrapper::Set_Vertex_Buffer(vb);
			DX8Wrapper::Set_Index_Buffer(ib, 0);
			Apply_Render_State(state->sorting_state);
			DX8Wrapper::Draw_Triangles(0, end-first, 0, state->vertex_count);
			first = end;
		}
	} else {

	SNAPSHOT_SAY(("SortingSystem - Flush \n"));

	// Fill dynamic index buffer with sorting index buffer vertices
	unsigned * node_id_array=Get_Node_Id_Array(overlapping_polygon_count);
	float* polygon_z_array=Get_Polygon_Z_Array(overlapping_polygon_count);
	ShortVectorIStruct* polygon_idx_array=(ShortVectorIStruct*)Get_Polygon_Index_Array(overlapping_polygon_count);

	DynamicVBAccessClass dyn_vb_access(BUFFER_TYPE_DYNAMIC_DX8,dynamic_fvf_type,overlapping_vertex_count);
	{
		DynamicVBAccessClass::WriteLockClass lock(&dyn_vb_access);
		VertexFormatXYZNDUV2* dest_verts=lock.Get_Formatted_Vertex_Array();

		unsigned polygon_array_offset=0;
		unsigned vertex_array_offset=0;
		for (node_id=0;node_id<overlapping_node_count;++node_id) {
			SortingNodeStruct* state=overlapping_nodes[node_id];
			float* vertex_z_array=Get_Vertex_Z_Array(state->vertex_count);

			VertexFormatXYZNDUV2* src_verts=NULL;
			SortingVertexBufferClass* vertex_buffer=static_cast<SortingVertexBufferClass*>(state->sorting_state.vertex_buffer);
			WWASSERT(vertex_buffer);
			src_verts=vertex_buffer->VertexBuffer;
			WWASSERT(src_verts);
			src_verts+=state->sorting_state.vba_offset;
			src_verts+=state->sorting_state.index_base_offset;
			src_verts+=state->min_vertex_index;

			Matrix4 mtx;
			Matrix4::Multiply(state->sorting_state.view.Transpose(),
				state->sorting_state.world.Transpose(), &mtx);
			for (unsigned i=0;i<state->vertex_count;++i,++src_verts) {
				vertex_z_array[i] = (mtx[2][0] * src_verts->x + mtx[2][1] * src_verts->y + mtx[2][2] * src_verts->z + mtx[2][3]);

				//
				// If you have a crash in here and "dest_verts" points to illegal memory area,
				// it is because D3D is in illegal state, and the only known cure is rebooting.
				// This illegal state is usually caused by Quake3-engine powered games such as MOHAA.

				*dest_verts++=*src_verts;
			}

			unsigned short* indices=NULL;
			SortingIndexBufferClass* index_buffer=static_cast<SortingIndexBufferClass*>(state->sorting_state.index_buffer);
			WWASSERT(index_buffer);
			indices=index_buffer->index_buffer;
			WWASSERT(indices);
			indices+=state->start_index;
			indices+=state->sorting_state.iba_offset;

			for (unsigned i=0;i<state->polygon_count;++i) {
				unsigned short idx1=indices[i*3]-state->min_vertex_index;
				unsigned short idx2=indices[i*3+1]-state->min_vertex_index;
				unsigned short idx3=indices[i*3+2]-state->min_vertex_index;
				WWASSERT(idx1<state->vertex_count);
				WWASSERT(idx2<state->vertex_count);
				WWASSERT(idx3<state->vertex_count);
				float z1=vertex_z_array[idx1];
				float z2=vertex_z_array[idx2];
				float z3=vertex_z_array[idx3];
				float z=(z1+z2+z3)/3.0f;
				unsigned array_index=i+polygon_array_offset;
				WWASSERT(array_index<overlapping_polygon_count);
				polygon_z_array[array_index]=z;
				node_id_array[array_index]=node_id;
				polygon_idx_array[array_index]=ShortVectorIStruct(
					idx1+vertex_array_offset,
					idx2+vertex_array_offset,
					idx3+vertex_array_offset);
			}

			state->min_vertex_index=vertex_array_offset;

			polygon_array_offset+=state->polygon_count;
			vertex_array_offset+=state->vertex_count;

		}
	}

	TempIndexStruct* tis=Get_Temp_Index_Array(overlapping_polygon_count);
	for (unsigned a=0;a<overlapping_polygon_count;++a) {
		tis[a]=TempIndexStruct(polygon_idx_array[a],node_id_array[a]);
	}
#if defined(RENEGADE_VITA_PORT)
	Depth_Sort(tis,polygon_z_array,overlapping_polygon_count);
#else
	Sort<TempIndexStruct,float>(tis,polygon_z_array,overlapping_polygon_count);
#endif

	DynamicIBAccessClass dyn_ib_access(BUFFER_TYPE_DYNAMIC_DX8,overlapping_polygon_count*3);
	{
		DynamicIBAccessClass::WriteLockClass lock(&dyn_ib_access);
		ShortVectorIStruct* sorted_polygon_index_array=(ShortVectorIStruct*)lock.Get_Index_Array();

		for (unsigned a=0;a<overlapping_polygon_count;++a) {
			sorted_polygon_index_array[a]=tis[a].tri;
		}
	}

	// Set index buffer and render!

	DX8Wrapper::Set_Index_Buffer(dyn_ib_access,0); // Override with this buffer (do something to prevent need for this!)
	DX8Wrapper::Set_Vertex_Buffer(dyn_vb_access); // Override with this buffer (do something to prevent need for this!)

	DX8Wrapper::Apply_Render_State_Changes();

	unsigned count_to_render=1;
	unsigned start_index=0;
	node_id=tis[0].idx;
#if defined(RENEGADE_VITA_PORT)
	// Each node's vertices occupy their own range of the shared dynamic VB
	// and the indices are absolute, so a merged run draws with the union of
	// its nodes' vertex ranges.
	SortingNodeStruct* run_state=overlapping_nodes[node_id];
	unsigned run_min=run_state->min_vertex_index;
	unsigned run_end=run_min+run_state->vertex_count;
	for (unsigned i=1;i<overlapping_polygon_count;++i) {
		if (node_id!=tis[i].idx) {
			node_id=tis[i].idx;
			SortingNodeStruct* state=overlapping_nodes[node_id];
			if (Same_Draw_State(run_state->sorting_state,state->sorting_state)) {
				if (state->min_vertex_index<run_min) run_min=state->min_vertex_index;
				if (state->min_vertex_index+state->vertex_count>run_end)
					run_end=state->min_vertex_index+state->vertex_count;
			} else {
				Apply_Render_State(run_state->sorting_state);
				DX8Wrapper::Draw_Triangles(
					start_index*3,
					count_to_render,
					run_min,
					run_end-run_min);
				count_to_render=0;
				start_index=i;
				run_state=state;
				run_min=state->min_vertex_index;
				run_end=run_min+state->vertex_count;
			}
		}
		count_to_render++;
	}
	if (count_to_render) {
		Apply_Render_State(run_state->sorting_state);
		DX8Wrapper::Draw_Triangles(
			start_index*3,
			count_to_render,
			run_min,
			run_end-run_min);
	}
	// Leave the wrapper in the state of the last node, as the unmerged loop
	// does.
	if (overlapping_nodes[node_id]!=run_state) {
		Apply_Render_State(overlapping_nodes[node_id]->sorting_state);
	}
#else
	for (unsigned i=1;i<overlapping_polygon_count;++i) {
		if (node_id!=tis[i].idx) {
			SortingNodeStruct* state=overlapping_nodes[node_id];
			Apply_Render_State(state->sorting_state);

			DX8Wrapper::Draw_Triangles(
				start_index*3,
				count_to_render,
				state->min_vertex_index,
				state->vertex_count);

			count_to_render=0;
			start_index=i;
			node_id=tis[i].idx;
		}
		count_to_render++;
	}

	// Render any remaining polygons...
	if (count_to_render) {
		SortingNodeStruct* state=overlapping_nodes[node_id];
		Apply_Render_State(state->sorting_state);

		DX8Wrapper::Draw_Triangles(
			start_index*3,
			count_to_render,
			state->min_vertex_index,
			state->vertex_count);
	}
#endif

	}
	// Release all references and return nodes back to the clean list for the frame...
	for (node_id=0;node_id<overlapping_node_count;++node_id) {
		SortingNodeStruct* state=overlapping_nodes[node_id];
		Release_Refs(state);
		clean_list.Add_Head(state);
	}
	overlapping_node_count=0;
	overlapping_polygon_count=0;
	overlapping_vertex_count=0;
	overlapping_nodes.Delete_All(false);

	DX8Wrapper::_Enable_Triangle_Draw(enable_triangle_draw);
	SNAPSHOT_SAY(("SortingSystem - Done flushing\n"));

}

// ----------------------------------------------------------------------------

void SortingRendererClass::Flush()
{
	WWPROFILE("SortingRenderer::Flush");
	Matrix4 old_view;
	Matrix4 old_world;
	DX8Wrapper::Get_Transform(D3DTS_VIEW,old_view);
	DX8Wrapper::Get_Transform(D3DTS_WORLD,old_world);

	while (SortingNodeStruct* state=sorted_list.Head()) {
		state->Remove();
		
		if ((state->sorting_state.index_buffer_type==BUFFER_TYPE_SORTING || state->sorting_state.index_buffer_type==BUFFER_TYPE_DYNAMIC_SORTING) &&
			(state->sorting_state.vertex_buffer_type==BUFFER_TYPE_SORTING || state->sorting_state.vertex_buffer_type==BUFFER_TYPE_DYNAMIC_SORTING)) {
			Insert_To_Sorting_Pool(state);
		}
		else {
			DX8Wrapper::Set_Render_State(state->sorting_state);
			DX8Wrapper::Draw_Triangles(state->start_index,state->polygon_count,state->min_vertex_index,state->vertex_count);
			DX8Wrapper::Release_Render_State();
			Release_Refs(state);
			clean_list.Add_Head(state);
		}
	}

	Flush_Sorting_Pool();

	DX8Wrapper::Set_Index_Buffer(0,0);
	DX8Wrapper::Set_Vertex_Buffer(0);
	total_sorting_vertices=0;

	DynamicIBAccessClass::_Reset(false);
	DynamicVBAccessClass::_Reset(false);


	DX8Wrapper::Set_Transform(D3DTS_VIEW,old_view);
	DX8Wrapper::Set_Transform(D3DTS_WORLD,old_world);

}

// ----------------------------------------------------------------------------

void SortingRendererClass::Deinit()
{
	overlapping_nodes.Delete_All();
	overlapping_nodes.Resize(0);
	SortingNodeStruct *head = NULL;

	//
	//	Flush the sorted list
	//
	while ((head = sorted_list.Head ()) != NULL) {
		sorted_list.Remove_Head ();
		Release_Refs(head);
		delete head;
	}

	//
	//	Flush the clean list
	//
	while ((head = clean_list.Head ()) != NULL) {
		clean_list.Remove_Head ();
		delete head;
	}

	delete[] vertex_z_array;
	vertex_z_array=NULL;
	vertex_z_array_count=0;
	delete[] polygon_z_array;
	polygon_z_array=NULL;
	polygon_z_array_count=0;
	delete[] node_id_array;
	node_id_array=NULL;
	node_id_array_count=0;
	delete[] sorted_node_id_array;
	sorted_node_id_array=NULL;
	sorted_node_id_array_count=0;
	delete[] polygon_index_array;
	polygon_index_array=NULL;
	polygon_index_array_count=0;
	delete[] temp_index_array;
	temp_index_array=NULL;
	temp_index_array_count=0;
#if defined(RENEGADE_VITA_PORT)
	Release_Radix_Arrays();
#endif
}
