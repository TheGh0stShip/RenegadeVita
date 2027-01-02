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
 *                 Project Name : WWPhys                                                       *
 *                                                                                             *
 *                     $Archive:: /Commando/Code/wwphys/physaabtreecull.cpp                   $*
 *                                                                                             *
 *                       Author:: Greg Hjelstrom                                               *
 *                                                                                             *
 *                     $Modtime:: 5/05/01 5:14p                                               $*
 *                                                                                             *
 *                    $Revision:: 23                                                          $*
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */


#include "physaabtreecull.h"
#include "pscene.h"
#include "physcoltest.h"
#include "physinttest.h"
#include "wwstring.h"


/*
** Static members of PhysAABTreeCullClass
*/
bool	PhysAABTreeCullClass::_HierarchicalVisCullingEnabled = true;


/*
** PhysAABTreeCullClass is a derived AABTree which assumes it contains PhysClasses
** these two functions encapsulate some typecasting which happens in a lot 
** of places...
*/
inline PhysClass * get_first_object(AABTreeNodeClass * node)
{
	return (PhysClass *)(node->Object);		
}

inline PhysClass * get_next_object(PhysClass * tile)
{
	return (PhysClass *)(((AABTreeLinkClass *)tile->Get_Cull_Link())->NextObject);
}



/*
** Implementation of PhysAABTreeCullClass
*/
PhysAABTreeCullClass::PhysAABTreeCullClass(PhysicsSceneClass * pscene) :
	Scene(pscene)
{
}

PhysAABTreeCullClass::~PhysAABTreeCullClass(void)
{
}

bool PhysAABTreeCullClass::Verify(StringClass & error_report)
{
	return Verify_Recursive(RootNode,error_report);
}


/*
** A ray whose answer is known has no use for a plain mesh. A model with parts still sees it,
** to bring its pose up to date.
*/
static inline bool Has_Pose(PhysClass * obj)
{
	RenderObjClass * model = obj->Peek_Model();
	return model != NULL && model->Class_ID() != RenderObjClass::CLASSID_MESH;
}


/*
** Whether the ray reaches the first box before the second. Only the order of the search
** depends on it.
*/
static inline bool Is_Nearer(const AABoxClass & first,const AABoxClass & second,const Vector3 & dir)
{
	const Vector3 center = first.Center - second.Center;
	const Vector3 extent = first.Extent - second.Extent;
	return Vector3::Dot_Product(center,dir) < WWMath::Fabs(dir.X)*extent.X +
				WWMath::Fabs(dir.Y)*extent.Y + WWMath::Fabs(dir.Z)*extent.Z;
}


static inline bool Cast_Node_Objects(PhysicsSceneClass *scene,AABTreeNodeClass *node,
	PhysRayCollisionTestClass &raytest)
{
	bool res = false;
	if (node->Object) {
		for (PhysClass *obj = get_first_object(node); obj; obj = get_next_object(obj)) {
			if (scene->Do_Groups_Collide(obj->Get_Collision_Group(),raytest.CollisionGroup) &&
				!obj->Is_Ignore_Me() && (!raytest.Is_Enough() || Has_Pose(obj))) {
				res |= obj->Cast_Ray(raytest);
			}
		}
	}
	return res;
}

// The caller has already tested this node against the entire weather ray.
// Child boxes are fixed and Cull_Box does not depend on the current hit.
// Only order two intersecting children. Walk a lone child without recursing.
static bool Cast_Weather_Node(PhysicsSceneClass *scene,AABTreeNodeClass *node,
	PhysRayCollisionTestClass &raytest)
{
	bool res = false;
	for (;;) {
		res |= Cast_Node_Objects(scene,node,raytest);
		AABTreeNodeClass *back = node->Back;
		AABTreeNodeClass *front = node->Front;
		if (back && raytest.Cull_Box(back->Box)) back = NULL;
		if (front && raytest.Cull_Box(front->Box)) front = NULL;
		if (!back || !front) {
			node = back ? back : front;
			if (!node) return res;
			continue;
		}

		if (Is_Nearer(front->Box,back->Box,raytest.Ray.Get_Dir())) {
			const float before = raytest.Result->Fraction;
			res |= Cast_Weather_Node(scene,front,raytest);
			const float nearest = raytest.Result->Fraction;
			if (nearest < before) {
				// The original back-first order wins ties. Restore the exact
				// fraction if no hit replaced the temporarily wider limit.
				const float limit = nextafterf(nearest,1.0f);
				raytest.Result->Fraction = limit;
				res |= Cast_Weather_Node(scene,back,raytest);
				if (raytest.Result->Fraction == limit) raytest.Result->Fraction = nearest;
				return res;
			}
			node = back;
		} else {
			res |= Cast_Weather_Node(scene,back,raytest);
			node = front;
		}
	}
}

bool PhysAABTreeCullClass::Cast_Ray_Recursive
(
	AABTreeNodeClass *				node,
	PhysRayCollisionTestClass &	raytest
)
{
	if (raytest.NearestFirst) {
		return !raytest.Cull_Box(node->Box) && Cast_Weather_Node(Scene,node,raytest);
	}
	// Preserve object, back, front order, including ties and pose refreshes.
	// Only descend recursively when a sibling remains to be visited.
	bool res = false;
	while (node && !CollisionMath::Segment_Outside(node->Box,raytest.Ray)) {
		res |= Cast_Node_Objects(Scene,node,raytest);
		if (node->Front && node->Back) res |= Cast_Ray_Recursive(node->Back,raytest);
		node = node->Front ? node->Front : node->Back;
	}
	return res;
}


static inline bool Cast_Object(PhysClass *obj,PhysAABoxCollisionTestClass &boxtest)
{
	return obj->Cast_AABox(boxtest);
}

static inline bool Cast_Object(PhysClass *obj,PhysOBBoxCollisionTestClass &boxtest)
{
	return obj->Cast_OBBox(boxtest);
}


/*
** The comparisons of AABoxCollisionTestClass::Cull and OBBoxCollisionTestClass::Cull, one axis
** at a time. A cast never moves the sweep it was given: the meshes shift a copy of the test.
*/
template<class BoxTest>
static inline bool Sweep_Misses(const BoxTest &boxtest,const AABoxClass &box)
{
	return	(boxtest.SweepMin.X > box.Center.X + box.Extent.X) ||
				(boxtest.SweepMax.X < box.Center.X - box.Extent.X) ||
				(boxtest.SweepMin.Y > box.Center.Y + box.Extent.Y) ||
				(boxtest.SweepMax.Y < box.Center.Y - box.Extent.Y) ||
				(boxtest.SweepMin.Z > box.Center.Z + box.Extent.Z) ||
				(boxtest.SweepMax.Z < box.Center.Z - box.Extent.Z);
}


/*
** The caller has already found that the sweep reaches this node. Objects, back, front is the
** original order and decides ties. A cast may bring a pose up to date and relink an object, which
** can widen a box, so front is tested only once back is done. Only back needs a call of its own.
*/
template<class BoxTest>
static bool Cast_Box_Node(PhysicsSceneClass *scene,AABTreeNodeClass *node,BoxTest &boxtest)
{
	bool res = false;
	for (;;) {
		if (node->Object) {
			for (PhysClass *obj = get_first_object(node); obj; obj = get_next_object(obj)) {
				if (scene->Do_Groups_Collide(obj->Get_Collision_Group(),boxtest.CollisionGroup) &&
					!obj->Is_Ignore_Me()) {
					res |= Cast_Object(obj,boxtest);
				}
			}
		}
		AABTreeNodeClass *back = node->Back;
		if (back && !Sweep_Misses(boxtest,back->Box)) {
			res |= Cast_Box_Node(scene,back,boxtest);
		}
		node = node->Front;
		if (!node || Sweep_Misses(boxtest,node->Box)) return res;
	}
}


bool PhysAABTreeCullClass::Cast_AABox_Recursive
(
	AABTreeNodeClass *					node,
	PhysAABoxCollisionTestClass &		boxtest
)
{
	return !Sweep_Misses(boxtest,node->Box) && Cast_Box_Node(Scene,node,boxtest);
}

bool PhysAABTreeCullClass::Cast_OBBox_Recursive
(
	AABTreeNodeClass *					node,
	PhysOBBoxCollisionTestClass &		boxtest
)
{
	return !Sweep_Misses(boxtest,node->Box) && Cast_Box_Node(Scene,node,boxtest);
}

bool PhysAABTreeCullClass::Intersection_Test(PhysAABoxIntersectionTestClass & boxtest)
{
	Reset_Collection();
	Collect_Objects(boxtest.Box);
	
	PhysClass * obj = Get_First_Collected_Object();
	while (obj != NULL) {

		if (	Scene->Do_Groups_Collide(obj->Get_Collision_Group(),boxtest.CollisionGroup) && 
				!obj->Is_Ignore_Me()	) {
			if (obj->Intersection_Test(boxtest)) {
				return true;
			}
		}

		obj = Get_Next_Collected_Object(obj);
	}	

	return false;
}

bool PhysAABTreeCullClass::Intersection_Test(PhysOBBoxIntersectionTestClass & boxtest)
{
	Reset_Collection();
	Collect_Objects(boxtest.BoundingBox);

	PhysClass * obj = Get_First_Collected_Object();
	while (obj != NULL) {

		if (	Scene->Do_Groups_Collide(obj->Get_Collision_Group(),boxtest.CollisionGroup) && 
				!obj->Is_Ignore_Me()	) {
			if (obj->Intersection_Test(boxtest)) {
				return true;
			}
		}

		obj = Get_Next_Collected_Object(obj);
	}	

	return false;
}

bool PhysAABTreeCullClass::Intersection_Test(PhysMeshIntersectionTestClass & meshtest)
{
	Reset_Collection();
	Collect_Objects(meshtest.BoundingBox);
	
	PhysClass * obj = Get_First_Collected_Object();
	while (obj != NULL) {

		if (	Scene->Do_Groups_Collide(obj->Get_Collision_Group(),meshtest.CollisionGroup) && 
				!obj->Is_Ignore_Me()	) {
			if (obj->Intersection_Test(meshtest)) {
				return true;
			}
		}

		obj = Get_Next_Collected_Object(obj);
	}	

	return false;
}


bool PhysAABTreeCullClass::Verify_Recursive(AABTreeNodeClass * node,StringClass & error_report)
{
	/*
	** Test any objects in this node
	*/
	bool res = true;
	StringClass working;
	if (node->Object) {
		PhysClass * obj = get_first_object(node);
		while (obj) {

			const AABoxClass & box = node->Box;
			const AABoxClass & box2 = obj->Get_Cull_Box();
			bool outside = false;

			Vector3 dc;
			Vector3::Subtract(box.Center,box2.Center,&dc);

			if (box.Extent.X + box2.Extent.X < WWMath::Fabs(dc.X)) outside = true;
			if (box.Extent.Y + box2.Extent.Y < WWMath::Fabs(dc.Y)) outside = true;
			if (box.Extent.Z + box2.Extent.Z < WWMath::Fabs(dc.Z)) outside = true;

			if (	(dc.X + box2.Extent.X <= box.Extent.X + WWMATH_EPSILON)&
					(dc.Y + box2.Extent.Y <= box.Extent.Y + WWMATH_EPSILON) &&
					(dc.Z + box2.Extent.Z <= box.Extent.Z + WWMATH_EPSILON) &&
					(dc.X - box2.Extent.X >= -box.Extent.X - WWMATH_EPSILON) &&
					(dc.Y - box2.Extent.Y >= -box.Extent.Y - WWMATH_EPSILON) &&
					(dc.Z - box2.Extent.Z >= -box.Extent.Z - WWMATH_EPSILON)) 
			{
				outside = false;
			} else {
				outside = true;
			}

			if (	outside ) { //CollisionMath::Overlap_Test(node->Box,obj->Get_Cull_Box()) != CollisionMath::INSIDE) {
				//CollisionMath::Overlap_Test(node->Box,obj->Get_Cull_Box());
				working.Format("Node %d doesn't contain object: %s\r\n",node->Index,obj->Peek_Model()->Get_Name());
				error_report += working;
				res = false;
			}
			obj = get_next_object(obj);
		}
	}

	/*
	** If it wasn't culled, collision test on to the children
	*/
	if (node->Back) {
		res &= Verify_Recursive(node->Back,error_report);
	}
	if (node->Front) {
		res &= Verify_Recursive(node->Front,error_report);
	}

	return res;
}
