#include "EnginePrivate.h"
#include "EngineMeshClasses.h"
#include "EngineTerrainClasses.h"
#include "RetailFoliage.h"
#include "ScenePrivate.h"

#if UE3_RETAIL_TD

IMPLEMENT_CLASS(UFoliageComponent);
IMPLEMENT_CLASS(AFoliageFactory);

#if PLATFORM_32BITS
static_assert(sizeof(FFoliageInstanceBase) == 0x30);
static_assert(sizeof(FGatheredFoliageInstance) == 0x40);
static_assert(offsetof(UFoliageComponent, Instances) == 0x1bc);
static_assert(offsetof(UFoliageComponent, StaticallyRelevantLights) == 0x1c8);
static_assert(offsetof(UFoliageComponent, StaticallyIrrelevantLights) == 0x1d4);
static_assert(offsetof(UFoliageComponent, InstanceStaticMesh) == 0x1f8);
static_assert(offsetof(UFoliageComponent, SwayScale) == 0x220);
static_assert(sizeof(UFoliageComponent) == 0x230);
static_assert(offsetof(FFoliageMesh, Component) == 0x38);
static_assert(sizeof(FFoliageMesh) == 0x3c);
static_assert(offsetof(AFoliageFactory, Meshes) == 0x1fc);
static_assert(offsetof(AFoliageFactory, MaxInstanceCount) == 0x220);
static_assert(sizeof(AFoliageFactory) == 0x224);
#endif

namespace
{
class FFoliageSceneProxy : public FPrimitiveSceneProxy
{
public:
	explicit FFoliageSceneProxy(const UFoliageComponent* Component)
		: FPrimitiveSceneProxy(Component)
		, LOD(Component->InstanceStaticMesh->LODModels(0))
		, Instances(Component->Instances)
		, IrrelevantLights(Component->StaticallyIrrelevantLights)
		, MaxDrawRadius(Component->MaxDrawRadius)
		, MinTransitionRadius(Component->MinTransitionRadius)
	{
		UMaterialInterface* EffectiveMaterial = Component->Material;
		if (!EffectiveMaterial && LOD.Elements.Num())
		{
			EffectiveMaterial = LOD.Elements(0).Material;
		}
		if (!EffectiveMaterial)
		{
			EffectiveMaterial = GEngine->DefaultMaterial;
		}
		Material = EffectiveMaterial->GetRenderProxy(FALSE);
		MaterialViewRelevance = EffectiveMaterial->GetViewRelevance();
	}

	virtual FPrimitiveViewRelevance GetViewRelevance(const FSceneView* View)
	{
		FPrimitiveViewRelevance Result;
		if ((View->Family->ShowFlags & SHOW_Foliage) && IsShown(View))
		{
			Result.bDynamicRelevance = TRUE;
			Result.bShadowRelevance = IsShadowCast(View);
			Result.SetDPG(GetDepthPriorityGroup(View), TRUE);
			MaterialViewRelevance.SetPrimitiveViewRelevance(Result);
		}
		return Result;
	}

	virtual void GetLightRelevance(const FLightSceneInfo* Light, UBOOL& bDynamic,
		UBOOL& bRelevant, UBOOL& bLightMapped) const
	{
		bRelevant = !IrrelevantLights.ContainsItem(Light->LightGuid);
		bDynamic = bRelevant;
		bLightMapped = FALSE;
	}

	virtual void DrawDynamicElements(FPrimitiveDrawInterface* PDI, const FSceneView* View, UINT DPG, DWORD)
	{
		if (DPG != GetDepthPriorityGroup(View))
		{
			return;
		}

		const FLOAT StartDistanceSquared = Square(MinTransitionRadius);
		const FLOAT MaxDistanceSquared = Square(MaxDrawRadius);
		const FLOAT TransitionDistance = Max(MaxDrawRadius - MinTransitionRadius, 0.0f);
		for (INT Index = 0; Index < Instances.Num(); ++Index)
		{
			const FGatheredFoliageInstance& Instance = Instances(Index);
			const FLOAT DistanceSquared = (FVector(View->ViewOrigin) - Instance.Location).SizeSquared();
			if (DistanceSquared >= MaxDistanceSquared)
			{
				continue;
			}

			const FLOAT Scale = DistanceSquared > StartDistanceSquared && TransitionDistance > 0.0f
				? 1.0f - Clamp((appSqrt(DistanceSquared) - MinTransitionRadius) / TransitionDistance, 0.0f, 1.0f)
				: 1.0f;
			const FMatrix InstanceToWorld(Instance.XAxis * Scale, Instance.YAxis * Scale,
				Instance.ZAxis * Scale, Instance.Location);
			const FMatrix WorldToInstance = InstanceToWorld.Inverse();
			for (INT ElementIndex = 0; ElementIndex < LOD.Elements.Num(); ++ElementIndex)
			{
				const FStaticMeshElement& Element = LOD.Elements(ElementIndex);
				if (Element.NumTriangles == 0)
				{
					continue;
				}

				FMeshBatch Mesh;
				FMeshBatchElement& Batch = Mesh.Elements(0);
				Batch.LocalToWorld = InstanceToWorld;
				Batch.WorldToLocal = WorldToInstance;
				Batch.IndexBuffer = &LOD.IndexBuffer;
				Batch.FirstIndex = Element.FirstIndex;
				Batch.NumPrimitives = Element.NumTriangles;
				Batch.MinVertexIndex = Element.MinVertexIndex;
				Batch.MaxVertexIndex = Element.MaxVertexIndex;
				Mesh.VertexFactory = &LOD.VertexFactory;
				Mesh.MaterialRenderProxy = Material;
				Mesh.Type = PT_TriangleList;
				Mesh.DepthPriorityGroup = DPG;
				Mesh.ReverseCulling = InstanceToWorld.Determinant() < 0.0f;
				Mesh.CastShadow = Element.bEnableShadowCasting && IsShadowCast(View);
				PDI->DrawMesh(Mesh);
			}
		}
	}

	virtual DWORD GetMemoryFootprint() const
	{
		return sizeof(*this) + Instances.GetAllocatedSize() + IrrelevantLights.GetAllocatedSize();
	}

private:
	const FStaticMeshRenderData& LOD;
	TArray<FGatheredFoliageInstance> Instances;
	TArray<FGuid> IrrelevantLights;
	const FMaterialRenderProxy* Material;
	FMaterialViewRelevance MaterialViewRelevance;
	FLOAT MaxDrawRadius;
	FLOAT MinTransitionRadius;
};

class FFoliageTriangleCollector : public FPrimitiveTriangleDefinitionInterface
{
public:
	FFoliageTriangleCollector(AFoliageFactory& InFactory, FFoliageMesh& InMesh,
		const TArray<FConvexVolume>& InVolumes, const TArray<FConvexVolume>& InSamplingVolumes)
		: Factory(InFactory), Mesh(InMesh), Volumes(InVolumes), SamplingVolumes(InSamplingVolumes)
	{
	}

	virtual void DefineTriangle(const FPrimitiveTriangleVertex& V0, const FPrimitiveTriangleVertex& V1,
		const FPrimitiveTriangleVertex& V2)
	{
		for (INT VolumeIndex = 0; VolumeIndex < Volumes.Num(); ++VolumeIndex)
		{
			FPoly Polygon;
			Polygon.Init();
			Polygon.Vertices.AddItem(V0.WorldPosition);
			Polygon.Vertices.AddItem(V1.WorldPosition);
			Polygon.Vertices.AddItem(V2.WorldPosition);
			if (!SamplingVolumes(VolumeIndex).ClipPolygon(Polygon))
			{
				continue;
			}

			for (INT Index = 1; Index + 1 < Polygon.Vertices.Num(); ++Index)
			{
				ScatterTriangle(Polygon.Vertices(0), Polygon.Vertices(Index), Polygon.Vertices(Index + 1),
					V0, V1, V2);
			}
		}
	}

private:
	static UBOOL IsInsideVolume(const FConvexVolume& Volume, const FVector& Position)
	{
		for (INT Index = 0; Index < Volume.Planes.Num(); ++Index)
		{
			if (Volume.Planes(Index).PlaneDot(Position) > 0.0f)
			{
				return FALSE;
			}
		}
		return TRUE;
	}

	UBOOL AcceptSample(const FVector& Position, const FVector& SurfaceNormal) const
	{
		const FVector Direction = VRand();
		const FLOAT Radius = Max(Factory.VolumeFalloffRadius, 0.0f) *
			appPow(appFrand(), Factory.VolumeFalloffExponent);
		const FVector Offset = Direction * Radius;
		const FVector Probe = Position + Offset;
		for (INT Index = 0; Index < Volumes.Num(); ++Index)
		{
			if (IsInsideVolume(Volumes(Index), Probe))
			{
				const FLOAT Up = appPow(Max(SurfaceNormal.Z, 0.0f), Factory.FacingFalloffExponent);
				const FLOAT Down = appPow(Max(-SurfaceNormal.Z, 0.0f), Factory.FacingFalloffExponent);
				const FLOAT Side = 1.0f - Up - Down;
				return Up * Factory.SurfaceDensityUpFacing + Down * Factory.SurfaceDensityDownFacing +
					Side * Factory.SurfaceDensitySideFacing > appFrand();
			}
		}
		return FALSE;
	}

	void ScatterTriangle(const FVector& P0, const FVector& P1, const FVector& P2,
		const FPrimitiveTriangleVertex& V0, const FPrimitiveTriangleVertex& V1,
		const FPrimitiveTriangleVertex& V2)
	{
		const FVector Edge1 = P1 - P0;
		const FVector Edge2 = P2 - P0;
		const FLOAT Area = (Edge1 ^ Edge2).Size() * 0.5f;
		const FLOAT MaxTriangleArea = 134217728.0f;
		if (Area <= 0.0f || Area > MaxTriangleArea)
		{
			return;
		}

		const FVector SourceEdge1 = V1.WorldPosition - V0.WorldPosition;
		const FVector SourceEdge2 = V2.WorldPosition - V0.WorldPosition;
		const FLOAT Edge11 = SourceEdge1 | SourceEdge1;
		const FLOAT Edge12 = SourceEdge1 | SourceEdge2;
		const FLOAT Edge22 = SourceEdge2 | SourceEdge2;
		const FLOAT AreaSquared = Edge11 * Edge22 - Square(Edge12);
		if (AreaSquared <= 0.0f)
		{
			return;
		}

		const FLOAT Count = Area / Mesh.SurfaceAreaPerInstance;
		const INT Whole = appTrunc(Count);
		TArrayNoInit<FGatheredFoliageInstance>& Instances = Mesh.Component->Instances;
		for (INT Sample = 0; Sample <= Whole && Instances.Num() < Factory.MaxInstanceCount; ++Sample)
		{
			if (Sample == Whole && appFrand() >= Count - Whole)
			{
				break;
			}

			const FLOAT EdgeWeight = appSqrt(appFrand());
			const FLOAT B = EdgeWeight * appFrand();
			const FLOAT C = EdgeWeight - B;
			const FVector Position = P0 + Edge1 * B + Edge2 * C;
			const FVector Relative = Position - V0.WorldPosition;
			const FLOAT Dot1 = Relative | SourceEdge1;
			const FLOAT Dot2 = Relative | SourceEdge2;
			const FLOAT SourceB = (Dot1 * Edge22 - Dot2 * Edge12) / AreaSquared;
			const FLOAT SourceC = (Dot2 * Edge11 - Dot1 * Edge12) / AreaSquared;
			const FVector Z = (V0.WorldTangentZ * (1.0f - SourceB - SourceC) +
				V1.WorldTangentZ * SourceB + V2.WorldTangentZ * SourceC).SafeNormal();
			if (!AcceptSample(Position, Z))
			{
				continue;
			}

			FVector X, Y;
			Z.FindBestAxisVectors(X, Y);
			const INT Yaw = appRand();
			const FLOAT Sin = GMath.SinTab(Yaw);
			const FLOAT Cos = GMath.CosTab(Yaw);
			FGatheredFoliageInstance& Instance = Instances(Instances.Add());
			Instance.Location = Position;
			Instance.XAxis = (X * Cos + Y * Sin) * RandRange(Mesh.MinScale.X, Mesh.MaxScale.X);
			Instance.YAxis = (Y * Cos - X * Sin) * RandRange(Mesh.MinScale.Y, Mesh.MaxScale.Y);
			Instance.ZAxis = Z * RandRange(Mesh.MinScale.Z, Mesh.MaxScale.Z);
			for (INT LightSample = 0; LightSample < 4; ++LightSample)
			{
				Instance.StaticLighting[LightSample] = FColor(0, 0, 0, 255);
			}
		}
	}

	AFoliageFactory& Factory;
	FFoliageMesh& Mesh;
	const TArray<FConvexVolume>& Volumes;
	const TArray<FConvexVolume>& SamplingVolumes;
};
}

FPrimitiveSceneProxy* UFoliageComponent::CreateSceneProxy()
{
	if (!InstanceStaticMesh || !InstanceStaticMesh->LODModels.Num())
	{
		return NULL;
	}
	const FStaticMeshRenderData& LOD = InstanceStaticMesh->LODModels(0);
	return LOD.NumVertices && LOD.IndexBuffer.Indices.Num() ? new FFoliageSceneProxy(this) : NULL;
}

void UFoliageComponent::UpdateBounds()
{
	FBox Box(0);
	for (INT Index = 0; Index < Instances.Num(); ++Index)
	{
		Box += Instances(Index).Location;
	}
	Bounds = FBoxSphereBounds(Box.IsValid ? Box : FBox(FVector(0.f), FVector(0.f)));
}

void UFoliageComponent::InvalidateLightingCache()
{
	Modify(FALSE);
	FComponentReattachContext Reattach(this);
	StaticallyRelevantLights.Empty();
	StaticallyIrrelevantLights.Empty();
	for (INT Index = 0; Index < Instances.Num(); ++Index)
	{
		for (INT Sample = 0; Sample < 4; ++Sample)
		{
			Instances(Index).StaticLighting[Sample] = FColor(0, 0, 0, 255);
		}
	}
}

void UFoliageComponent::GetUsedMaterials(TArray<UMaterialInterface*>& OutMaterials) const
{
	UMaterialInterface* EffectiveMaterial = Material;
	if (!EffectiveMaterial && InstanceStaticMesh && InstanceStaticMesh->LODModels.Num())
	{
		const FStaticMeshRenderData& LOD = InstanceStaticMesh->LODModels(0);
		if (LOD.Elements.Num())
		{
			EffectiveMaterial = LOD.Elements(0).Material;
		}
	}
	if (EffectiveMaterial)
	{
		OutMaterials.AddUniqueItem(EffectiveMaterial);
	}
}

void AFoliageFactory::PostLoad()
{
	Super::PostLoad();
	for (INT Index = 0; Index < Meshes.Num(); ++Index)
	{
		if (UFoliageComponent* Component = Meshes(Index).Component)
		{
			Components.AddItem(Component);
		}
	}
}

void AFoliageFactory::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);
	RegenerateFoliage();
}

void AFoliageFactory::PostEditMove(UBOOL bFinished)
{
	Super::PostEditMove(bFinished);
	if (bFinished)
	{
		RegenerateFoliage();
	}
}

void AFoliageFactory::RegenerateFoliage()
{
	if (!GWorld || IsTemplate() || ActorIsPendingKill())
	{
		return;
	}

	for (INT Index = Components.Num() - 1; Index >= 0; --Index)
	{
		if (UFoliageComponent* Component = Cast<UFoliageComponent>(Components(Index)))
		{
			DetachComponent(Component);
		}
	}

	TArray<FConvexVolume> Volumes;
	TArray<FConvexVolume> SamplingVolumes;
	FBox VolumeBounds(0);
	if (BrushComponent)
	{
		const FLOAT FalloffRadius = Max(VolumeFalloffRadius, 0.0f);
		VolumeBounds = BrushComponent->Bounds.GetBox().ExpandBy(FalloffRadius);
		const FMatrix& Transform = BrushComponent->LocalToWorld;
		const FMatrix Adjoint = Transform.TransposeAdjoint();
		const FLOAT Determinant = Transform.Determinant();
		const TArrayNoInit<FKConvexElem>& ConvexElements = BrushComponent->BrushAggGeom.ConvexElems;
		for (INT Index = 0; Index < ConvexElements.Num(); ++Index)
		{
			const TArrayNoInit<FPlane>& Planes = ConvexElements(Index).FacePlaneData;
			if (!Planes.Num())
			{
				continue;
			}
			FConvexVolume& Volume = *new(Volumes) FConvexVolume;
			FConvexVolume& SamplingVolume = *new(SamplingVolumes) FConvexVolume;
			for (INT PlaneIndex = 0; PlaneIndex < Planes.Num(); ++PlaneIndex)
			{
				FPlane Plane = Planes(PlaneIndex).TransformByUsingAdjointT(Transform, Determinant, Adjoint);
				Volume.Planes.AddItem(Plane);
				Plane.W += FalloffRadius;
				SamplingVolume.Planes.AddItem(Plane);
			}
		}
	}
	for (INT MeshIndex = 0; MeshIndex < Meshes.Num(); ++MeshIndex)
	{
		FFoliageMesh& Mesh = Meshes(MeshIndex);
		UFoliageComponent* Component = ConstructObject<UFoliageComponent>(UFoliageComponent::StaticClass(), this);
		Mesh.Component = Component;
		Component->InstanceStaticMesh = Mesh.InstanceStaticMesh;
		Component->Material = Mesh.Material;
		Component->MaxDrawRadius = Mesh.MaxDrawRadius;
		Component->MinTransitionRadius = Mesh.MinTransitionRadius;
		Component->MinScale = Mesh.MinScale;
		Component->MaxScale = Mesh.MaxScale;
		Component->SwayScale = Mesh.SwayScale;

		if (Volumes.Num() && Mesh.InstanceStaticMesh && Mesh.SurfaceAreaPerInstance > 0.0f)
		{
			FFoliageTriangleCollector Collector(*this, Mesh, Volumes, SamplingVolumes);
			for (INT LevelIndex = 0; LevelIndex < GWorld->Levels.Num(); ++LevelIndex)
			{
				ULevel* Level = GWorld->Levels(LevelIndex);
				for (INT Index = 0; Index < Level->ModelComponents.Num() && Mesh.bCreateInstancesOnBSP; ++Index)
				{
					UModelComponent* Geometry = Level->ModelComponents(Index);
					if (Geometry && Geometry->bAcceptsFoliage && VolumeBounds.Intersect(Geometry->Bounds.GetBox()))
					{
						Geometry->GetStaticTriangles(&Collector);
					}
				}
				for (INT ActorIndex = 0; ActorIndex < Level->Actors.Num(); ++ActorIndex)
				{
					AActor* Actor = Level->Actors(ActorIndex);
					if (!Actor || Actor == this)
					{
						continue;
					}
					for (INT Index = 0; Index < Actor->Components.Num(); ++Index)
					{
						UPrimitiveComponent* Geometry = Cast<UPrimitiveComponent>(Actor->Components(Index));
						if (Geometry && Geometry->bAcceptsFoliage &&
							((Mesh.bCreateInstancesOnStaticMeshes && Geometry->IsA(UStaticMeshComponent::StaticClass())) ||
							(Mesh.bCreateInstancesOnTerrain && Geometry->IsA(UTerrainComponent::StaticClass()))) &&
							VolumeBounds.Intersect(Geometry->Bounds.GetBox()))
						{
							Geometry->GetStaticTriangles(&Collector);
						}
					}
				}
			}
		}
		AttachComponent(Component);
	}
}

namespace UE3::RetailEngine
{
UClass* StaticClassFoliageComponent() { return UFoliageComponent::StaticClass(); }
UClass* StaticClassFoliageFactory() { return AFoliageFactory::StaticClass(); }
}

#endif
