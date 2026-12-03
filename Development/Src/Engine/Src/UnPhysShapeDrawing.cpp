/**
 * Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
 */
#include "EnginePrivate.h"
#include "EnginePhysicsClasses.h"

static const INT DrawCollisionSides = 16;

/////////////////////////////////////////////////////////////////////////////////////
// FKSphereElem
/////////////////////////////////////////////////////////////////////////////////////

// NB: ElemTM is assumed to have no scaling in it!
void FKSphereElem::DrawElemWire(FPrimitiveDrawInterface* PDI, const FMatrix& ElemTM, FLOAT Scale, const FColor Color)
{
	FVector Center = ElemTM.GetOrigin();
	FVector X = ElemTM.GetAxis(0);
	FVector Y = ElemTM.GetAxis(1);
	FVector Z = ElemTM.GetAxis(2);

	DrawCircle(PDI,Center, X, Y, Color, Scale*Radius, DrawCollisionSides, SDPG_World);
	DrawCircle(PDI,Center, X, Z, Color, Scale*Radius, DrawCollisionSides, SDPG_World);
	DrawCircle(PDI,Center, Y, Z, Color, Scale*Radius, DrawCollisionSides, SDPG_World);
}

void FKSphereElem::DrawElemSolid(class FPrimitiveDrawInterface* PDI, const FMatrix& ElemTM, FLOAT Scale, const FMaterialRenderProxy* MaterialRenderProxy)
{
	DrawSphere(PDI, ElemTM.GetOrigin(), FVector( this->Radius * Scale ), DrawCollisionSides, DrawCollisionSides/2, MaterialRenderProxy, SDPG_World );
}


/////////////////////////////////////////////////////////////////////////////////////
// FKBoxElem
/////////////////////////////////////////////////////////////////////////////////////

// NB: ElemTM is assumed to have no scaling in it!
void FKBoxElem::DrawElemWire(FPrimitiveDrawInterface* PDI, const FMatrix& ElemTM, FLOAT Scale, const FColor Color)
{
	FVector	B[2], P, Q, Radii;

	// X,Y,Z member variables are LENGTH not RADIUS
	Radii.X = Scale*0.5f*X;
	Radii.Y = Scale*0.5f*Y;
	Radii.Z = Scale*0.5f*Z;

	B[0] = Radii; // max
	B[1] = -1.0f * Radii; // min

	for( INT i=0; i<2; i++ )
	{
		for( INT j=0; j<2; j++ )
		{
			P.X=B[i].X; Q.X=B[i].X;
			P.Y=B[j].Y; Q.Y=B[j].Y;
			P.Z=B[0].Z; Q.Z=B[1].Z;
			PDI->DrawLine( ElemTM.TransformFVector(P), ElemTM.TransformFVector(Q), Color, SDPG_World);

			P.Y=B[i].Y; Q.Y=B[i].Y;
			P.Z=B[j].Z; Q.Z=B[j].Z;
			P.X=B[0].X; Q.X=B[1].X;
			PDI->DrawLine( ElemTM.TransformFVector(P), ElemTM.TransformFVector(Q), Color, SDPG_World);

			P.Z=B[i].Z; Q.Z=B[i].Z;
			P.X=B[j].X; Q.X=B[j].X;
			P.Y=B[0].Y; Q.Y=B[1].Y;
			PDI->DrawLine( ElemTM.TransformFVector(P), ElemTM.TransformFVector(Q), Color, SDPG_World);
		}
	}

}

void FKBoxElem::DrawElemSolid(class FPrimitiveDrawInterface* PDI, const FMatrix& ElemTM, FLOAT Scale, const FMaterialRenderProxy* MaterialRenderProxy)
{
	DrawBox(PDI, ElemTM, 0.5f * FVector(X, Y, Z), MaterialRenderProxy, SDPG_World );
}

/////////////////////////////////////////////////////////////////////////////////////
// FKSphylElem
/////////////////////////////////////////////////////////////////////////////////////

static void DrawHalfCircle(FPrimitiveDrawInterface* PDI, const FVector& Base, const FVector& X, const FVector& Y, const FColor Color, FLOAT Radius)
{
	FLOAT	AngleDelta = 2.0f * (FLOAT)PI / ((FLOAT)DrawCollisionSides);
	FVector	LastVertex = Base + X * Radius;

	for(INT SideIndex = 0; SideIndex < (DrawCollisionSides/2); SideIndex++)
	{
		FVector	Vertex = Base + (X * appCos(AngleDelta * (SideIndex + 1)) + Y * appSin(AngleDelta * (SideIndex + 1))) * Radius;
		PDI->DrawLine(LastVertex, Vertex, Color, SDPG_World);
		LastVertex = Vertex;
	}
}

// NB: ElemTM is assumed to have no scaling in it!
void FKSphylElem::DrawElemWire(FPrimitiveDrawInterface* PDI, const FMatrix& ElemTM, FLOAT Scale, const FColor Color)
{
	FVector Origin = ElemTM.GetOrigin();
	FVector XAxis = ElemTM.GetAxis(0);
	FVector YAxis = ElemTM.GetAxis(1);
	FVector ZAxis = ElemTM.GetAxis(2);

	// Draw top and bottom circles
	FVector TopEnd = Origin + Scale*0.5f*Length*ZAxis;
	FVector BottomEnd = Origin - Scale*0.5f*Length*ZAxis;

	DrawCircle(PDI,TopEnd, XAxis, YAxis, Color, Scale*Radius, DrawCollisionSides, SDPG_World);
	DrawCircle(PDI,BottomEnd, XAxis, YAxis, Color, Scale*Radius, DrawCollisionSides, SDPG_World);

	// Draw domed caps
	DrawHalfCircle(PDI, TopEnd, YAxis, ZAxis, Color,Scale* Radius);
	DrawHalfCircle(PDI, TopEnd, XAxis, ZAxis, Color, Scale*Radius);

	FVector NegZAxis = -ZAxis;

	DrawHalfCircle(PDI, BottomEnd, YAxis, NegZAxis, Color, Scale*Radius);
	DrawHalfCircle(PDI, BottomEnd, XAxis, NegZAxis, Color, Scale*Radius);

	// Draw connecty lines
	PDI->DrawLine(TopEnd + Scale*Radius*XAxis, BottomEnd + Scale*Radius*XAxis, Color, SDPG_World);
	PDI->DrawLine(TopEnd - Scale*Radius*XAxis, BottomEnd - Scale*Radius*XAxis, Color, SDPG_World);
	PDI->DrawLine(TopEnd + Scale*Radius*YAxis, BottomEnd + Scale*Radius*YAxis, Color, SDPG_World);
	PDI->DrawLine(TopEnd - Scale*Radius*YAxis, BottomEnd - Scale*Radius*YAxis, Color, SDPG_World);
}

void FKSphylElem::DrawElemSolid(FPrimitiveDrawInterface* PDI, const FMatrix& ElemTM, FLOAT Scale, const FMaterialRenderProxy* MaterialRenderProxy)
{
	const INT NumSides = DrawCollisionSides;
	const INT NumRings = (DrawCollisionSides/2) + 1;

	// The first/last arc are on top of each other.
	const INT NumVerts = (NumSides+1) * (NumRings+1);
	FDynamicMeshVertex* Verts = (FDynamicMeshVertex*)appMalloc( NumVerts * sizeof(FDynamicMeshVertex) );

	// Calculate verts for one arc
	FDynamicMeshVertex* ArcVerts = (FDynamicMeshVertex*)appMalloc( (NumRings+1) * sizeof(FDynamicMeshVertex) );

	for(INT RingIdx=0; RingIdx<NumRings+1; RingIdx++)
	{
		FDynamicMeshVertex* ArcVert = &ArcVerts[RingIdx];

		FLOAT Angle;
		FLOAT ZOffset;
		if( RingIdx <= DrawCollisionSides/4 )
		{
			Angle = ((FLOAT)RingIdx/(NumRings-1)) * PI;
			ZOffset = 0.5 * Scale * Length;
		}
		else
		{
			Angle = ((FLOAT)(RingIdx-1)/(NumRings-1)) * PI;
			ZOffset = -0.5 * Scale * Length;
		}

		// Note- unit sphere, so position always has mag of one. We can just use it for normal!
		FVector SpherePos;
		SpherePos.X = 0.0f;
		SpherePos.Y = Scale * Radius * appSin(Angle);
		SpherePos.Z = Scale * Radius * appCos(Angle);

		ArcVert->Position = SpherePos + FVector(0,0,ZOffset);

		ArcVert->SetTangents(
			FVector(1,0,0),
			FVector(0.0f, -SpherePos.Z, SpherePos.Y),
			SpherePos
			);

		ArcVert->TextureCoordinate.X = 0.0f;
		ArcVert->TextureCoordinate.Y = ((FLOAT)RingIdx/NumRings);
	}

	// Then rotate this arc NumSides+1 times.
	for(INT SideIdx=0; SideIdx<NumSides+1; SideIdx++)
	{
		const FRotator ArcRotator(0, appTrunc(65535.f * ((FLOAT)SideIdx/NumSides)), 0);
		const FRotationMatrix ArcRot( ArcRotator );
		const FLOAT XTexCoord = ((FLOAT)SideIdx/NumSides);

		for(INT VertIdx=0; VertIdx<NumRings+1; VertIdx++)
		{
			INT VIx = (NumRings+1)*SideIdx + VertIdx;

			Verts[VIx].Position = ArcRot.TransformFVector( ArcVerts[VertIdx].Position );

			Verts[VIx].SetTangents(
				ArcRot.TransformNormal( ArcVerts[VertIdx].TangentX ),
				ArcRot.TransformNormal( ArcVerts[VertIdx].GetTangentY() ),
				ArcRot.TransformNormal( ArcVerts[VertIdx].TangentZ )
				);

			Verts[VIx].TextureCoordinate.X = XTexCoord;
			Verts[VIx].TextureCoordinate.Y = ArcVerts[VertIdx].TextureCoordinate.Y;
		}
	}

	FDynamicMeshBuilder MeshBuilder;
	{
		// Add all of the vertices to the mesh.
		for(INT VertIdx=0; VertIdx<NumVerts; VertIdx++)
		{
			MeshBuilder.AddVertex(Verts[VertIdx]);
		}

		// Add all of the triangles to the mesh.
		for(INT SideIdx=0; SideIdx<NumSides; SideIdx++)
		{
			const INT a0start = (SideIdx+0) * (NumRings+1);
			const INT a1start = (SideIdx+1) * (NumRings+1);

			for(INT RingIdx=0; RingIdx<NumRings; RingIdx++)
			{
				MeshBuilder.AddTriangle(a0start + RingIdx + 0, a1start + RingIdx + 0, a0start + RingIdx + 1);
				MeshBuilder.AddTriangle(a1start + RingIdx + 0, a1start + RingIdx + 1, a0start + RingIdx + 1);
			}
		}

	}
	MeshBuilder.Draw(PDI, ElemTM, MaterialRenderProxy, SDPG_World,0.f);


	appFree(Verts);
	appFree(ArcVerts);
}

/////////////////////////////////////////////////////////////////////////////////////
// FKConvexElem
/////////////////////////////////////////////////////////////////////////////////////

/** See if the supplied vector is parallel to one of the edge directions in the convex element. */
UBOOL FKConvexElem::DirIsFaceEdge(const FVector& InDir) const
{
	FVector UnitDir = InDir.SafeNormal();

	for(INT i=0; i<EdgeDirections.Num(); i++)
	{
		FLOAT EdgeDot = UnitDir | EdgeDirections(i);
		if(Abs(1.f - Abs(EdgeDot)) < 0.01f)
		{
			return TRUE;
		}
	}

	return FALSE;
}

// NB: ElemTM is assumed to have no scaling in it!
void FKConvexElem::DrawElemWire(FPrimitiveDrawInterface* PDI, const FMatrix& ElemTM, const FVector& Scale3D, const FColor Color)
{
	FMatrix LocalToWorld = FScaleMatrix(Scale3D) * ElemTM;

	// Transform all convex verts into world space
	TArray<FVector> TransformedVerts;
	TransformedVerts.Add(VertexData.Num());
	for(INT i=0; i<VertexData.Num(); i++)
	{
		TransformedVerts(i) = LocalToWorld.TransformFVector( VertexData(i) );
	}

	// Draw each triangle that makes up the convex hull
	INT NumTris = FaceTriData.Num()/3;
	for(INT i=0; i<NumTris; i++)
	{
		// Get the verts that make up this triangle.
		const INT I0 = FaceTriData((i*3)+0);
		const INT I1 = FaceTriData((i*3)+1);
		const INT I2 = FaceTriData((i*3)+2);

		// To try and keep things simpler, we only draw edges which are parallel to the convex edge directions.

		if( DirIsFaceEdge(VertexData(I0)-VertexData(I1)) )
			PDI->DrawLine( TransformedVerts(I0), TransformedVerts(I1), Color, SDPG_World );

		if( DirIsFaceEdge(VertexData(I1)-VertexData(I2)) )
			PDI->DrawLine( TransformedVerts(I1), TransformedVerts(I2), Color, SDPG_World );

		if( DirIsFaceEdge(VertexData(I2)-VertexData(I0)) )
			PDI->DrawLine( TransformedVerts(I2), TransformedVerts(I0), Color, SDPG_World );
	}


#if 0
	// Draw edge directions
	FMatrix LocalToWorldTA = LocalToWorld.TransposeAdjoint();
	FLOAT Det = LocalToWorld.Determinant();

	for(INT i=0; i<EdgeDirections.Num(); i++)
	{
		FVector Dir = LocalToWorldTA.TransformNormal(EdgeDirections(i)).SafeNormal();
		if(Det < 0.f)
		{
			Dir = -Dir;
		}

		PDI->DrawLine(LocalToWorld.GetOrigin(), LocalToWorld.GetOrigin() + (30.f * Dir), FColor(200,200,255), SDPG_World);
	}
#endif

#if 0
	// Draw planes.
	FMatrix LocalToWorldTA = LocalToWorld.TransposeAdjoint();
	FLOAT Det = LocalToWorld.Determinant();

	for(INT i=0; i<FacePlaneData.Num(); i++)
	{
		const FPlane& LocalPlane = FacePlaneData(i);
		FVector LocalPlanePoint = (LocalPlane * LocalPlane.W);
		FVector WorldPlanePoint = LocalToWorld.TransformFVector(LocalPlanePoint);
		FVector WorldPlaneNormal = LocalToWorldTA.TransformNormal(LocalPlane).SafeNormal();
		FVector WorldNormalEnd = WorldPlanePoint + (30.f * WorldPlaneNormal);

		PDI->DrawLine( WorldPlanePoint, WorldNormalEnd, FColor(255, 180, 0), SDPG_World );
	}
#endif
}

void FKConvexElem::AddCachedSolidConvexGeom(TArray<FDynamicMeshVertex>& VertexBuffer, TArray<INT>& IndexBuffer, const FColor VertexColor)
{
	INT StartVertOffset = VertexBuffer.Num();

	// Draw each triangle that makes up the convex hull
	INT NumTris = FaceTriData.Num()/3;
	for(INT i=0; i<NumTris; i++)
	{
		// Get the verts that make up this triangle.
		const INT I0 = FaceTriData((i*3)+0);
		const INT I1 = FaceTriData((i*3)+1);
		const INT I2 = FaceTriData((i*3)+2);

		const FVector Edge0 = VertexData(I1)-VertexData(I0);
		const FVector Edge1 = VertexData(I2)-VertexData(I1);
		const FVector Normal = Edge1 ^ Edge0;

		for(INT j=0; j<3; j++)
		{
			FDynamicMeshVertex Vert;
			Vert.Position = VertexData( FaceTriData((i*3)+j) );
			Vert.Color = VertexColor;
			Vert.SetTangents(
				Edge0.SafeNormal(),
				(Normal ^ Edge0).SafeNormal(),
				Normal.SafeNormal()
				);
			VertexBuffer.AddItem(Vert);
		}

		IndexBuffer.AddItem(StartVertOffset+(i*3)+0);
		IndexBuffer.AddItem(StartVertOffset+(i*3)+1);
		IndexBuffer.AddItem(StartVertOffset+(i*3)+2);
	}
}

/////////////////////////////////////////////////////////////////////////////////////
// FKAggregateGeom
/////////////////////////////////////////////////////////////////////////////////////


void FConvexCollisionVertexBuffer::InitRHI()
{
	VertexBufferRHI = RHICreateVertexBuffer(Vertices.Num() * sizeof(FDynamicMeshVertex),NULL,RUF_Static);

	// Copy the vertex data into the vertex buffer.
	void* VertexBufferData = RHILockVertexBuffer(VertexBufferRHI,0,Vertices.Num() * sizeof(FDynamicMeshVertex), FALSE);
	appMemcpy(VertexBufferData,&Vertices(0),Vertices.Num() * sizeof(FDynamicMeshVertex));
	RHIUnlockVertexBuffer(VertexBufferRHI);
}

void FConvexCollisionIndexBuffer::InitRHI()
{
	IndexBufferRHI = RHICreateIndexBuffer(sizeof(INT),Indices.Num() * sizeof(INT),NULL,RUF_Static);

	// Write the indices to the index buffer.
	void* Buffer = RHILockIndexBuffer(IndexBufferRHI,0,Indices.Num() * sizeof(INT));
	appMemcpy(Buffer,&Indices(0),Indices.Num() * sizeof(INT));
	RHIUnlockIndexBuffer(IndexBufferRHI);
}

void FConvexCollisionVertexFactory::InitConvexVertexFactory(const FConvexCollisionVertexBuffer* VertexBuffer)
{
	if(IsInRenderingThread())
	{
		// Initialize the vertex factory's stream components.
		DataType NewData;
		NewData.PositionComponent = STRUCTMEMBER_VERTEXSTREAMCOMPONENT(VertexBuffer,FDynamicMeshVertex,Position,VET_Float3);
		NewData.TextureCoordinates.AddItem(
			FVertexStreamComponent(VertexBuffer,STRUCT_OFFSET(FDynamicMeshVertex,TextureCoordinate),sizeof(FDynamicMeshVertex),VET_Float2)
			);
		NewData.TangentBasisComponents[0] = STRUCTMEMBER_VERTEXSTREAMCOMPONENT(VertexBuffer,FDynamicMeshVertex,TangentX,VET_PackedNormal);
		NewData.TangentBasisComponents[1] = STRUCTMEMBER_VERTEXSTREAMCOMPONENT(VertexBuffer,FDynamicMeshVertex,TangentZ,VET_PackedNormal);
		SetData(NewData);
	}
	else
	{
		ENQUEUE_UNIQUE_RENDER_COMMAND_TWOPARAMETER(
			InitConvexCollisionVertexFactory,
			FConvexCollisionVertexFactory*,VertexFactory,this,
			const FConvexCollisionVertexBuffer*,VertexBuffer,VertexBuffer,
			{
				// Initialize the vertex factory's stream components.
				DataType NewData;
				NewData.PositionComponent = STRUCTMEMBER_VERTEXSTREAMCOMPONENT(VertexBuffer,FDynamicMeshVertex,Position,VET_Float3);
				NewData.TextureCoordinates.AddItem(
					FVertexStreamComponent(VertexBuffer,STRUCT_OFFSET(FDynamicMeshVertex,TextureCoordinate),sizeof(FDynamicMeshVertex),VET_Float2)
					);
				NewData.TangentBasisComponents[0] = STRUCTMEMBER_VERTEXSTREAMCOMPONENT(VertexBuffer,FDynamicMeshVertex,TangentX,VET_PackedNormal);
				NewData.TangentBasisComponents[1] = STRUCTMEMBER_VERTEXSTREAMCOMPONENT(VertexBuffer,FDynamicMeshVertex,TangentZ,VET_PackedNormal);
				VertexFactory->SetData(NewData);
			});
	}
}

// NB: ParentTM is assumed to have no scaling in it!
void FKAggregateGeom::DrawAggGeom(FPrimitiveDrawInterface* PDI, const FMatrix& ParentTM, const FVector& Scale3D, const FColor Color, const FMaterialRenderProxy* MatInst, UBOOL bPerHullColor, UBOOL bDrawSolid)
{
	if( Scale3D.IsUniform() )
	{
		for(INT i=0; i<SphereElems.Num(); i++)
		{
			FMatrix ElemTM = SphereElems(i).TM;
			ElemTM.ScaleTranslation(Scale3D);
			ElemTM *= ParentTM;
			if(bDrawSolid)
				SphereElems(i).DrawElemSolid(PDI, ElemTM, Scale3D.X, MatInst);
			else
				SphereElems(i).DrawElemWire(PDI, ElemTM, Scale3D.X, Color);
		}

		for(INT i=0; i<BoxElems.Num(); i++)
		{
			FMatrix ElemTM = BoxElems(i).TM;
			ElemTM.ScaleTranslation(Scale3D);
			ElemTM *= ParentTM;
			if(bDrawSolid)
				BoxElems(i).DrawElemSolid(PDI, ElemTM, Scale3D.X, MatInst);
			else
				BoxElems(i).DrawElemWire(PDI, ElemTM, Scale3D.X, Color);
		}

		for(INT i=0; i<SphylElems.Num(); i++)
		{
			FMatrix ElemTM = SphylElems(i).TM;
			ElemTM.ScaleTranslation(Scale3D);
			ElemTM *= ParentTM;
			if(bDrawSolid)
				SphylElems(i).DrawElemSolid(PDI, ElemTM, Scale3D.X, MatInst);
			else
				SphylElems(i).DrawElemWire(PDI, ElemTM, Scale3D.X, Color);
		}
	}

	if(ConvexElems.Num() > 0)
	{
		if(bDrawSolid)
		{
			// Cache collision vertex/index buffer
			if(!RenderInfo)
			{
				RenderInfo = new FKConvexGeomRenderInfo();
				RenderInfo->VertexBuffer = new FConvexCollisionVertexBuffer();
				RenderInfo->IndexBuffer = new FConvexCollisionIndexBuffer();

				for(INT i=0; i<ConvexElems.Num(); i++)
				{
					// Get vertices/triangles from this hull.
					ConvexElems(i).AddCachedSolidConvexGeom(RenderInfo->VertexBuffer->Vertices, RenderInfo->IndexBuffer->Indices, FColor(255,255,255));
				}

				RenderInfo->VertexBuffer->InitResource();
				RenderInfo->IndexBuffer->InitResource();

				RenderInfo->CollisionVertexFactory = new FConvexCollisionVertexFactory(RenderInfo->VertexBuffer);
				RenderInfo->CollisionVertexFactory->InitResource();
			}

			// Calculate matrix
			FMatrix LocalToWorld = FScaleMatrix(Scale3D) * ParentTM;

			// Draw the mesh.
			FMeshBatch Mesh;
			FMeshBatchElement& BatchElement = Mesh.Elements(0);
			BatchElement.IndexBuffer = RenderInfo->IndexBuffer;
			Mesh.VertexFactory = RenderInfo->CollisionVertexFactory;
			Mesh.MaterialRenderProxy = MatInst;
			BatchElement.LocalToWorld = LocalToWorld;
			BatchElement.WorldToLocal = LocalToWorld.Inverse();
			// previous l2w not used so treat as static
			BatchElement.FirstIndex = 0;
			BatchElement.NumPrimitives = RenderInfo->IndexBuffer->Indices.Num() / 3;
			BatchElement.MinVertexIndex = 0;
			BatchElement.MaxVertexIndex = RenderInfo->VertexBuffer->Vertices.Num() - 1;
			Mesh.ReverseCulling = LocalToWorld.Determinant() < 0.0f ? TRUE : FALSE;
			Mesh.Type = PT_TriangleList;
			Mesh.DepthPriorityGroup = SDPG_World;
			Mesh.bUsePreVertexShaderCulling = FALSE;
			Mesh.PlatformMeshData       = NULL;
			PDI->DrawMesh(Mesh);
		}
		else
		{
			for(INT i=0; i<ConvexElems.Num(); i++)
			{
				FColor ConvexColor = bPerHullColor ? DebugUtilColor[i%NUM_DEBUG_UTIL_COLORS] : Color;
				ConvexElems(i).DrawElemWire(PDI, ParentTM, Scale3D, ConvexColor);
			}
		}
	}
}
