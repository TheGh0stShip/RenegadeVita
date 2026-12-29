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
 *                 Project Name : WW3D                                                         *
 *                                                                                             *
 *                     $Archive:: /VSS_Sync/ww3d2/coltest.h                                   $*
 *                                                                                             *
 *                       Author:: Greg Hjelstrom                                               *
 *                                                                                             *
 *                     $Modtime:: 9/12/01 10:01p                                              $*
 *                                                                                             *
 *                    $Revision:: 4                                                           $*
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */


#if defined(_MSC_VER)
#pragma once
#endif

#ifndef COLTEST_H
#define COLTEST_H

#include "always.h"
#include "castres.h"
#include "lineseg.h"
#include "aabox.h"
#include "obbox.h"
#include "tri.h"
#include "colmath.h"
#include "coltype.h"

class RenderObjClass;


/////////////////////////////////////////////////////////////////////////////////////////////////////////////
// CollisionTestClass
// 
// Each type of collision test will have an associated class which
// ties together all of the information necessary for the test.  
// These classes also provide a perfect place to add any information
// which can be pre-calculated.
//
// The base class: CollisionTestClass simply contains a pointer to
// the user's CastResultStruct which will contain the results of
// the collision test.  I store a pointer to a result structure
// because in some cases, new CollisionTestClasses are created in
// the process of checking (e.g. if the test needs to be transformed
// into another coordinate system) and I did not want to be 
// constantly copying the result structure around.  So, the user
// must allocate a result structure (usually on the stack) and keep it 
// until the CollisionTestClass is discarded.
//
// Every CollisionTestClass should have the following functions:
//
//		bool Cull(const Vector3 & min,const Vector3 & max);
//		bool Cull(const AABoxClass & box);
//		bool Cast_To_Triangle(const TriClass & tri);
//
// These are not virtual because I don't want to pay the price of virtual function
// calls at the point in the code where these are used.  It may be possible to 
// write template functions if we use these exact function prototpyes for all 
// collision test classes though.
//
//
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
class CollisionTestClass
{
public:
	CollisionTestClass(CastResultStruct * res,int collision_type);
	CollisionTestClass(const CollisionTestClass & that);

public:
	CastResultStruct *			Result;
	int								CollisionType; 
	RenderObjClass *				CollidedRenderObj;		
};


inline CollisionTestClass::CollisionTestClass(CastResultStruct * res,int collision_type) :
	Result(res),
	CollisionType(collision_type),
	CollidedRenderObj(NULL)
{
}

inline CollisionTestClass::CollisionTestClass(const CollisionTestClass & that) :
	Result(that.Result),
	CollisionType(that.CollisionType),
	CollidedRenderObj(that.CollidedRenderObj)
{
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////
// RayCollisionTestClass
// 
// Contains a linesegment to be tested and of course the inherited
// pointer to a CollisionStruct for the result
//
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
** Shorter ways through the ray casts that give the same answer. They are chosen once at the start,
** see port/platform/renegade_ray_options.h.
*/
enum
{
	RAY_OPTION_SIGHT_ENDS	= 0x01,		// a sight check is settled by a wall in front of its target
	RAY_OPTION_LAMP_ENDS		= 0x02,		// a lamp is covered by the first thing in front of it
	RAY_OPTION_WHEEL_RAYS	= 0x04,		// a wheel update collects no region, its rays never use one
	RAY_OPTIONS_ALL			= 0x07,
};
extern unsigned int g_renegade_ray_options;

class RayCollisionTestClass : public CollisionTestClass
{
public:
	
	RayCollisionTestClass(const LineSegClass & ray,CastResultStruct * res,int collision_type = COLLISION_TYPE_0,bool ignore_translucent_meshes=false);
	RayCollisionTestClass(const RayCollisionTestClass & raytest,const Matrix3D & tm);
		
	bool Cull(const Vector3 & min,const Vector3 & max);
	bool Cull(const AABoxClass & box);
	bool Cast_To_Triangle(const TriClass & tri);

	/*
	** Some callers only ask whether the way is free. For them any hit before EnoughBelow
	** settles the answer, and the nearest hit is then not known. 0 always finds the nearest.
	*/
	bool Is_Enough(void) const				{ return Result->Fraction < EnoughBelow; }

	/*
	** Where the ray enters a box, as a fraction of its length and less an allowance of two
	** centimetres. 1 when it misses the box, 0 when it starts in the box or next to it.
	*/
	float Entry_Fraction(const Vector3 & min,const Vector3 & max) const;

	/*
	** The same culling for volumes that hold the tested triangles themselves. A triangle
	** only counts when it is hit before Result->Fraction, so the part of the ray behind the
	** nearest hit so far cannot change the result.
	*/
	bool Cull_Geometry(const Vector3 & min,const Vector3 & max);
	bool Cull_Geometry(const Vector3 & center,float radius) const;

	/*
	** The answer of Cull for a box, with the separating axes first.
	*/
	bool Cull_Box(const AABoxClass & box) const	{ return Cull_Whole_Ray(box.Center,box.Extent); }

	// For repeated tests of fixed boxes against one unchanged segment.
	// Keep the cache on the caller's stack, outside every collision object.
	class BoxSweep
	{
	public:
		explicit BoxSweep(const RayCollisionTestClass &test) : Test(test)
		{
			const Vector3 &move = Test.Ray.Get_DP();
			for (int i = 0; i < 3; ++i) {
				Low[i] = WWMath::Min(move[i],0.0f);
				High[i] = WWMath::Max(move[i],0.0f);
			}
		}
		bool Cull(const AABoxClass &box) const
		{
			const Vector3 &extent = box.Extent;
			if (extent.X < 0 || extent.Y < 0 || extent.Z < 0) return Test.Cull_Box(box);
			const Vector3 offset = Test.Ray.Get_P0() - box.Center;
			// Both bounds are nonnegative. The extra comparison, on the
			// opposite side from offset, cannot separate the segment.
			const bool separated =
				offset.X > extent.X - Low.X || -offset.X > extent.X + High.X ||
				offset.Y > extent.Y - Low.Y || -offset.Y > extent.Y + High.Y ||
				offset.Z > extent.Z - Low.Z || -offset.Z > extent.Z + High.Z;
			return Test.Cull_After_Axes(box.Center,extent,offset,separated);
		}

	private:
		const RayCollisionTestClass &Test;
		Vector3 Low, High;
	};

public:

	LineSegClass 		Ray;
	bool IgnoreTranslucentMeshes;
	float					EnoughBelow;

private:

	float Useful_Fraction(void) const;
	bool Cull_Whole_Ray(const Vector3 & center,const Vector3 & extent) const;
	bool Cull_After_Axes(const Vector3 &center,const Vector3 &extent,Vector3 offset,bool separated) const;
	static bool Separated(float offset,float extent,float move);

	float					UsefulFor;			// the Result->Fraction that UsefulMove was made for
	bool					UsefulWhole;
	Vector3				UsefulMove;
	
	// not implemented
	RayCollisionTestClass(const RayCollisionTestClass &);
	RayCollisionTestClass & operator = (const RayCollisionTestClass &);

};


inline RayCollisionTestClass::RayCollisionTestClass(const LineSegClass & ray,CastResultStruct * res,int collision_type,bool ignore_translucent_meshes) :
	CollisionTestClass(res,collision_type),
	Ray(ray),
	IgnoreTranslucentMeshes(ignore_translucent_meshes),
	EnoughBelow(0.0f),
	UsefulFor(-1.0f)
{
}

inline RayCollisionTestClass::RayCollisionTestClass(const RayCollisionTestClass & raytest,const Matrix3D & tm) :
	CollisionTestClass(raytest),
	Ray(raytest.Ray,tm),
	IgnoreTranslucentMeshes(raytest.IgnoreTranslucentMeshes),
	EnoughBelow(raytest.EnoughBelow),
	UsefulFor(-1.0f)
{
}
		
inline bool RayCollisionTestClass::Cull(const Vector3 & min,const Vector3 & max) 
{ 
	return (CollisionMath::Overlap_Test(min,max,Ray) == CollisionMath::POS);
}

inline bool RayCollisionTestClass::Cull(const AABoxClass & box) 
{ 
	return (CollisionMath::Overlap_Test(box,Ray) == CollisionMath::POS);
}

inline float RayCollisionTestClass::Useful_Fraction(void) const
{
	/*
	** The allowance is far above the rounding of an intersection: 2 cm and a thousandth of
	** the ray.
	*/
	float length = Ray.Get_Length();
	if (Result->Fraction >= 1.0f || !(length > 0.0f)) return 1.0f;
	return WWMath::Min(Result->Fraction + 0.001f + 0.02f / length,1.0f);
}

inline bool RayCollisionTestClass::Separated(float offset,float extent,float move)
{
	return (offset > 0) ?	(offset > extent - WWMath::Min(move,0.0f)) :
									(-offset > extent + WWMath::Max(move,0.0f));
}

/*
** CollisionMath::Overlap_Test for a box and a line, with the separating axes first: the end
** points only matter once an axis separates. Every expression is the original one, so the
** answer is too.
*/
inline bool RayCollisionTestClass::Cull_Whole_Ray(const Vector3 & center,const Vector3 & extent) const
{
	const Vector3 & move = Ray.Get_DP();
	const Vector3 offset = Ray.Get_P0() - center;
	const bool separated = Separated(offset.X,extent.X,move.X) ||
		Separated(offset.Y,extent.Y,move.Y) || Separated(offset.Z,extent.Z,move.Z);
	return Cull_After_Axes(center,extent,offset,separated);
}

inline bool RayCollisionTestClass::Cull_After_Axes(const Vector3 &center,const Vector3 &extent,
	Vector3 offset,bool separated) const
{
	const Vector3 &dir = Ray.Get_Dir();
	if (	!separated &&
			!(WWMath::Fabs(dir.Y*offset.Z - dir.Z*offset.Y) > WWMath::Fabs(dir.Z*extent.Y) + WWMath::Fabs(dir.Y*extent.Z)) &&
			!(WWMath::Fabs(dir.Z*offset.X - dir.X*offset.Z) > WWMath::Fabs(dir.Z*extent.X) + WWMath::Fabs(dir.X*extent.Z)) &&
			!(WWMath::Fabs(dir.X*offset.Y - dir.Y*offset.X) > WWMath::Fabs(dir.Y*extent.X) + WWMath::Fabs(dir.X*extent.Y))	)
	{
		return false;
	}

	if (	WWMath::Fabs(offset.X) <= extent.X && WWMath::Fabs(offset.Y) <= extent.Y &&
			WWMath::Fabs(offset.Z) <= extent.Z	)
	{
		return false;
	}
	offset = Ray.Get_P1() - center;
	return !(	WWMath::Fabs(offset.X) <= extent.X && WWMath::Fabs(offset.Y) <= extent.Y &&
					WWMath::Fabs(offset.Z) <= extent.Z	);
}

inline bool RayCollisionTestClass::Cull_Geometry(const Vector3 & min,const Vector3 & max) 
{ 
	if (UsefulFor != Result->Fraction) {
		float fraction = Useful_Fraction();
		UsefulFor = Result->Fraction;
		UsefulWhole = (fraction >= 1.0f);
		UsefulMove = Ray.Get_DP();
		if (!UsefulWhole) UsefulMove *= fraction;
	}
	const Vector3 center = (max + min) * 0.5f;
	const Vector3 extent = (max - min) * 0.5f;

	/*
	** A triangle also accepts points a little outside its edges, the more the shorter the
	** edge. Its box does not hold those points. The original keeps such a box when the ray
	** touches it anywhere, so the part of the ray up to the hit has to miss it clearly.
	*/
	if (!UsefulWhole) {
		const float margin = 0.02f;
		const Vector3 offset = Ray.Get_P0() - center;
		if (	Separated(offset.X,extent.X + margin,UsefulMove.X) ||
				Separated(offset.Y,extent.Y + margin,UsefulMove.Y) ||
				Separated(offset.Z,extent.Z + margin,UsefulMove.Z)	)
		{
			return true;
		}
	}
	return Cull_Whole_Ray(center,extent);
}

inline bool RayCollisionTestClass::Cull_Geometry(const Vector3 & center,float radius) const
{ 
	Vector3 offset = center - Ray.Get_P0();
	float along = WWMath::Clamp(Vector3::Dot_Product(offset,Ray.Get_Dir()),0.0f,Ray.Get_Length() * Useful_Fraction());
	offset -= along * Ray.Get_Dir();
	return offset.Length2() > radius * radius;
}

inline float RayCollisionTestClass::Entry_Fraction(const Vector3 & min,const Vector3 & max) const
{
	float length = Ray.Get_Length();
	if (!(length > 0.0f)) return 0.0f;
	float enter = 0.0f;
	float leave = 1.0f;
	for (int axis=0; axis<3; axis++) {
		float start = Ray.Get_P0()[axis];
		float move = Ray.Get_DP()[axis];
		if (WWMath::Fabs(move) < 0.001f) {
			// along the box: only the axes that move can tell
			if (start < min[axis] - 0.01f || start > max[axis] + 0.01f) return 1.0f;
		} else {
			float t0 = (min[axis] - start) / move;
			float t1 = (max[axis] - start) / move;
			enter = WWMath::Max(enter,WWMath::Min(t0,t1));
			leave = WWMath::Min(leave,WWMath::Max(t0,t1));
		}
	}
	if (enter > leave) return 1.0f;
	return WWMath::Max(enter - 0.001f - 0.02f / length,0.0f);
}

inline bool RayCollisionTestClass::Cast_To_Triangle(const TriClass & tri) 
{
	return CollisionMath::Collide(Ray,tri,Result);
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////
// AABoxCollisionTestClass
// 
// Contains an Axis Aligned Box and a movement vector to be tested
// for collision.  Also adds Min and Max vectors both for the initial
// box and for the volume swept out by the box.
//
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
class AABoxCollisionTestClass : public CollisionTestClass
{
public:
	
	AABoxCollisionTestClass(const AABoxClass & aabox,const Vector3 & move,CastResultStruct * res,int collision_type = COLLISION_TYPE_0);
	AABoxCollisionTestClass(const AABoxCollisionTestClass & that);

	enum ROTATION_TYPE 
	{
		ROTATE_NONE = 0,
		ROTATE_Z90,
		ROTATE_Z180,
		ROTATE_Z270
	};

	bool							Cull(const Vector3 & min,const Vector3 & max);
	bool							Cull(const AABoxClass & box);
	bool							Cast_To_Triangle(const TriClass & tri);

	void							Translate(const Vector3 & translation);
	void							Rotate(ROTATION_TYPE rotation);
	void							Transform(const Matrix3D & tm);

public:

	AABoxClass					Box;
	Vector3						Move;

	Vector3						SweepMin;
	Vector3						SweepMax;

private:
	
	// not implemented
	AABoxCollisionTestClass & operator = (const AABoxCollisionTestClass &);

};


inline void AABoxCollisionTestClass::Translate(const Vector3 & translation)
{
	// translate the test by the desired translation vector
	Box.Center += translation;
	SweepMin += translation;
	SweepMax += translation;
}
	
inline bool AABoxCollisionTestClass::Cull(const Vector3 & min,const Vector3 & max) 
{ 
	if ((SweepMin.X > max.X) || (SweepMax.X < min.X)) {
		return true;
	}

	if ((SweepMin.Y > max.Y) || (SweepMax.Y < min.Y)) {
		return true;
	}

	if ((SweepMin.Z > max.Z) || (SweepMax.Z < min.Z)) {
		return true;
	}
	return false;
}

inline bool AABoxCollisionTestClass::Cast_To_Triangle(const TriClass & tri) 
{
	return CollisionMath::Collide(Box,Move,tri,Result);
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////
// OBBoxCollisionTestClass
// 
// Contains an Oriented Bounding Box and a movement vector to be tested
// for collision.  Also adds Min and Max vectors (axis aligned box) 
// both for the initial box and for the volume swept out by the box.
//
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
class OBBoxCollisionTestClass : public CollisionTestClass
{
public:

	OBBoxCollisionTestClass(const OBBoxClass & obbox,const Vector3 & move,CastResultStruct * res,int type = COLLISION_TYPE_0);
	OBBoxCollisionTestClass(const OBBoxCollisionTestClass & that);
	OBBoxCollisionTestClass(const OBBoxCollisionTestClass & that,const Matrix3D & tm);
	OBBoxCollisionTestClass(const AABoxCollisionTestClass & that,const Matrix3D & tm);
	
	bool Cull(const Vector3 & min,const Vector3 & max);
	bool Cull(const AABoxClass & box);
	bool Cast_To_Triangle(const TriClass & tri);

public:

	OBBoxClass	 				Box;
	Vector3						Move;
	Vector3						SweepMin;
	Vector3						SweepMax;

private:
	// not implemented
	OBBoxCollisionTestClass & operator = (const OBBoxCollisionTestClass &);
};


inline bool OBBoxCollisionTestClass::Cull(const Vector3 & min,const Vector3 & max) 
{ 
	if ((SweepMin.X > max.X) || (SweepMax.X < min.X)) {
		return true;
	}

	if ((SweepMin.Y > max.Y) || (SweepMax.Y < min.Y)) {
		return true;
	}

	if ((SweepMin.Z > max.Z) || (SweepMax.Z < min.Z)) {
		return true;
	}
	return false;
}

inline bool OBBoxCollisionTestClass::Cast_To_Triangle(const TriClass & tri) 
{
	return CollisionMath::Collide(Box,Move,tri,Vector3(0,0,0),Result);
}


#endif