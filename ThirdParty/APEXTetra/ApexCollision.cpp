//
// Redistribution and use in source and binary forms, with or without
// modification, are permitted provided that the following conditions
// are met:
//  * Redistributions of source code must retain the above copyright
//    notice, this list of conditions and the following disclaimer.
//  * Redistributions in binary form must reproduce the above copyright
//    notice, this list of conditions and the following disclaimer in the
//    documentation and/or other materials provided with the distribution.
//  * Neither the name of NVIDIA CORPORATION nor the names of its
//    contributors may be used to endorse or promote products derived
//    from this software without specific prior written permission.
//
// THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS ``AS IS'' AND ANY
// EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
// IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
// PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL THE COPYRIGHT OWNER OR
// CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
// EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
// PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
// PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
// OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
// (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
// OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
//
// Copyright (c) 2018 NVIDIA Corporation. All rights reserved.



#include "AuthoringFoundation.h"
#include "ApexCollision.h"

namespace nvidia
{
namespace apex
{

float APEX_pointTriangleSqrDst(const Triangle& triangle, const PxVec3& position)
{
	PxVec3 d1 = triangle.v1 - triangle.v0;
	PxVec3 d2 = triangle.v2 - triangle.v0;
	PxVec3 pp1 = position - triangle.v0;
	float a = d1.dot(d1);
	float b = d2.dot(d1);
	float c = pp1.dot(d1);
	float d = b;
	float e = d2.dot(d2);
	float f = pp1.dot(d2);
	float det = a * e - b * d;
	if (det != 0.0f)
	{
		float s = (c * e - b * f) / det;
		float t = (a * f - c * d) / det;
		if (s > 0.0f && t > 0.0f && (s + t) < 1.0f)
		{
			PxVec3 q = triangle.v0 + d1 * s + d2 * t;
			return (q  - position).magnitudeSquared();
		}
	}
	Segment segment;
	segment.p0 = triangle.v0;
	segment.p1 = triangle.v1;
	float dist = APEX_pointSegmentSqrDist(segment	, position, NULL);
	segment.p0 = triangle.v1;
	segment.p1 = triangle.v2;
	dist = PxMin(dist, APEX_pointSegmentSqrDist(segment, position, NULL));
	segment.p0 = triangle.v2;
	segment.p1 = triangle.v0;
	dist = PxMin(dist, APEX_pointSegmentSqrDist(segment, position, NULL));
	return dist;

}

//----------------------------------------------------------------------------//

float APEX_pointSegmentSqrDist(const Segment& seg, const PxVec3& point, float* param)
{
	PxVec3 Diff = point - seg.p0;
	PxVec3 segExtent = seg.p1 - seg.p0;
	float fT = Diff.dot(segExtent);

	if (fT <= 0.0f)
	{
		fT = 0.0f;
	}
	else
	{
		float SqrLen = (seg.p1 - seg.p0).magnitudeSquared();
		if (fT >= SqrLen)
		{
			fT = 1.0f;
			Diff -= segExtent;
		}
		else
		{
			fT /= SqrLen;
			Diff -= fT * segExtent;
		}
	}

	if (param)
	{
		*param = fT;
	}

	return Diff.magnitudeSquared();
}


bool APEX_RayTriangleIntersect(const PxVec3& orig, const PxVec3& dir, const PxVec3& a, const PxVec3& b, const PxVec3& c, float& t, float& u, float& v)
{
	PxVec3 edge1 = b - a;
	PxVec3 edge2 = c - a;
	PxVec3 pvec = dir.cross(edge2);

	// if determinant is near zero, ray lies in plane of triangle
	float det = edge1.dot(pvec);

	if (det == 0.0f)
	{
		return false;
	}

	float iPX_det = 1.0f / det;

	// calculate distance from vert0 to ray origin
	PxVec3 tvec = orig - a;

	// calculate U parameter and test bounds
	u = tvec.dot(pvec) * iPX_det;
	if (u < 0.0f || u > 1.0f)
	{
		return false;
	}

	// prepare to test V parameter
	PxVec3 qvec = tvec.cross(edge1);

	// calculate V parameter and test bounds
	v = dir.dot(qvec) * iPX_det;
	if (v < 0.0f || u + v > 1.0f)
	{
		return false;
	}

	// calculate t, ray intersects triangle
	t = edge2.dot(qvec) * iPX_det;

	return true;
}

} // namespace apex
} // namespace nvidia
