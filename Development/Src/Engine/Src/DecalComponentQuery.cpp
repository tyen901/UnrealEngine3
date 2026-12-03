#include "EnginePrivate.h"
#include "EngineDecalClasses.h"

UBOOL UDecalComponent::FilterComponent(UPrimitiveComponent* Component) const
{
	AActor* ReceiverOwner = Component->GetOwner();
	if (!ReceiverOwner)
	{
		return FilterMode != FM_Affect;
	}
	if (FilterMode == FM_Ignore)
	{
		return !Filter.ContainsItem(ReceiverOwner);
	}
	return FilterMode != FM_Affect || Filter.ContainsItem(ReceiverOwner);
}

void UDecalComponent::GenerateDecalFrustumVerts(FVector Verts[8]) const
{
	const FVector HalfTangent = HitTangent * (Width * 0.5f);
	const FVector HalfBinormal = HitBinormal * (Height * 0.5f);
	const FVector NearOffset = HitNormal * NearPlane;
	const FVector FarOffset = HitNormal * FarPlane;
	Verts[0] = Location + HalfBinormal + HalfTangent - NearOffset;
	Verts[1] = Location + HalfBinormal - HalfTangent - NearOffset;
	Verts[2] = Location - HalfBinormal - HalfTangent - NearOffset;
	Verts[3] = Location - HalfBinormal + HalfTangent - NearOffset;
	Verts[4] = Location + HalfBinormal + HalfTangent - FarOffset;
	Verts[5] = Location + HalfBinormal - HalfTangent - FarOffset;
	Verts[6] = Location - HalfBinormal - HalfTangent - FarOffset;
	Verts[7] = Location - HalfBinormal + HalfTangent - FarOffset;
}

void UDecalComponent::UpdateBounds()
{
	FVector Verts[8];
	GenerateDecalFrustumVerts(Verts);
	const FBoxSphereBounds FrustumBounds(FBox(Verts, ARRAY_COUNT(Verts)));
	const FLOAT OcclusionMargin = 1.0f;
	const FLOAT OcclusionScale = 1.1f;
	Bounds = FBoxSphereBounds(FrustumBounds.Origin,
		(FrustumBounds.BoxExtent + FVector(OcclusionMargin)) * OcclusionScale,
		(FrustumBounds.SphereRadius + OcclusionMargin) * OcclusionScale);
}

#if UE3_RETAIL_TD

#include "UnDecalRenderData.h"
#include "UnTerrain.h"

UBOOL UDecalComponent::IsEnabled() const
{
	return bStaticDecal ? GSystemSettings.bAllowStaticDecals : GSystemSettings.bAllowDynamicDecals;
}

void UDecalComponent::AllocateSortKey()
{
	if (!bStaticDecal)
	{
		static INT DynamicSortKey = 10000;
		SortOrder = ++DynamicSortKey;
		const UMaterial* Material = DecalMaterial->GetMaterial();
		if (Material && Material->LightingModel != MLM_Unlit)
		{
			const FLOAT MaxDepthBiasScale = 10.0f;
			// The Windows retail path uses the CRT random stream, not appSRand.
			const FLOAT Random = rand() * (1.0f / RAND_MAX);
			DepthBias = DepthBias * Random * MaxDepthBiasScale;
		}
	}
}

void UDecalComponent::AttachReceiver(UPrimitiveComponent* Receiver)
{
	if (!Receiver || !Receiver->bAcceptsDecals ||
		(!Receiver->bAcceptsDecalsDuringGameplay && GWorld->HasBegunPlay()))
	{
		return;
	}
	const AActor* ReceiverOwner = Receiver->GetOwner();
	if (!bProjectOnHidden && (Receiver->HiddenGame || (ReceiverOwner && ReceiverOwner->bHidden)))
	{
		return;
	}
	if (!FilterComponent(Receiver))
	{
		return;
	}

	FDecalState State;
	CaptureDecalState(&State);
	TArray<FDecalRenderData*> Geometry;
	Receiver->GenerateDecalRenderData(&State, Geometry);
	check(Geometry.Num() <= 1);
	if (Geometry.Num())
	{
		AttachDecalRenderData(Receiver, Geometry(0), &State);
	}
}

void UDecalComponent::ComputeReceivers()
{
	if (!IsEnabled())
	{
		return;
	}
	UpdateOrthoPlanes();
	if (!DecalMaterial)
	{
		return;
	}
	AllocateSortKey();

	const auto AttachIfCurrentScene = [this](UPrimitiveComponent* Receiver)
	{
		if (Receiver && Receiver->IsAttached() && Receiver->GetScene() == GetScene())
		{
			AttachReceiver(Receiver);
		}
	};
	if (HitComponent)
	{
		AttachIfCurrentScene(HitComponent);
		return;
	}
	if (HitNodeIndex != INDEX_NONE)
	{
		if (GWorld->Levels.IsValidIndex(HitLevelIndex))
		{
			const ULevel* Level = GWorld->Levels(HitLevelIndex);
			if (Level->Model->Nodes.IsValidIndex(HitNodeIndex))
			{
				const INT Index = Level->Model->Nodes(HitNodeIndex).ComponentIndex;
				AttachIfCurrentScene(Level->ModelComponents(Index));
			}
		}
		return;
	}
	if (ReceiverImages.Num())
	{
		for (INT Index = 0; Index < ReceiverImages.Num(); ++Index)
		{
			UPrimitiveComponent* Receiver = ReceiverImages(Index);
			if (Receiver && Receiver->IsA(UModelComponent::StaticClass()))
			{
				ReceiverImages.Remove(Index--);
			}
			AttachIfCurrentScene(Receiver);
		}
		return;
	}

	ULevel* StaticDecalLevel = bStaticDecal && Owner ? Owner->GetLevel() : NULL;
	UpdateBounds();
	TArray<UPrimitiveComponent*> TerrainReceivers;
	TArray<UPrimitiveComponent*> OtherReceivers;
	if (bProjectOnStaticMeshes || bProjectOnSkeletalMeshes || bProjectOnTerrain)
	{
		FMemMark Mark(GMainThreadMemStack);
		for (FCheckResult* Hit = GWorld->Hash->ActorOverlapCheck(
			GMainThreadMemStack, NULL, Bounds.Origin, Bounds.SphereRadius, TRACE_AllComponents);
			Hit; Hit = Hit->GetNext())
		{
			UPrimitiveComponent* Receiver = Hit->Component;
			if (!Receiver || !Receiver->bAcceptsDecals || Receiver->DetailMode > GSystemSettings.DetailMode)
			{
				continue;
			}
			const AActor* ReceiverOwner = Receiver->GetOwner();
			if (StaticDecalLevel && ReceiverOwner && !ReceiverOwner->IsInLevel(StaticDecalLevel))
			{
				continue;
			}
			(Receiver->IsA(UTerrainComponent::StaticClass()) ? TerrainReceivers : OtherReceivers).AddItem(Receiver);
		}
		Mark.Pop();
	}

	if (bProjectOnBSP)
	{
		TArray<INT> ModelComponentIndices;
		for (INT LevelIndex = 0; LevelIndex < GWorld->Levels.Num(); ++LevelIndex)
		{
			const ULevel* Level = GWorld->Levels(LevelIndex);
			if (!StaticDecalLevel || Level == StaticDecalLevel)
			{
				HitNodeIndices.Reset();
				ModelComponentIndices.Reset();
				Level->Model->GetBoxIntersectingNodesAndComponents(Bounds.GetBox(), HitNodeIndices, ModelComponentIndices);
				for (INT Index = 0; Index < ModelComponentIndices.Num(); ++Index)
				{
					OtherReceivers.AddItem(Level->ModelComponents(ModelComponentIndices(Index)));
				}
			}
		}
	}

	if (bStaticDecal || !OtherReceivers.Num())
	{
		for (INT Index = 0; Index < TerrainReceivers.Num(); ++Index)
		{
			AttachIfCurrentScene(TerrainReceivers(Index));
		}
	}
	for (INT Index = 0; Index < OtherReceivers.Num(); ++Index)
	{
		AttachIfCurrentScene(OtherReceivers(Index));
	}
}

#endif
