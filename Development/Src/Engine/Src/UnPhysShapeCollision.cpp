/*=============================================================================
	UnPhysShapeCollision.cpp: CPU line and point queries on rigid-body shapes.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "UnCollision.h"

#if __HAS_SSE__ && ENABLE_VECTORINTRINSICS
	static const VectorRegister VBigNumber = { BIG_NUMBER,BIG_NUMBER,BIG_NUMBER,BIG_NUMBER };
	static const VectorRegister VNegBigNumber = { -BIG_NUMBER,-BIG_NUMBER,-BIG_NUMBER,-BIG_NUMBER };
#endif

// Aggregate shape queries return FALSE on a hit.
UBOOL FKAggregateGeom::LineCheck(FCheckResult& Result, const FMatrix& Matrix, const FVector& Scale3D,  const FVector& End, const FVector& Start, const FVector& Extent, UBOOL bStopAtAnyHit, UBOOL bOnlyPerPolyShapes) const
{
	// JTODO: Do some kind of early rejection here! This is a bit rubbish...
	Result.Time = 1.0f;

	FCheckResult TempResult;

	// If we have some convex hulls to test - calculate some matrices up front.
	if(ConvexElems.Num() > 0)
	{
		// Total transform and scale for this convex hull.
		const FMatrix LocalToWorld = FScaleMatrix(Scale3D) * Matrix;
		const FMatrix WorldToLocal = LocalToWorld.Inverse();

		// Transform the line and box into local space of the hull.
		const FVector LocalStart = WorldToLocal.TransformFVector(Start);
		const FVector LocalEnd = WorldToLocal.TransformFVector(End);
		const FVector LocalExtent = FBox(-Extent, Extent).TransformBy(WorldToLocal).GetExtent();

#if 0
		// Transform world space box into a local space box.
		FMatrix WorldToBox = FMatrix::Identity;
		FVector BoxExtent = LocalExtent;
#else
		// Collide against sheared/rotated box that world space box becomes in local space.
		const FMatrix WorldToBox = WorldToLocal;
		const FVector BoxExtent = Extent;
#endif

		// Zero extent check
		if(	Extent.IsZero() )
		{
			// Iterate over each convex hull
			for(INT i=0; i<ConvexElems.Num(); i++)
			{
				const FKConvexElem& Convex = ConvexElems(i);

				TempResult.Time = Result.Time;
				Convex.LineCheck(TempResult, WorldToBox, LocalEnd, LocalStart, BoxExtent
#if !UE3_RETAIL_TD
					, bSkipCloseAndParallelChecks
#endif
				);

				if(TempResult.Time < Result.Time)
				{
					// Set this as the lowest (closest) hit.
					Result.Time = TempResult.Time;
					Result.Normal = TempResult.Normal;

					// If we just want any hit - quit out of loop over hulls now
					if(bStopAtAnyHit)
					{
						break;
					}
				}
			}
		}
		// Swept box check
		else
		{
			// Create local-space box around entire swept-box ray check.
			FBox LocalBox = FBox(0);
			LocalBox += LocalStart;
			LocalBox += LocalEnd;
			LocalBox.Min -= (LocalExtent + FVector(0.1f)); // The 0.1f is just to inflate the box a little to avoid issues on faces.
			LocalBox.Max += (LocalExtent + FVector(0.1f));

			// Iterate over each convex hull
			for(INT i=0; i<ConvexElems.Num(); i++)
			{
				const FKConvexElem& Convex = ConvexElems(i);

				// Check swept-box bounding box against hull bounding box.
				if( Convex.ElemBox.Intersect(LocalBox) )
				{
					// If we hit that, check against hull.
					TempResult.Time = 1.f;
					Convex.LineCheck(TempResult, WorldToBox, LocalEnd, LocalStart, BoxExtent
#if !UE3_RETAIL_TD
					, bSkipCloseAndParallelChecks
#endif
				);

					if(TempResult.Time < Result.Time)
					{
						// Set this as the lowest (closest) hit.
						Result.Time = TempResult.Time;
						Result.Normal = TempResult.Normal;
						Result.bStartPenetrating = TempResult.bStartPenetrating;

						// If we just want any hit - quit out of loop over hulls now
						if(bStopAtAnyHit)
						{
							break;
						}
					}
				}
			}
		}

		// If we did get a hit - process results (ie turn into world space). We do this at the end to only do it once.
		if(Result.Time < 1.f)
		{
			const FMatrix LocalToWorldTA = LocalToWorld.TransposeAdjoint();
			const FLOAT LocalToWorldDet = LocalToWorld.RotDeterminant();

			// Transform normal into world space (flip if necessary)
			Result.Normal = LocalToWorldTA.TransformNormal(Result.Normal);
			if(LocalToWorldDet < 0.f)
			{
				Result.Normal = -Result.Normal;
			}
			Result.Normal = Result.Normal.SafeNormal();

			// Calculate hit location using the time we were given.
			Result.Location = Start + (End - Start) * Result.Time;

			// If we just want any hit - we have one - exit now.
			if(bStopAtAnyHit)
			{
				return FALSE;
			}
		}
	}

	// If we are uniformly scaled, test against other primitive types.
	// Note that at this point and onwards Result.Normal is in world space (we transformed at end of convex section).
	if( Scale3D.IsUniform() )
	{
		for(INT i=0; i<SphereElems.Num(); i++)
		{
			if(!bOnlyPerPolyShapes || SphereElems(i).bPerPolyShape)
			{
				TempResult.Time = 1.0f;

				FMatrix ElemTM = SphereElems(i).TM;
				ElemTM.ScaleTranslation(Scale3D);
				ElemTM *= Matrix;

				SphereElems(i).LineCheck(TempResult, ElemTM, Scale3D.X, End, Start, Extent);

				if(TempResult.Time < Result.Time)
				{
					Result = TempResult;

					if(bStopAtAnyHit)
					{
						return FALSE;
					}
				}
			}
		}

		for(INT i=0; i<BoxElems.Num(); i++)
		{
			if(!bOnlyPerPolyShapes || BoxElems(i).bPerPolyShape)
			{
				TempResult.Time = 1.0f;

				FMatrix ElemTM = BoxElems(i).TM;
				ElemTM.ScaleTranslation(Scale3D);
				ElemTM *= Matrix;

				BoxElems(i).LineCheck(TempResult, ElemTM, Scale3D.X, End, Start, Extent
#if !UE3_RETAIL_TD
					, bSkipCloseAndParallelChecks
#endif
				);

				if(TempResult.Time < Result.Time)
				{
					Result = TempResult;

					if(bStopAtAnyHit)
					{
						return FALSE;
					}
				}
			}
		}

		for(INT i=0; i<SphylElems.Num(); i++)
		{
			if(!bOnlyPerPolyShapes || SphylElems(i).bPerPolyShape)
			{
				TempResult.Time = 1.0f;

				FMatrix ElemTM = SphylElems(i).TM;
				ElemTM.ScaleTranslation(Scale3D);
				ElemTM *= Matrix;

				SphylElems(i).LineCheck(TempResult, ElemTM, Scale3D.X, End, Start, Extent);

				if(TempResult.Time < Result.Time)
				{
					Result = TempResult;

					if(bStopAtAnyHit)
					{
						return FALSE;
					}
				}
			}
		}
	}



	if(Result.Time < 1.0f)
	{
		return FALSE;
	}
	else
	{
		return TRUE;
	}
}


UBOOL FKAggregateGeom::PointCheck(FCheckResult& Result, const FMatrix& Matrix, const FVector& Scale3D, const FVector& Location, const FVector& Extent) const
{
	UBOOL bHit = FALSE;
	FLOAT BestDistance = BIG_NUMBER;


	// If the scale is uniform, we test against box elements
	if(Scale3D.IsUniform())
	{
		for(INT i=0; i<BoxElems.Num(); i++)
		{
			FMatrix ElemTM = BoxElems(i).TM;
			ElemTM.ScaleTranslation(Scale3D);
			ElemTM *= Matrix;

			// This test returns results in WORLD space.
			const UBOOL bBoxHit = !BoxElems(i).PointCheck(Result, BestDistance, ElemTM, Scale3D.X, Location, Extent);

			// If we got a hit, calculate location.
			if(bBoxHit)
			{
				Result.Location = Location + (Result.Normal * BestDistance);

				bHit = TRUE;
			}
		}
	}

	// If we have some convex hulls to test - calculate some matrices up front.
	if(ConvexElems.Num() > 0)
	{
		// Total transform and scale for this convex hull.
		const FMatrix LocalToWorld = FScaleMatrix(Scale3D) * Matrix;
		const FMatrix WorldToLocal = LocalToWorld.Inverse();

		const FMatrix LocalToWorldTA = LocalToWorld.TransposeAdjoint();
		const FLOAT LocalToWorldDet = LocalToWorld.RotDeterminant();

		// Transform the point location into local space
		const FVector LocalLocation = WorldToLocal.TransformFVector(Location);

		// Transform bounding box into
		const FBox LocalBox = FBox(Location-Extent, Location+Extent).TransformBy(WorldToLocal);

		// Collide against sheared/rotated box that world space box becomes in local space.
		const FMatrix WorldToBox = WorldToLocal;
		const FVector BoxExtent = Extent;

		// Iterate over each convex hull
		for(INT i=0; i<ConvexElems.Num(); i++)
		{
			const FKConvexElem& Convex = ConvexElems(i);

			// Quick reject based on bounding box
			if( Convex.ElemBox.Intersect(LocalBox) )
			{
				// This will only update the Normal in Result if it gets a hit closer than BestDistance.
				// Returns results in LOCAL space
				const UBOOL bConvexHit = !ConvexElems(i).PointCheck(Result, BestDistance, WorldToBox, LocalLocation, BoxExtent);

				// If we hit, transform results into world space
				if(bConvexHit)
				{
					// Calculate hit location in local space, and transform into world space.
					Result.Location = LocalToWorld.TransformFVector(LocalLocation + (Result.Normal * BestDistance));

					// Transform normal into world space (flip if necessary)
					Result.Normal = LocalToWorldTA.TransformNormal(Result.Normal);
					if(LocalToWorldDet < 0.f)
					{
						Result.Normal = -Result.Normal;
					}
					Result.Normal = Result.Normal.SafeNormal();

					bHit = TRUE;
				}
			}
		}
	}

#if 0
	// Draw the box we are testing (red for hit, blue for miss)
	DrawWireBox( GWorld->LineBatcher, FBox(Location-Extent, Location+Extent), bHit?FColor(255,0,0):FColor(0,0,255), SDPG_World );
#endif

	return !bHit;
}


static UBOOL SphereLineIntersect(FCheckResult& Result, const FVector& Origin, FLOAT Radius, const FVector& Start, const FVector& Dir, FLOAT Length)
{
	const FVector StartToOrigin = Origin - Start;

	const FLOAT L2 = StartToOrigin.SizeSquared(); // Distance of line start from sphere centre (squared).
	const FLOAT R2 = Radius*Radius;

	// If we are starting inside sphere, return a hit.
	if ( L2 < R2 )
	{
		Result.Time = 0.0f;
		Result.Location = Start;
		Result.Normal = -StartToOrigin.SafeNormal();

		return 0;
	}

	if(Length < KINDA_SMALL_NUMBER)
		return 1; // Zero length and not starting inside - doesn't hit.

	const FLOAT D = StartToOrigin | Dir; // distance of sphere centre in direction of query.
	if ( D < 0.0f )
		return 1; // sphere is behind us, but we are not inside it.

	const FLOAT M2 = L2 - (D*D); // pythag - triangle involving StartToCenter, (Dir * D) and vec between SphereCenter & (Dir * D)
	if (M2 > R2)
		return 1; // ray misses sphere

	// this does pythag again. Q2 = R2 (radius squared) - M2
	const FLOAT t = D - appSqrt(R2 - M2);
	if ( t > Length )
		return 1; // Ray doesn't reach sphere, reject here.

	Result.Location = Start + Dir * t;
	Result.Normal = (Result.Location - Origin).SafeNormal();
	Result.Time = t * (1.0f/Length);

	return 0;

}

UBOOL FKSphereElem::LineCheck(FCheckResult& Result, const FMatrix& Matrix, FLOAT Scale, const FVector& End, const FVector& Start, const FVector& Extent) const
{
	if( !Extent.IsZero() )
	{
		return TRUE;
	}

	const FVector SphereCenter = Matrix.GetOrigin();
	FVector Dir = End - Start;
	const FLOAT Length = Dir.Size();
	if(Length > KINDA_SMALL_NUMBER)
	{
		Dir *= (1.0f/Length);
	}

	return SphereLineIntersect(Result, SphereCenter, Radius*Scale, Start, Dir, Length);

}

/** What is considered 'too close' for a check co-planar to a separating plane. */
static const FLOAT BoxSweptBox_ParallelRegion = 0.01f;

/** Wraps the state used by an individual triangle versus swept box separating axis check. */
class FBoxSweptBoxSeparatingAxisCheck
{
public:

	/** Indicates that the line check has become too close and parallel to a separating plane. */
	UBOOL bCloseAndParallel;

	/** If bCloseAndParallel is TRUE, this is the normal of the close feature. */
	FVector CloseFeatureNormal;

	/** Default constructor. */
	FBoxSweptBoxSeparatingAxisCheck()
	:	bCloseAndParallel(FALSE)
	,	CloseFeatureNormal(0,0,0)
	{
	}

	UBOOL TestSeparatingAxis(
		const FOrientedBox& TraceBox, const FOrientedBox& LocalBox,
		const FVector& Axis,
		const FVector& LocalStart, const FVector& LocalEnd,
		FLOAT& MinIntersectTime, FLOAT& MaxIntersectTime,
		FVector& HitNormal, FVector& ExitDir)
	{
		// Project box shape onto separating axis
		FInterval ProjectionInterval(LocalBox.Project(Axis));

		// Project trace box onto separating axis to find extent
		FLOAT ProjectedExtent = TraceBox.ExtentX * Abs(Axis | TraceBox.AxisX)
							  + TraceBox.ExtentY * Abs(Axis | TraceBox.AxisY)
							  + TraceBox.ExtentZ * Abs(Axis | TraceBox.AxisZ);

		// Add projected extent to box (convolving shapes basically)
		ProjectionInterval.Expand(ProjectedExtent);

		const FLOAT ProjectedStart = Axis | LocalStart;
		const FLOAT ProjectedEnd = Axis | LocalEnd;

		// This gives the component of the check vector in the test axis.
		const FLOAT ProjectedDirection = ProjectedEnd - ProjectedStart;

		const FLOAT ProjDirMag = Abs(ProjectedDirection);
		// If zero - check vector is perp to test axis, so just check if we start outside. If so, we can't collide.
		if( ProjDirMag < 0.01f )
		{
			if( ProjectedStart < ProjectionInterval.Min && ProjectedStart > (ProjectionInterval.Min - BoxSweptBox_ParallelRegion) )
			{
				CloseFeatureNormal = -Axis;
				bCloseAndParallel = TRUE;
			}

			if( ProjectedStart > ProjectionInterval.Max && ProjectedStart < (ProjectionInterval.Max + BoxSweptBox_ParallelRegion) )
			{
				CloseFeatureNormal = Axis;
				bCloseAndParallel = TRUE;
			}

			if( ProjDirMag < SMALL_NUMBER )
			{
				if( ProjectedStart < ProjectionInterval.Min ||
					ProjectedStart > ProjectionInterval.Max )
				{
					return FALSE;
				}
				else
				{
					return TRUE;
				}
			}
		}

		FLOAT OneOverProjectedDirection = 1.f / ProjectedDirection;
		// Moving in a positive direction - enter ConvexMin and exit ConvexMax
		FLOAT EntryTime, ExitTime;
		FVector ImpactNormal;
		if(ProjectedDirection > 0.f)
		{
			EntryTime = (ProjectionInterval.Min - ProjectedStart) * OneOverProjectedDirection;
			ExitTime = (ProjectionInterval.Max - ProjectedStart) * OneOverProjectedDirection;
			ImpactNormal = -Axis;
		}
		// Moving in a negative direction - enter ConvexMax and exit ConvexMin
		else
		{
			EntryTime = (ProjectionInterval.Max - ProjectedStart) * OneOverProjectedDirection;
			ExitTime = (ProjectionInterval.Min - ProjectedStart) * OneOverProjectedDirection;
			ImpactNormal = Axis;
		}

		// See if entry time is further than current furthest entry time. If so, update and remember normal
		if(EntryTime > MinIntersectTime)
		{
			MinIntersectTime = EntryTime;
			HitNormal = ImpactNormal;
		}

		// See if exit time is closer than current closest exit time.
		if( ExitTime < MaxIntersectTime )
		{
			MaxIntersectTime = ExitTime;
			ExitDir = -ImpactNormal;
		}

		// If exit is ever before entry - we don't intersect
		if( MaxIntersectTime < MinIntersectTime )
		{
			return FALSE;
		}

		// If exit is ever before start of line check - we don't intersect
		if( MaxIntersectTime < 0.f )
		{
			return FALSE;
		}

		return TRUE;
	}

	UBOOL TestEdgeSeparatingAxis(
		const FOrientedBox& TraceBox, const FOrientedBox& LocalBox,
		const FVector& FirstEdge, const FVector& SecondEdge,
		const FVector& LocalStart, const FVector& LocalEnd,
		FLOAT& MinIntersectTime, FLOAT& MaxIntersectTime,
		FVector& HitNormal, FVector& ExitDir)
	{
		FVector Axis = FirstEdge ^ SecondEdge;
		if (Axis.SizeSquared() < DELTA)
		{
			return TRUE;
		}
		return TestSeparatingAxis(TraceBox, LocalBox, Axis, LocalStart, LocalEnd, MinIntersectTime, MaxIntersectTime, HitNormal, ExitDir);
	}

	UBOOL TestFaceSeparatingAxis(
		const FOrientedBox& TraceBox, const FOrientedBox& LocalBox,
		const FVector& FaceNormal,
		const FVector& LocalStart, const FVector& LocalEnd,
		FLOAT& MinIntersectTime, FLOAT& MaxIntersectTime,
		FVector& HitNormal, FVector& ExitDir)
	{
		return TestSeparatingAxis(TraceBox, LocalBox, FaceNormal, LocalStart, LocalEnd, MinIntersectTime, MaxIntersectTime, HitNormal, ExitDir);
	}

	/**
	 * Checks two OBBs for overlap using separating axis theorem
	 *
	 * @param TraceBox the box being swept
	 * @param LocalBox the box of the object being checked
	 * @param LocalStart the starting point of the swept box
	 * @param LocalEnd the ending point of the swept box
	 * @param MinIntersectTime the earliest time for collision
	 * @param MaxIntersectTime the latest time for collision
	 * @param HitNormal the resulting normal (axis of least penetration)
	 *
	 * @return TRUE if they overlap, FALSE if they are disjoint
	 */
	UBOOL FindSeparatingAxis(const FOrientedBox& TraceBox, const FOrientedBox& LocalBox,
		const FVector& LocalStart, const FVector& LocalEnd,
		FLOAT& MinIntersectTime, FLOAT& MaxIntersectTime,
		FVector& HitNormal, FVector& ExitDir)
	{
		// Test separating axes from TraceBox faces (TraceBox.AxisX, TraceBox.AxisY, TraceBox.AxisY).
		if (!TestFaceSeparatingAxis(TraceBox, LocalBox, TraceBox.AxisX, LocalStart, LocalEnd, MinIntersectTime, MaxIntersectTime, HitNormal, ExitDir))
		{
			return FALSE;
		}

		if (!TestFaceSeparatingAxis(TraceBox, LocalBox, TraceBox.AxisY, LocalStart, LocalEnd, MinIntersectTime, MaxIntersectTime, HitNormal, ExitDir))
		{
			return FALSE;
		}

		if (!TestFaceSeparatingAxis(TraceBox, LocalBox, TraceBox.AxisZ, LocalStart, LocalEnd, MinIntersectTime, MaxIntersectTime, HitNormal, ExitDir))
		{
			return FALSE;
		}

		// Test separating axes from LocalBox faces ([1 0 0], [0 1 0], [0 0 1]).
		if (!TestFaceSeparatingAxis(TraceBox, LocalBox, LocalBox.AxisX, LocalStart, LocalEnd, MinIntersectTime, MaxIntersectTime, HitNormal, ExitDir))
		{
			return FALSE;
		}

		if (!TestFaceSeparatingAxis(TraceBox, LocalBox, LocalBox.AxisY, LocalStart, LocalEnd, MinIntersectTime, MaxIntersectTime, HitNormal, ExitDir))
		{
			return FALSE;
		}

		if (!TestFaceSeparatingAxis(TraceBox, LocalBox, LocalBox.AxisZ, LocalStart, LocalEnd, MinIntersectTime, MaxIntersectTime, HitNormal, ExitDir))
		{
			return FALSE;
		}

		// Test separating axes from TraceBox edges x LocalBox edges (cross products of the above).
		if (!TestEdgeSeparatingAxis(TraceBox, LocalBox, TraceBox.AxisX, LocalBox.AxisX, LocalStart, LocalEnd, MinIntersectTime, MaxIntersectTime, HitNormal, ExitDir))
		{
			return FALSE;
		}

		if (!TestEdgeSeparatingAxis(TraceBox, LocalBox, TraceBox.AxisX, LocalBox.AxisY, LocalStart, LocalEnd, MinIntersectTime, MaxIntersectTime, HitNormal, ExitDir))
		{
			return FALSE;
		}

		if (!TestEdgeSeparatingAxis(TraceBox, LocalBox, TraceBox.AxisX, LocalBox.AxisZ, LocalStart, LocalEnd, MinIntersectTime, MaxIntersectTime, HitNormal, ExitDir))
		{
			return FALSE;
		}

		if (!TestEdgeSeparatingAxis(TraceBox, LocalBox, TraceBox.AxisY, LocalBox.AxisX, LocalStart, LocalEnd, MinIntersectTime, MaxIntersectTime, HitNormal, ExitDir))
		{
			return FALSE;
		}

		if (!TestEdgeSeparatingAxis(TraceBox, LocalBox, TraceBox.AxisY, LocalBox.AxisY, LocalStart, LocalEnd, MinIntersectTime, MaxIntersectTime, HitNormal, ExitDir))
		{
			return FALSE;
		}

		if (!TestEdgeSeparatingAxis(TraceBox, LocalBox, TraceBox.AxisY, LocalBox.AxisZ, LocalStart, LocalEnd, MinIntersectTime, MaxIntersectTime, HitNormal, ExitDir))
		{
			return FALSE;
		}

		if (!TestEdgeSeparatingAxis(TraceBox, LocalBox, TraceBox.AxisZ, LocalBox.AxisX, LocalStart, LocalEnd, MinIntersectTime, MaxIntersectTime, HitNormal, ExitDir))
		{
			return FALSE;
		}

		if (!TestEdgeSeparatingAxis(TraceBox, LocalBox, TraceBox.AxisZ, LocalBox.AxisY, LocalStart, LocalEnd, MinIntersectTime, MaxIntersectTime, HitNormal, ExitDir))
		{
			return FALSE;
		}

		if (!TestEdgeSeparatingAxis(TraceBox, LocalBox, TraceBox.AxisZ, LocalBox.AxisZ, LocalStart, LocalEnd, MinIntersectTime, MaxIntersectTime, HitNormal, ExitDir))
		{
			return FALSE;
		}

		// No collision if min is further than max
		if(MinIntersectTime > MaxIntersectTime)
		{
			return FALSE;
		}

		// If we get to this point, there was a collision

		return TRUE;
	}
};

///////////////////////////////////////
////////////// FKBoxElem //////////////
///////////////////////////////////////

UBOOL FKBoxElem::LineCheck(FCheckResult& Result, const FMatrix& Matrix, FLOAT Scale,  const FVector& End, const FVector& Start, const FVector& Extent
#if !UE3_RETAIL_TD
	, UBOOL bSkipCloseAndParallelChecks
#endif
) const
{
	// Transform start and end points into box space.
	FVector LocalStart = Matrix.InverseTransformFVectorNoScale(Start);
	FVector LocalEnd = Matrix.InverseTransformFVectorNoScale(End);

	FVector Radii = Scale * 0.5f * FVector(X, Y, Z);

	if( Extent.IsZero() )
	{
		FBox LocalBox( -Radii, Radii);

		FVector LocalHitLocation, LocalHitNormal;
		FLOAT HitTime;

		UBOOL bHit = FLineExtentBoxIntersection(LocalBox, LocalStart, LocalEnd, FVector(0,0,0), LocalHitLocation, LocalHitNormal, HitTime);

		if(bHit)
		{
			Result.Location = Matrix.TransformFVector(LocalHitLocation);
			Result.Normal = Matrix.TransformNormal(LocalHitNormal);
			Result.Time = HitTime;

			return FALSE;
		}
	}
	else
	{
		// Construct representation of trace box in local (ie this box primitive's) space.
		FOrientedBox TraceBox;
		TraceBox.Center = LocalStart;
		// Transform the axis into local space
		TraceBox.AxisX = Matrix.InverseTransformNormalNoScale(FVector(1.f,0.f,0.f));
		TraceBox.AxisY = Matrix.InverseTransformNormalNoScale(FVector(0.f,1.f,0.f));
		TraceBox.AxisZ = Matrix.InverseTransformNormalNoScale(FVector(0.f,0.f,1.f));
		TraceBox.ExtentX = Extent.X;
		TraceBox.ExtentY = Extent.Y;
		TraceBox.ExtentZ = Extent.Z;

		FOrientedBox LocalBox;
		LocalBox.ExtentX = Radii.X;
		LocalBox.ExtentY = Radii.Y;
		LocalBox.ExtentZ = Radii.Z;

		FLOAT MinIntersectTime = -BIG_NUMBER;
		FLOAT MaxIntersectTime = BIG_NUMBER;
		FVector HitNormal(0,0,0), ExitDir;

		FBoxSweptBoxSeparatingAxisCheck Check;

		// Check for overlap
		if (Check.FindSeparatingAxis(TraceBox,LocalBox,LocalStart,LocalEnd,MinIntersectTime,MaxIntersectTime,HitNormal,ExitDir))
		{
			// If we are close and parallel, and there is not another axis which provides a good separation.
			if(Check.bCloseAndParallel && !(MinIntersectTime > Result.Time && Check.CloseFeatureNormal != HitNormal && Check.CloseFeatureNormal != -HitNormal)
#if !UE3_RETAIL_TD
				&& !bSkipCloseAndParallelChecks
#endif
			)
			{
				// If in danger, disallow movement, in case it puts us inside the object.
				Result.Time = 0.f;

				// Tilt the normal slightly back towards the direction of travel.
				// This will cause the next movement to be away from the surface (hopefully out of the 'danger region')
				FVector CheckDir = (LocalEnd - LocalStart).SafeNormal();
				Result.Normal = (Check.CloseFeatureNormal.SafeNormal() - (0.05f * CheckDir)).SafeNormal();
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
			Result.bCloseAndParallel = TRUE;
#endif

				// Say we hit.
				return FALSE;
			}

			if(MinIntersectTime > Result.Time)
			{
				return TRUE;
			}

			// If hit is after start of ray - normal hit
			if(MinIntersectTime >= 0.f)
			{
				Result.Normal = Matrix.TransformNormal(HitNormal);
				Result.Normal.Normalize();
				Result.Time = MinIntersectTime;
			}
			// If hit time is negative- the entry is behind the start - so we started colliding
			else
			{
				FVector LineDir = (LocalEnd - LocalStart).SafeNormal();
				ExitDir = ExitDir.SafeNormal();

				// If the exit surface in front is closer than the exit surface behind us,
				// and we are moving towards the exit surface in front
				// allow movement (report no hit) to let us exit this hull.
				if( (MaxIntersectTime < -MinIntersectTime) && (LineDir | ExitDir) > 0.0f)
				{
					Result.Time = 1.f;
					return TRUE;
				}
				else
				{
					Result.Time = 0.f;
					Result.bStartPenetrating = TRUE;

					// Use a vector pointing back along check vector as the hit normal
					Result.Normal = Matrix.TransformNormal(-LineDir);
					Result.Normal.Normalize();
				}
			}

			Result.Location = Start + (End - Start) * Result.Time;

			// Return that the trace was not completed end to end (hit something)
			return FALSE;
		}
	}
	return TRUE;
}

inline UBOOL TestBoxBoxSeparatingAxis(
	const FVector& Line,
	const FVector& PointLocation,
	const FVector& PointExtent,
	const FVector& BoxLocation,
	const FVector& BoxExtent,
	const FVector& BoxX,
	const FVector& BoxY,
	const FVector& BoxZ,
	FLOAT& MinPenetration,
	FVector& HitNormal)
{
	// Discard any test axes that are zero (eg cross product of 2 parallel edges)
	if(Line.SizeSquared() < KINDA_SMALL_NUMBER)
	{
		return TRUE;
	}

	// Project location of Box onto axis
	const FLOAT ProjectedBox = Line | BoxLocation;

	// Calculate world box extent projected along test axis.
	const FLOAT ProjectedBoxExtent = BoxExtent.X * Abs(Line | BoxX) + BoxExtent.Y * Abs(Line | BoxY) + BoxExtent.Z * Abs(Line | BoxZ);

	// Project location of Point onto axis
	const FLOAT ProjectedPoint = Line | PointLocation;

	// Note that Abs(Line | PointX) is the same as Line.X becuase PointX is (1,0,0)
	const FLOAT ProjectedPointExtent = PointExtent.X * Abs(Line.X) + PointExtent.Y * Abs(Line.Y) + PointExtent.Z * Abs(Line.Z);

	// Find Min and Max of Box projected onto test axis.
	FLOAT BoxMin = ProjectedBox - ProjectedBoxExtent;
	FLOAT BoxMax = ProjectedBox + ProjectedBoxExtent;

	// Expand by the extent of the point - projected along the test axis.
	BoxMin -= ProjectedPointExtent;
	BoxMax += ProjectedPointExtent;

	// If we have an intersection along this axis - take note of the min penetration if its the lowest so far.
	if(ProjectedPoint >= BoxMin && ProjectedPoint <= BoxMax)
	{
		// Use inverse sqrt because that is fast and we do more math with the inverse value anyway
		FLOAT InvAxisMagnitude = appInvSqrt(Line.X * Line.X +	Line.Y * Line.Y + Line.Z * Line.Z);
		FLOAT ScaledBestDist = MinPenetration / InvAxisMagnitude;
		FLOAT MinPenetrationDist = ProjectedPoint - BoxMin;
		FLOAT MaxPenetrationDist = BoxMax - ProjectedPoint;

		if(MinPenetrationDist < ScaledBestDist)
		{
			MinPenetration = MinPenetrationDist * InvAxisMagnitude;
			HitNormal = -Line * InvAxisMagnitude;
		}
		if(MaxPenetrationDist < ScaledBestDist)
		{
			MinPenetration = MaxPenetrationDist * InvAxisMagnitude;
			HitNormal = Line * InvAxisMagnitude;
		}

		return TRUE;
	}
	// No overlap - we cannot have a collision.
	else
	{
		return FALSE;
	}
}

/**
 *	Returns results in WORLD space.
 *	Does not fill in Location.
 */
UBOOL FKBoxElem::PointCheck(FCheckResult& Result, FLOAT& OutBestDistance, const FMatrix& BoxMatrix, FLOAT BoxScale, const FVector& Location, const FVector& Extent) const
{
	// Information on both boxes in world reference frame.
	const FVector BoxX = BoxMatrix.GetAxis(0);
	const FVector BoxY = BoxMatrix.GetAxis(1);
	const FVector BoxZ = BoxMatrix.GetAxis(2);
	const FVector BoxLocation = BoxMatrix.GetOrigin();
	const FVector BoxExtent = BoxScale * 0.5f * FVector(X, Y, Z); // XYZ are length not radii, so half them here.

	FVector PointAxes[3];
	PointAxes[0] = FVector(1,0,0);
	PointAxes[1] = FVector(0,1,0);
	PointAxes[2] = FVector(0,0,1);
	const FVector PointLocation = Location;
	const FVector PointExtent = Extent;

	FLOAT MinPenetration = BIG_NUMBER;
	FVector HitNormal(0,0,0);

	// Box faces
	if(!TestBoxBoxSeparatingAxis(BoxX, PointLocation, PointExtent, BoxLocation, BoxExtent, BoxX, BoxY, BoxZ, MinPenetration, HitNormal))
		return TRUE;

	if(!TestBoxBoxSeparatingAxis(BoxY, PointLocation, PointExtent, BoxLocation, BoxExtent, BoxX, BoxY, BoxZ, MinPenetration, HitNormal))
		return TRUE;

	if(!TestBoxBoxSeparatingAxis(BoxZ, PointLocation, PointExtent, BoxLocation, BoxExtent, BoxX, BoxY, BoxZ, MinPenetration, HitNormal))
		return TRUE;

	// Point faces
	if(!TestBoxBoxSeparatingAxis(PointAxes[0], PointLocation, PointExtent, BoxLocation, BoxExtent, BoxX, BoxY, BoxZ, MinPenetration, HitNormal))
		return TRUE;

	if(!TestBoxBoxSeparatingAxis(PointAxes[1], PointLocation, PointExtent, BoxLocation, BoxExtent, BoxX, BoxY, BoxZ, MinPenetration, HitNormal))
		return TRUE;

	if(!TestBoxBoxSeparatingAxis(PointAxes[2], PointLocation, PointExtent, BoxLocation, BoxExtent, BoxX, BoxY, BoxZ, MinPenetration, HitNormal))
		return TRUE;

	// Each Box edge crossed with each Point edge.
	for(INT i=0; i<3; i++)
	{
		if(!TestBoxBoxSeparatingAxis(BoxX ^ PointAxes[i], PointLocation, PointExtent, BoxLocation, BoxExtent, BoxX, BoxY, BoxZ, MinPenetration, HitNormal))
			return TRUE;

		if(!TestBoxBoxSeparatingAxis(BoxY ^ PointAxes[i], PointLocation, PointExtent, BoxLocation, BoxExtent, BoxX, BoxY, BoxZ, MinPenetration, HitNormal))
			return TRUE;

		if(!TestBoxBoxSeparatingAxis(BoxZ ^ PointAxes[i], PointLocation, PointExtent, BoxLocation, BoxExtent, BoxX, BoxY, BoxZ, MinPenetration, HitNormal))
			return TRUE;
	}

	// If we reach this point some collision occurs

	Result.Normal = HitNormal;
	OutBestDistance = MinPenetration;

	return FALSE;
}

///////////////////////////////////////
////////////// FKSphylElem ////////////
///////////////////////////////////////

UBOOL FKSphylElem::LineCheck(FCheckResult& Result, const FMatrix& Matrix, FLOAT Scale,  const FVector& End, const FVector& Start, const FVector& Extent) const
{
	if(!Extent.IsZero())
	{
		return TRUE;
	}

	FVector LocalStart = Matrix.InverseTransformFVectorNoScale(Start);
	FVector LocalEnd = Matrix.InverseTransformFVectorNoScale(End);
	FLOAT HalfHeight = Scale*0.5f*Length;

	// bools indicate if line enters different areas of sphyl
	UBOOL doTest[3] = {0, 0, 0};
	if(LocalStart.Z >= HalfHeight) // start in top
	{
		doTest[0] = 1;

		if(LocalEnd.Z < HalfHeight)
		{
			doTest[1] = 1;

			if(LocalEnd.Z < -HalfHeight)
				doTest[2] = 1;
		}
	}
	else if(LocalStart.Z >= -HalfHeight) // start in middle
	{
		doTest[1] = 1;

		if(LocalEnd.Z >= HalfHeight)
			doTest[0] = 1;

		if(LocalEnd.Z < -HalfHeight)
			doTest[2] = 1;
	}
	else // start at bottom
	{
		doTest[2] = 1;

		if(LocalEnd.Z >= -HalfHeight)
		{
			doTest[1] = 1;

			if(LocalEnd.Z >= HalfHeight)
				doTest[0] = 1;
		}
	}


	// find line in terms of point and unit direction vector
	FVector RayDir = LocalEnd - LocalStart;
	FLOAT RayLength = RayDir.Size();
	FLOAT RecipRayLength = (1.0f/RayLength);
	if(RayLength > KINDA_SMALL_NUMBER)
		RayDir *= RecipRayLength;

	FVector SphereCenter(0);
	FLOAT R = Radius*Scale;
	FLOAT R2 = R*R;

	// Check line against each sphere, then the cylinder Because shape
	// is convex, once we hit something, we dont have to check any more.
	UBOOL bNoHit = 1;
	FCheckResult LocalResult;

	if(doTest[0])
	{
		SphereCenter.Z = HalfHeight;
		bNoHit = SphereLineIntersect(LocalResult, SphereCenter, R, LocalStart, RayDir, RayLength);

		// Discard hit if in cylindrical region.
		if(!bNoHit && LocalResult.Location.Z < HalfHeight)
			bNoHit = 1;
	}

	if(doTest[2] && bNoHit)
	{
		SphereCenter.Z = -HalfHeight;
		bNoHit = SphereLineIntersect(LocalResult, SphereCenter, R, LocalStart, RayDir, RayLength);

		if(!bNoHit && LocalResult.Location.Z > -HalfHeight)
			bNoHit = 1;
	}

	if(doTest[1] && bNoHit)
	{
		// First, check if start is inside cylinder. If so - just return it.
		if( LocalStart.SizeSquared2D() <= R2 && LocalStart.Z <= HalfHeight && LocalStart.Z >= -HalfHeight )
		{
			Result.Location = Start;
			Result.Normal = -RayDir;
			Result.Time = 0.0f;

			return 0;
		}
		else // if not.. solve quadratic
		{
			FLOAT A = RayDir.SizeSquared2D();
			FLOAT B = 2*(LocalStart.X*RayDir.X + LocalStart.Y*RayDir.Y);
			FLOAT C = LocalStart.SizeSquared2D() - R2;
			FLOAT disc = B*B - 4*A*C;

			if (disc >= 0 && Abs(A) > KINDA_SMALL_NUMBER*KINDA_SMALL_NUMBER)
			{
				FLOAT root = appSqrt(disc);
				FLOAT s = (-B-root)/(2*A);
				FLOAT z1 = LocalStart.Z + s*RayDir.Z;

				// if its not before the start of the line, or past its end, or beyond the end of the cylinder, we have a hit!
				if(s > 0 && s < RayLength && z1 <= HalfHeight && z1 >= -HalfHeight)
				{
					LocalResult.Time = s * RecipRayLength;

					LocalResult.Location.X = LocalStart.X + s*RayDir.X;
					LocalResult.Location.Y = LocalStart.Y + s*RayDir.Y;
					LocalResult.Location.Z = z1;

					LocalResult.Normal.X = LocalResult.Location.X;
					LocalResult.Normal.Y = LocalResult.Location.Y;
					LocalResult.Normal.Z = 0;
					LocalResult.Normal.Normalize();

					bNoHit = 0;
				}
			}
		}
	}

	// If we didn't hit anything - return
	if(bNoHit)
		return 1;

	Result.Location = Matrix.TransformFVector(LocalResult.Location);
	Result.Normal = Matrix.TransformNormal(LocalResult.Normal);
	Result.Time = LocalResult.Time;

	// the physical material is set up higher in the calling chain
    // @see UPhysicsAsset::LineCheck

	return FALSE;

}

///////////////////////////////////////
///////////// FKConvexElem ////////////
///////////////////////////////////////

/** What is considered 'too close' for a check co-planar to a separating plane. */
static const FLOAT ConvexSweptBox_ParallelRegion = 0.01f;

/** Wraps the state used by an individual triangle versus swept box separating axis check. */
class FConvexSweptBoxSeparatingAxisCheck
{
public:

	/** Indicates that the line check has become too close and parallel to a separating plane. */
	UBOOL bCloseAndParallel;

	/** If bCloseAndParallel is TRUE, this is the normal of the close feature. */
	FVector CloseFeatureNormal;

	/** Default constructor. */
	FConvexSweptBoxSeparatingAxisCheck()
	:	bCloseAndParallel(FALSE)
	,	CloseFeatureNormal(0,0,0)
	{
	}

	UBOOL TestConvexSweptBoxSeparatingAxis(
									const TArray<FVector>& ConvexVerts,
									const TArray<FPlane>& PermutedConvexVerts,
									const FVector& Line,
									FLOAT ProjectedStart,
									FLOAT ProjectedEnd,
									FLOAT ProjectedExtent,
									FLOAT& MinIntersectTime,
									FLOAT& MaxIntersectTime,
									FVector& HitNormal,
									FVector& ExitDir)
	{
	#if __HAS_SSE__ && ENABLE_VECTORINTRINSICS // SSE version is ~30% faster

		FLOAT ConvexMin;
		FLOAT ConvexMax;
		// Make sure we have the right number of permuted verts	(3 planes for every 4 verts)
		checkSlow(PermutedConvexVerts.Num() % 3 == 0);

		// Splat the line components across the vectors
		VectorRegister LineX = VectorLoad(&Line);
		VectorRegister LineY = VectorReplicate(LineX, 1);
		VectorRegister LineZ = VectorReplicate(LineX, 2);
		LineX = VectorReplicate( LineX, 0 );

		// Since we are moving straight through get a pointer to the data
		const FPlane* RESTRICT PermutedConvexVertsPtr = (FPlane*)PermutedConvexVerts.GetData();

		// Process four planes at a time until we have < 4 left
		VectorRegister VConvexMin = VBigNumber;
		VectorRegister VConvexMax = VNegBigNumber;
		for (INT Count = 0; Count < PermutedConvexVerts.Num(); Count += 3)
		{
			// Load 4 verts that are in all Xs, Ys, Zs form
			VectorRegister VertsX = VectorLoadAligned( PermutedConvexVertsPtr );
			PermutedConvexVertsPtr++;
			VectorRegister VertsY = VectorLoadAligned( PermutedConvexVertsPtr );
			PermutedConvexVertsPtr++;
			VectorRegister VertsZ = VectorLoadAligned( PermutedConvexVertsPtr );
			PermutedConvexVertsPtr++;
			// Calculate the dot products
			VectorRegister Dot = VectorMultiplyAdd( LineZ, VertsZ, VectorMultiplyAdd( LineY, VertsY, VectorMultiply( LineX, VertsX ) ) );
			// Do the Mins/Maxes of each components
			VConvexMin = VectorMin(Dot,VConvexMin);
			VConvexMax = VectorMax(Dot,VConvexMax);
		}
		// We now have 4 min/max values and need to get that to one
		// Shuffle the data so we can do a horizontal min
		VectorRegister MinY = VectorReplicate( VConvexMin, 1 );
		VectorRegister MinZ = VectorReplicate( VConvexMin, 2 );
		VectorRegister MinW = VectorReplicate( VConvexMin, 3 );
		VConvexMin = VectorMin( VConvexMin, MinY );
		VConvexMin = VectorMin( VConvexMin, MinZ );
		VConvexMin = VectorMin( VConvexMin, MinW );
		// Shuffle the data so we can do a horizontal max
		VectorRegister MaxY = VectorReplicate( VConvexMax, 1 );
		VectorRegister MaxZ = VectorReplicate( VConvexMax, 2 );
		VectorRegister MaxW = VectorReplicate( VConvexMax, 3 );
		VConvexMax = VectorMax( VConvexMax, MaxY );
		VConvexMax = VectorMax( VConvexMax, MaxZ );
		VConvexMax = VectorMax( VConvexMax, MaxW );
		// Store the result
		VectorStoreFloat1( VConvexMin, &ConvexMin );
		VectorStoreFloat1( VConvexMax, &ConvexMax );

	#else // NOTE: PPC base consoles did not benefit from SIMD for this

		// Project each vertex of the convex hull along the test axis, and find min and max.
		FLOAT ConvexMin = BIG_NUMBER;
		FLOAT ConvexMax = -BIG_NUMBER;
		for(INT i=0; i<ConvexVerts.Num(); i++)
		{
			const FLOAT ProjectedVert = Line | ConvexVerts(i);
			ConvexMin = Min(ProjectedVert, ConvexMin);
			ConvexMax = Max(ProjectedVert, ConvexMax);
		}

	#endif

		// Expand by the extent of the swept box - projected along the test axis.
		ConvexMin -= ProjectedExtent;
		ConvexMax += ProjectedExtent;

		// This gives the component of the check vector in the test axis.
		const FLOAT ProjectedDirection = ProjectedEnd - ProjectedStart;

		// Nearly parallel - dangerous condition - see if we are close (in 'danger region') and bail out.
		// We set time to zero to ensure this is the hit normal that is used at the end of the axis testing,
		// and modified (see code in TestConvexSweptBoxSeparatingAxis below).
		const FLOAT ProjDirMag = Abs(ProjectedDirection);
		if( ProjDirMag < 0.01f )
		{
			if( ProjectedStart < ConvexMin && ProjectedStart > (ConvexMin - BoxSweptBox_ParallelRegion) )
			{
				CloseFeatureNormal = -Line;
				bCloseAndParallel = TRUE;
			}

			if( ProjectedStart > ConvexMax && ProjectedStart < (ConvexMax + BoxSweptBox_ParallelRegion) )
			{
				CloseFeatureNormal = Line;
				bCloseAndParallel = TRUE;
			}

			// If zero - check vector is perp to test axis, so just check if we start outside. If so, we can't collide.
			if( ProjDirMag < SMALL_NUMBER )
			{
				if( ProjectedStart < ConvexMin ||
					ProjectedStart > ConvexMax )
				{
					return FALSE;
				}
				else
				{
					return TRUE;
				}
			}
		}

		const FLOAT OneOverProjectedDirection = 1.f / ProjectedDirection;
		// Moving in a positive direction - enter ConvexMin and exit ConvexMax
		FLOAT EntryTime, ExitTime;
		FVector ImpactNormal;
		if(ProjectedDirection > 0.f)
		{
			EntryTime = (ConvexMin - ProjectedStart) * OneOverProjectedDirection;
			ExitTime = (ConvexMax - ProjectedStart) * OneOverProjectedDirection;
			ImpactNormal = -Line;
		}
		// Moving in a negative direction - enter ConvexMax and exit ConvexMin
		else
		{
			EntryTime = (ConvexMax - ProjectedStart) * OneOverProjectedDirection;
			ExitTime = (ConvexMin - ProjectedStart) * OneOverProjectedDirection;
			ImpactNormal = Line;
		}

		// See if entry time is further than current furthest entry time. If so, update and remember normal
		if(EntryTime > MinIntersectTime)
		{
			MinIntersectTime = EntryTime;
			HitNormal = ImpactNormal;
		}

		// See if exit time is close than current closest exit time.
		if( ExitTime < MaxIntersectTime )
		{
			MaxIntersectTime = ExitTime;
			ExitDir = -ImpactNormal;
		}

		// If exit is ever before entry - we don't intersect
		if( MaxIntersectTime < MinIntersectTime )
		{
			return FALSE;
		}

		// If exit is ever before start of line check - we don't intersect
		if( MaxIntersectTime < 0.f )
		{
			return FALSE;
		}

		return TRUE;
	}

	UBOOL TestConvexSweptBoxSeparatingAxis(
									const TArray<FVector>& ConvexVerts,
									const TArray<FPlane>& PermutedConvexVerts,
									const FVector& Line,
									const FVector& Start,
									const FVector& End,
									const FVector& BoxX,
									const FVector& BoxY,
									const FVector& BoxZ,
									const FVector& BoxExtent,
									FLOAT& MinIntersectTime,
									FLOAT& MaxIntersectTime,
									FVector& HitNormal,
									FVector& ExitDir)
	{
		// Discard any test axes that are zero (eg cross product of 2 parallel edges)
		if(Line.SizeSquared() < KINDA_SMALL_NUMBER)
		{
			return TRUE;
		}

		// Calculate box projected along test axis.
		const FLOAT ProjectedExtent = BoxExtent.X * Abs(Line | BoxX) + BoxExtent.Y * Abs(Line | BoxY) + BoxExtent.Z * Abs(Line | BoxZ);

		return TestConvexSweptBoxSeparatingAxis(ConvexVerts, PermutedConvexVerts, Line, Line | Start, Line | End, ProjectedExtent, MinIntersectTime, MaxIntersectTime, HitNormal, ExitDir);
	}
};

UBOOL FKConvexElem::LineCheck(FCheckResult& Result, const FMatrix& WorldToBox,  const FVector& LocalEnd, const FVector& LocalStart, const FVector& BoxExtent
#if !UE3_RETAIL_TD
	, UBOOL bSkipCloseAndParallelChecks
#endif
) const
{
	// If no face data - can't check.
	if(FaceTriData.Num() == 0 || FacePlaneData.Num() == 0)
	{
		return TRUE;
	}

	const INT NumTris = FaceTriData.Num()/3;

	// Line check case
	if(BoxExtent.IsZero())
	{
		// Calc direction vector of ray and ray length.
		const FVector LocalDir = LocalEnd - LocalStart;

		FLOAT TNear = -BIG_NUMBER;
		FLOAT TFar = BIG_NUMBER;
		FVector HitPlaneNormal(0.f,0.f,0.f);

		for(INT i=0; i<FacePlaneData.Num(); i++)
		{
			const FPlane& P = FacePlaneData(i);
			const FLOAT RayDotPlaneNorm = FVector(P) | LocalDir;
			const FLOAT StartPlaneDist = P.PlaneDot(LocalStart);

			// If ray is parallel to face - we check if it starts 'outside' the face
			// If so, we cannot collide.
			if( Abs(RayDotPlaneNorm) < SMALL_NUMBER )
			{
				if(StartPlaneDist > 0.f)
				{
					return TRUE;
				}
			}
			else
			{
				// Time to hit plane - 0.0 is start and 1.0 is end
				const FLOAT THit = -StartPlaneDist / RayDotPlaneNorm;

				// Hitting back of this face - update TFar (exit) time if THit is closer.
				if( RayDotPlaneNorm > 0.f )
				{
					TFar = Min(TFar, THit);
				}
				// Hitting front of this face - update TNear (entry) time if THit is further.
				else
				{
					if(THit > TNear)
					{
						TNear = THit;
						HitPlaneNormal = P;
					}
				}

				// If Far ever overlaps Near then we missed the hull.
				if(TNear > TFar)
				{
					return TRUE;
				}

				// If our 'exit' is ever behind the line - the hull is behind us, so fail.
				if(TFar < 0.f)
				{
					return TRUE;
				}
			}
		}

		// If hit is beyond end of ray, no collision occurs.
		if(TNear > Result.Time)
		{
			return TRUE;
		}

		// If TNear is negative, we started the line check _inside_ the hull.
		if(TNear < 0.f)
		{
			Result.Time = 0.f;
			Result.Normal = -LocalDir.SafeNormal();

			if(Result.Normal.SizeSquared() < SMALL_NUMBER)
			{
				// If the check was zero length, we just fall back to a vertical up normal when penetrating.
				Result.Normal = FVector(0.f,0.f,1.f);
			}
		}
		// Normal hit - fill in info.
		else
		{
			check(!HitPlaneNormal.IsZero()); // Check we have a valid normal
			Result.Time = TNear;
			Result.Normal = HitPlaneNormal;
		}

		return FALSE;
	}
	// Swept box check case
	else
	{
		const FVector BoxX = WorldToBox.GetAxis(0);
		const FVector BoxY = WorldToBox.GetAxis(1);
		const FVector BoxZ = WorldToBox.GetAxis(2);

		FLOAT MinIntersectTime = -BIG_NUMBER;
		FLOAT MaxIntersectTime = BIG_NUMBER;
		FVector HitNormal(0,0,0), ExitDir;

		FConvexSweptBoxSeparatingAxisCheck Check;

		// Box faces
		if(!Check.TestConvexSweptBoxSeparatingAxis(VertexData, PermutedVertexData, BoxX ^ BoxY, LocalStart, LocalEnd, BoxX, BoxY, BoxZ, BoxExtent, MinIntersectTime, MaxIntersectTime, HitNormal, ExitDir))
			return TRUE;

		if(!Check.TestConvexSweptBoxSeparatingAxis(VertexData, PermutedVertexData, BoxY ^ BoxZ, LocalStart, LocalEnd, BoxX, BoxY, BoxZ, BoxExtent, MinIntersectTime, MaxIntersectTime, HitNormal, ExitDir))
			return TRUE;

		if(!Check.TestConvexSweptBoxSeparatingAxis(VertexData, PermutedVertexData, BoxZ ^ BoxX, LocalStart, LocalEnd, BoxX, BoxY, BoxZ, BoxExtent, MinIntersectTime, MaxIntersectTime, HitNormal, ExitDir))
			return TRUE;


		// Convex faces
		for(INT i=0; i<FaceNormalDirections.Num(); i++)
		{
			if(!Check.TestConvexSweptBoxSeparatingAxis(VertexData, PermutedVertexData, FaceNormalDirections(i), LocalStart, LocalEnd, BoxX, BoxY, BoxZ, BoxExtent, MinIntersectTime, MaxIntersectTime, HitNormal, ExitDir))
				return TRUE;
		}

		// Each convex edges crossed with each box edge
		for(INT i=0; i<EdgeDirections.Num(); i++)
		{
			if(!Check.TestConvexSweptBoxSeparatingAxis(VertexData, PermutedVertexData, EdgeDirections(i) ^ BoxX, LocalStart, LocalEnd, BoxX, BoxY, BoxZ, BoxExtent, MinIntersectTime, MaxIntersectTime, HitNormal, ExitDir))
				return TRUE;

			if(!Check.TestConvexSweptBoxSeparatingAxis(VertexData, PermutedVertexData, EdgeDirections(i) ^ BoxY, LocalStart, LocalEnd, BoxX, BoxY, BoxZ, BoxExtent, MinIntersectTime, MaxIntersectTime, HitNormal, ExitDir))
				return TRUE;

			if(!Check.TestConvexSweptBoxSeparatingAxis(VertexData, PermutedVertexData, EdgeDirections(i) ^ BoxZ, LocalStart, LocalEnd, BoxX, BoxY, BoxZ, BoxExtent, MinIntersectTime, MaxIntersectTime, HitNormal, ExitDir))
				return TRUE;
		}

		// If we are close and parallel, and there is not another axis which provides a good separation.
		if(Check.bCloseAndParallel && !(MinIntersectTime > Result.Time && Check.CloseFeatureNormal != HitNormal && Check.CloseFeatureNormal != -HitNormal)
#if !UE3_RETAIL_TD
				&& !bSkipCloseAndParallelChecks
#endif
			)
		{
			// If in danger, disallow movement, in case it puts us inside the object.
			Result.Time = 0.f;

			// Tilt the normal slightly back towards the direction of travel.
			// This will cause the next movement to be away from the surface (hopefully out of the 'danger region')
			FVector CheckDir = (LocalEnd - LocalStart).SafeNormal();
			Result.Normal = (Check.CloseFeatureNormal.SafeNormal() - (0.05f * CheckDir)).SafeNormal();
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
			Result.bCloseAndParallel = TRUE;
#endif

			// Say we hit.
			return FALSE;
		}

		// If hit is after end of ray, there is no collision.
		if(MinIntersectTime > Result.Time)
		{
			return TRUE;
		}

		// If we reach this point some collision occurs

		// If hit time is positive- we start outside and hit the hull
		if(MinIntersectTime >= 0.0f)
		{
			Result.Time = MinIntersectTime;
			Result.Normal = HitNormal;
		}
		// If hit time is negative- the entry is behind the start - so we started colliding
		else
		{
			FVector LineDir = (LocalEnd - LocalStart).SafeNormal();
			ExitDir = ExitDir.SafeNormal();

			// If the exit surface in front is closer than the exit surface behind us,
			// and we are moving towards the exit surface in front
			// allow movement (report no hit) to let us exit this hull.
			if( (MaxIntersectTime < -MinIntersectTime) && (LineDir | ExitDir) > 0.0f)
			{
				Result.Time = 1.f;
				return TRUE;
			}
			else
			{
				Result.Time = 0.f;
				Result.bStartPenetrating = TRUE;

				// Use a vector pointing back along check vector as the hit normal
				Result.Normal = -LineDir;

#if !FINAL_RELEASE
				if(Result.Normal.SizeSquared() < SMALL_NUMBER)
				{
					debugfSuppressed(NAME_DevCollision, TEXT("FKConvexElem::LineCheck (NZE): Starting penetrating but zero-length line check - zero normal returned.") );
				}
#endif
			}
		}

		return FALSE;
	}
}

/** Check a convex against static box for overlap. */
static UBOOL TestConvexBoxSeparatingAxis(
	const TArray<FVector>& ConvexVerts,
	const FVector& Line,
	const FLOAT ProjectedPoint,
	const FLOAT ProjectedExtent,
	FLOAT& MinPenetration,
	FVector& HitNormal)
{
	// Project each vertex of the convex hull along the test axis, and find min and max.
	FLOAT ConvexMin = BIG_NUMBER;
	FLOAT ConvexMax = -BIG_NUMBER;
	for(INT i=0; i<ConvexVerts.Num(); i++)
	{
		const FLOAT ProjectedVert = Line | ConvexVerts(i);
		ConvexMin = Min(ProjectedVert, ConvexMin);
		ConvexMax = Max(ProjectedVert, ConvexMax);
	}

	// Expand by the extent of the swept box - projected along the test axis.
	ConvexMin -= ProjectedExtent;
	ConvexMax += ProjectedExtent;

	// If we have an intersection along this axis - take note of the min penetration if its the lowest so far.
	if(ProjectedPoint >= ConvexMin && ProjectedPoint <= ConvexMax)
	{
		// Use inverse sqrt because that is fast and we do more math with the inverse value anyway
		const FLOAT InvAxisMagnitude = appInvSqrt(Line.X * Line.X +	Line.Y * Line.Y + Line.Z * Line.Z);
		const FLOAT ScaledBestDist = MinPenetration / InvAxisMagnitude;
		FLOAT MinPenetrationDist = ProjectedPoint - ConvexMin;
		FLOAT MaxPenetrationDist = ConvexMax - ProjectedPoint;

		if(MinPenetrationDist < ScaledBestDist)
		{
			MinPenetration = MinPenetrationDist * InvAxisMagnitude;
			HitNormal = -Line * InvAxisMagnitude;
		}
		if(MaxPenetrationDist < ScaledBestDist)
		{
			MinPenetration = MaxPenetrationDist * InvAxisMagnitude;
			HitNormal = Line * InvAxisMagnitude;
		}

		return TRUE;
	}
	// No overlap - we cannot have a collision.
	else
	{
		return FALSE;
	}
}

inline UBOOL TestConvexBoxSeparatingAxis(
	const TArray<FVector>& ConvexVerts,
	const FVector& Line,
	const FVector& Point,
	const FVector& BoxX,
	const FVector& BoxY,
	const FVector& BoxZ,
	const FVector& BoxExtent,
	FLOAT& MinPenetration,
	FVector& HitNormal)
{
	// Discard any test axes that are zero (eg cross product of 2 parallel edges)
	if(Line.SizeSquared() < KINDA_SMALL_NUMBER)
	{
		return TRUE;
	}

	// Calculate box projected along test axis.
	const FLOAT ProjectedExtent = BoxExtent.X * Abs(Line | BoxX) + BoxExtent.Y * Abs(Line | BoxY) + BoxExtent.Z * Abs(Line | BoxZ);

	return TestConvexBoxSeparatingAxis(ConvexVerts, Line, Line | Point, ProjectedExtent, MinPenetration, HitNormal);
}

/**
 *	Returns results in LOCAL space.
 *	Does not fill in Location field.
 */
UBOOL FKConvexElem::PointCheck(FCheckResult& Result, FLOAT& OutBestDistance, const FMatrix& WorldToBox, const FVector& LocalLocation, const FVector& BoxExtent) const
{
	const FVector BoxX = WorldToBox.GetAxis(0);
	const FVector BoxY = WorldToBox.GetAxis(1);
	const FVector BoxZ = WorldToBox.GetAxis(2);

	FLOAT MinPenetration = BIG_NUMBER;
	FVector HitNormal;

	// Box faces
	if(!TestConvexBoxSeparatingAxis(VertexData, BoxX ^ BoxY, LocalLocation, BoxX, BoxY, BoxZ, BoxExtent, MinPenetration, HitNormal))
		return TRUE;

	if(!TestConvexBoxSeparatingAxis(VertexData, BoxY ^ BoxZ, LocalLocation, BoxX, BoxY, BoxZ, BoxExtent, MinPenetration, HitNormal))
		return TRUE;

	if(!TestConvexBoxSeparatingAxis(VertexData, BoxZ ^ BoxX, LocalLocation, BoxX, BoxY, BoxZ, BoxExtent, MinPenetration, HitNormal))
		return TRUE;


	// Convex faces
	for(INT i=0; i<FaceNormalDirections.Num(); i++)
	{
		if(!TestConvexBoxSeparatingAxis(VertexData, FaceNormalDirections(i), LocalLocation, BoxX, BoxY, BoxZ, BoxExtent, MinPenetration, HitNormal))
			return TRUE;
	}

	// Each convex edges crossed with each box edge
	for(INT i=0; i<EdgeDirections.Num(); i++)
	{
		if(!TestConvexBoxSeparatingAxis(VertexData, EdgeDirections(i) ^ BoxX, LocalLocation, BoxX, BoxY, BoxZ, BoxExtent, MinPenetration, HitNormal))
			return TRUE;

		if(!TestConvexBoxSeparatingAxis(VertexData, EdgeDirections(i) ^ BoxY, LocalLocation, BoxX, BoxY, BoxZ, BoxExtent, MinPenetration, HitNormal))
			return TRUE;

		if(!TestConvexBoxSeparatingAxis(VertexData, EdgeDirections(i) ^ BoxZ, LocalLocation, BoxX, BoxY, BoxZ, BoxExtent, MinPenetration, HitNormal))
			return TRUE;
	}

	// If we reach this point some collision occurs

	Result.Normal = HitNormal;
	OutBestDistance = MinPenetration;

	return FALSE;
}
