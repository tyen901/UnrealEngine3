#include "EnginePrivate.h"
#include "EngineDecalClasses.h"

#if UE3_RETAIL_TD
#include "UnDecalRenderData.h"
#include "UnTerrain.h"
#include <cmath>
#endif

void UDecalComponent::UpdateOrthoPlanes()
{
	enum EPlaneIndex { Left, Right, Front, Back, Near, Far, PlaneCount };

#if UE3_RETAIL_TD
	bFlipBackfaceDirection = bStaticDecal && Owner
		&& Owner->DrawScale3D.Z * Owner->DrawScale3D.Y * Owner->DrawScale3D.X < 0.f;
	const FVector Normal = Orientation.Vector() * (bFlipBackfaceDirection ? 1.f : -1.f);
	const DOUBLE Angle = DecalRotation * (PI / 180.);
	const FLOAT Sin = static_cast<FLOAT>(std::sin(Angle));
	const FLOAT Cos = static_cast<FLOAT>(std::cos(Angle));
#else
	bFlipBackfaceDirection = bStaticDecal && Owner
		&& Owner->DrawScale3D.X * Owner->DrawScale3D.Y * Owner->DrawScale3D.Z < 0.f;
	const FVector Normal = Orientation.Vector().SafeNormal() * (bFlipBackfaceDirection ? 1.f : -1.f);
	const FLOAT Angle = static_cast<FLOAT>(PI * DecalRotation / 180.);
	const FLOAT Sin = appSin(Angle);
	const FLOAT Cos = appCos(Angle);
#endif
	const FMatrix RotationOffset(
		FPlane(1.f, 0.f, 0.f, 0.f),
		FPlane(0.f, Cos, Sin, 0.f),
		FPlane(0.f, -Sin, Cos, 0.f),
		FPlane(0.f, 0.f, 0.f, 1.f));
	const FMatrix Frame = RotationOffset * FRotationMatrix(Orientation);
#if UE3_RETAIL_TD
	const FVector Tangent = -Frame.GetAxis(1);
	const FVector Binormal = Frame.GetAxis(2);
#else
	const FVector Tangent = -Frame.GetAxis(1).SafeNormal();
	const FVector Binormal = Frame.GetAxis(2).SafeNormal();
#endif
	if (Planes.Num() != PlaneCount)
	{
		Planes.Empty(PlaneCount);
		Planes.Add(PlaneCount);
	}

	const FLOAT TangentDistance = Tangent | Location;
	const FLOAT BinormalDistance = Binormal | Location;
	const FLOAT NormalDistance = Normal | Location;
	Planes(Left) = FPlane(-Tangent, Width * 0.5f - TangentDistance);
	Planes(Right) = FPlane(Tangent, Width * 0.5f + TangentDistance);
	Planes(Front) = FPlane(-Binormal, Height * 0.5f - BinormalDistance);
	Planes(Back) = FPlane(Binormal, Height * 0.5f + BinormalDistance);
	Planes(Near) = FPlane(Normal, -NearPlane + NormalDistance);
	Planes(Far) = FPlane(-Normal, FarPlane - NormalDistance);
	HitLocation = Location;
	HitNormal = Normal;
	HitTangent = Tangent;
	HitBinormal = Binormal;
}

#if UE3_RETAIL_TD
void UDecalComponent::AttachToStaticReceivers()
{
	if (bStaticDecal ? !GSystemSettings.bAllowStaticDecals : !GSystemSettings.bAllowDynamicDecals)
	{
		return;
	}

	UpdateOrthoPlanes();
	if (!DecalMaterial)
	{
		return;
	}
	const UMaterial* Material = DecalMaterial->GetMaterial();
	const UBOOL bLitMaterial = Material && Material->LightingModel != MLM_Unlit;
	for (INT Index = 0; Index < StaticReceivers.Num(); ++Index)
	{
		const FStaticReceiverData& Cooked = *StaticReceivers(Index);
		UPrimitiveComponent* Receiver = Cooked.Component;
		if (!Receiver || !Receiver->IsAttached() || Receiver->GetScene() != GetScene())
		{
			continue;
		}
		if (bLitMaterial && Receiver->IsA(UTerrainComponent::StaticClass()))
		{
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
		else
		{
			FDecalRenderData* RenderData = new FDecalRenderData(NULL, TRUE, TRUE);
			RenderData->Vertices = Cooked.Vertices;
			RenderData->IndexBuffer.Indices = Cooked.Indices;
			RenderData->NumTriangles = Cooked.NumTriangles;
			RenderData->LightMap1D = Cooked.LightMap1D;
			AttachDecalRenderData(Receiver, RenderData, NULL);
		}
	}
}

void UDecalComponent::AttachDecalRenderData(UPrimitiveComponent* Receiver, FDecalRenderData* RenderData, const FDecalState* State)
{
	RenderData->InitResources_GameThread();
	Receiver->AttachDecal(this, RenderData, State);
	FDecalReceiver& Attached = *new(DecalReceivers) FDecalReceiver;
	Attached.Component = Receiver;
	Attached.RenderData = RenderData;
}

void UDecalComponent::Attach()
{
	if (!GIsUCC && DetailMode <= GSystemSettings.DetailMode)
	{
		DetachFromReceivers();
		if (!GIsGame)
		{
			ComputeReceivers();
		}
		else if (!bStaticDecal)
		{
			if (StaticReceivers.Num())
			{
				AttachToStaticReceivers();
			}
			else
			{
				ComputeReceivers();
			}
		}
	}
	Super::Attach();
}

void UDecalComponent::Detach(UBOOL bWillReattach)
{
	if (!GIsUCC)
	{
		DetachFromReceivers();
	}
	Super::Detach(bWillReattach);
}

void UDecalComponent::DetachFromReceivers()
{
	for (INT Index = 0; Index < DecalReceivers.Num(); ++Index)
	{
		FDecalReceiver& Receiver = DecalReceivers(Index);
		if (Receiver.Component)
		{
			Receiver.Component->DetachDecal(this);
			Receiver.Component = NULL;
		}
	}
	ReleaseResources(GIsEditor);
}

void UDecalComponent::ReleaseResources(UBOOL bBlockOnRelease)
{
	for (INT Index = 0; Index < DecalReceivers.Num(); ++Index)
	{
		FDecalReceiver& Receiver = DecalReceivers(Index);
		if (Receiver.RenderData)
		{
			// Releasing the lightmap may queue rendering work itself.
			Receiver.RenderData->LightMap1D = NULL;
			ENQUEUE_UNIQUE_RENDER_COMMAND_ONEPARAMETER(
				DeleteDecalRenderData, FDecalRenderData*, Data, Receiver.RenderData,
				{ delete Data; });
			Receiver.RenderData = NULL;
		}
	}
	DecalReceivers.Empty();
	if (!ReleaseResourcesFence)
	{
		ReleaseResourcesFence = new FRenderCommandFence;
	}
	ReleaseResourcesFence->BeginFence();
	if (bBlockOnRelease)
	{
		ReleaseResourcesFence->Wait();
	}
}

#endif
