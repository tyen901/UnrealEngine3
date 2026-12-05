/*=============================================================================
	UnSceneCapture.cpp: render scenes to texture
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "EngineMaterialClasses.h"
#include "EngineAnimClasses.h"
#include "ScenePrivate.h"

static const FLOAT MAX_FAR_PLANE = FLT_MAX;
static const FLOAT MIN_NEAR_PLANE = 1.f;

namespace
{
FMatrix MakeCubeFaceViewMatrix(ECubeFace Face, const FVector& WorldLocation, UBOOL bSpecialLayout)
{
	const FVector XAxis(1.f, 0.f, 0.f);
	const FVector YAxis(0.f, 1.f, 0.f);
	const FVector ZAxis(0.f, 0.f, 1.f);
	FVector Up = bSpecialLayout ? -ZAxis : YAxis;
	FVector Direction;
	switch (Face)
	{
	case CubeFace_PosX: Direction = XAxis; break;
	case CubeFace_NegX: Direction = -XAxis; break;
	case CubeFace_PosY:
		Direction = bSpecialLayout ? -ZAxis : YAxis;
		Up = bSpecialLayout ? -YAxis : -ZAxis;
		break;
	case CubeFace_NegY:
		Direction = bSpecialLayout ? ZAxis : -YAxis;
		Up = bSpecialLayout ? YAxis : ZAxis;
		break;
	case CubeFace_PosZ: Direction = bSpecialLayout ? YAxis : ZAxis; break;
	case CubeFace_NegZ: Direction = bSpecialLayout ? -YAxis : -ZAxis; break;
	default: checkNoEntry(); return FMatrix::Identity;
	}
	return FBasisVectorMatrix(Up ^ Direction, Up, Direction, -WorldLocation);
}
}

#if UE3_RETAIL_TD

#include "SceneFilterRendering.h"
#include "UnCoreNative.h"

IMPLEMENT_CLASS(USceneCaptureComponent);
IMPLEMENT_CLASS(USceneCapture2DComponent);
IMPLEMENT_CLASS(USceneCaptureCubeMapComponent);
IMPLEMENT_CLASS(ASceneCapture2DActor);
IMPLEMENT_CLASS(ASceneCaptureCubeMapActor);
IMPLEMENT_CLASS(USceneCaptureCharacterComponent);
IMPLEMENT_CLASS(USceneCaptureReflectComponent);
IMPLEMENT_CLASS(USceneCapturePortalComponent);
IMPLEMENT_CLASS(ASceneCaptureActor);
IMPLEMENT_CLASS(ASceneCaptureReflectActor);
IMPLEMENT_CLASS(ASceneCapturePortalActor);

static_assert(sizeof(FSceneCaptureProbe) == 0x40);
static_assert(sizeof(USceneCaptureComponent) == 0x80);
static_assert(sizeof(USceneCapture2DComponent) == 0x120);
static_assert(offsetof(USceneCapture2DComponent, TextureTarget) == 0x80);
static_assert(offsetof(USceneCapture2DComponent, ViewMatrix) == 0xa0);
static_assert(offsetof(USceneCapture2DComponent, ProjMatrix) == 0xe0);
static_assert(sizeof(ASceneCapture2DActor) == 0x1c8);
static_assert(sizeof(ASceneCaptureCubeMapActor) == 0x1cc);
static_assert(offsetof(ASceneCaptureCubeMapActor, StaticMesh) == 0x1c4);
static_assert(offsetof(ASceneCaptureCubeMapActor, CubeMaterialInst) == 0x1c8);
static_assert(sizeof(USceneCaptureCubeMapComponent) == 0x9c);
static_assert(offsetof(USceneCaptureCubeMapComponent, TextureTarget) == 0x80);
static_assert(offsetof(USceneCaptureCubeMapComponent, NearPlane) == 0x84);
static_assert(offsetof(USceneCaptureCubeMapComponent, FarPlane) == 0x88);
static_assert(offsetof(USceneCaptureCubeMapComponent, WorldLocation) == 0x90);
static_assert(sizeof(USceneCaptureReflectComponent) == 0x90);
static_assert(offsetof(USceneCaptureReflectComponent, FarCullingDistance) == 0x88);
static_assert(sizeof(USceneCapturePortalComponent) == 0x8c);
static_assert(offsetof(USceneCapturePortalComponent, ViewDestination) == 0x88);
static_assert(sizeof(ASceneCaptureActor) == 0x1c4);
static_assert(sizeof(ASceneCaptureReflectActor) == 0x1d0);
static_assert(offsetof(ASceneCaptureReflectActor, ReflectionVolume) == 0x1cc);
static_assert(sizeof(ASceneCapturePortalActor) == 0x1d0);
static_assert(offsetof(USceneCaptureComponent, ViewState) == 0x7c);
static_assert(sizeof(USceneCaptureCharacterComponent) == 0x130);
static_assert(offsetof(USceneCaptureCharacterComponent, LastRenderTime) == 0x9c);
static_assert(offsetof(USceneCaptureCharacterComponent, ViewMatrix) == 0xb0);
static_assert(offsetof(USceneCaptureCharacterComponent, ProjMatrix) == 0xf0);

namespace
{
	constexpr QWORD CharacterCaptureShowMask = 0x0000214200003000ULL;
	constexpr FLOAT CharacterCaptureInterval = 1.0f;
	constexpr FLOAT CharacterCaptureMovementSquared = 60000.0f;
	constexpr FLOAT CharacterCaptureBlendDuration = 0.5f;

	const FMatrix& CaptureAxisPermutation()
	{
		static const FMatrix Axis(
			FPlane(0, 0, 1, 0), FPlane(1, 0, 0, 0),
			FPlane(0, 1, 0, 0), FPlane(0, 0, 0, 1));
		return Axis;
	}

	FSceneViewStateInterface* GetCaptureViewState(USceneCaptureComponent& Component)
	{
		if (!Component.ViewState)
		{
			Component.ViewState = AllocateViewState();
		}
		return Component.ViewState;
	}

	const Native* FindSceneCaptureComponentNative(const TCHAR* Name)
	{
		static const Native SetFrameRate = static_cast<Native>(&USceneCaptureComponent::execSetFrameRate);
		return appStrcmp(Name, TEXT("intUSceneCaptureComponentexecSetFrameRate")) == 0 ? &SetFrameRate : NULL;
	}

	const Native* FindSceneCaptureCharacterComponentNative(const TCHAR* Name)
	{
		struct FEntry
		{
			const TCHAR* Name;
			Native Function;
		};
		static const FEntry Entries[] =
		{
			{ TEXT("intUSceneCaptureCharacterComponentexecSetView"), static_cast<Native>(&USceneCaptureCharacterComponent::execSetView) },
			{ TEXT("intUSceneCaptureCharacterComponentexecSetCaptureParameters"), static_cast<Native>(&USceneCaptureCharacterComponent::execSetCaptureParameters) },
		};
		for (const FEntry& Entry : Entries)
		{
			if (appStrcmp(Name, Entry.Name) == 0)
			{
				return &Entry.Function;
			}
		}
		return NULL;
	}

	class FTdInterpolateVertexShader : public FGlobalShader
	{
		DECLARE_SHADER_TYPE(FTdInterpolateVertexShader, Global);

	public:
		FTdInterpolateVertexShader() {}
		explicit FTdInterpolateVertexShader(const ShaderMetaType::CompiledShaderInitializerType& Initializer)
			: FGlobalShader(Initializer)
		{
			SceneCoordinateScaleBias.Bind(Initializer.ParameterMap, TEXT("SceneCoordinateScaleBias"), TRUE);
		}

		static UBOOL ShouldCache(EShaderPlatform Platform) { return TRUE; }

		UBOOL Serialize(FArchive& Ar) override
		{
			const UBOOL bOutdated = FGlobalShader::Serialize(Ar);
			Ar << SceneCoordinateScaleBias;
			return bOutdated;
		}

	private:
		FShaderParameter SceneCoordinateScaleBias;
	};

	class FTdInterpolatePixelShader : public FGlobalShader
	{
		DECLARE_SHADER_TYPE(FTdInterpolatePixelShader, Global);

	public:
		FTdInterpolatePixelShader() {}
		explicit FTdInterpolatePixelShader(const ShaderMetaType::CompiledShaderInitializerType& Initializer)
			: FGlobalShader(Initializer)
		{
			TextureA.Bind(Initializer.ParameterMap, TEXT("TextureA"), TRUE);
			TextureB.Bind(Initializer.ParameterMap, TEXT("TextureB"), TRUE);
			InterpolationTime.Bind(Initializer.ParameterMap, TEXT("iT"), TRUE);
		}

		static UBOOL ShouldCache(EShaderPlatform Platform) { return TRUE; }

		UBOOL Serialize(FArchive& Ar) override
		{
			const UBOOL bOutdated = FGlobalShader::Serialize(Ar);
			Ar << TextureA << TextureB << InterpolationTime;
			return bOutdated;
		}

		void SetParameters(const FTextureRHIRef& NewSample, const FTextureRHIRef& PreviousSample, FLOAT Time)
		{
			const FSamplerStateRHIRef Sampler = TStaticSamplerState<SF_Point, AM_Clamp, AM_Clamp, AM_Clamp>::GetRHI();
			SetTextureParameterDirectly(GetPixelShader(), TextureA, Sampler, NewSample);
			SetTextureParameterDirectly(GetPixelShader(), TextureB, Sampler, PreviousSample);
			SetPixelShaderValue(GetPixelShader(), InterpolationTime, Time);
		}

	private:
		FShaderResourceParameter TextureA;
		FShaderResourceParameter TextureB;
		FShaderParameter InterpolationTime;
	};

	IMPLEMENT_SHADER_TYPE(, FTdInterpolateVertexShader, TEXT("TdInterpolateVertexShader"), TEXT("Main"), SF_Vertex, 502, 40);
	IMPLEMENT_SHADER_TYPE(, FTdInterpolatePixelShader, TEXT("TdInterpolatePixelShader"), TEXT("Main"), SF_Pixel, 502, 40);

	class FCharacterLightingRenderTarget : public FRenderTarget
	{
	public:
		const FSurfaceRHIRef& GetRenderTargetSurface() const override
		{
			return GSceneRenderTargets.GetCharacterLightingSurface();
		}
		UINT GetSizeX() const override { return FSceneRenderTargets::CharacterLightingSize; }
		UINT GetSizeY() const override { return FSceneRenderTargets::CharacterLightingSize; }
		FLOAT GetDisplayGamma() const override { return 1.0f; }
	};

	void BindCharacterLightingTarget(const FTextureRenderTargetResource& Target)
	{
		RHISetRasterizerState(TStaticRasterizerState<FM_Solid, CM_None>::GetRHI());
		RHISetDepthState(TStaticDepthState<FALSE, CF_Always>::GetRHI());
		RHISetBlendState(TStaticBlendState<>::GetRHI());
		RHISetRenderTarget(Target.GetRenderTargetSurface(), FSurfaceRHIRef());
	}

	void DownsampleCharacterLighting(const FCharacterLightingRenderTarget& Source, FTextureRenderTargetResource& Target)
	{
		const UINT Width = Target.GetSizeX();
		const UINT Height = Target.GetSizeY();
		const UINT SourceWidth = Source.GetSizeX();
		const UINT SourceHeight = Source.GetSizeY();
		const INT Side = Clamp(appRound(FLOAT(SourceWidth) / Width), 1, 4);
		FVector2D Offsets[16];
		FLinearColor Weights[16];
		const FLinearColor SampleWeight = FLinearColor::White / Square(Side);
		for (INT Y = 0; Y != Side; ++Y)
		{
			for (INT X = 0; X != Side; ++X)
			{
				const INT Index = Y * Side + X;
				Offsets[Index] = FVector2D((X - 0.5f * Side) / SourceWidth, (Y - 0.5f * Side) / SourceHeight);
				Weights[Index] = SampleWeight;
			}
		}

		BindCharacterLightingTarget(Target);
		SetFilterShaders(TStaticSamplerState<SF_Point, AM_Clamp, AM_Clamp, AM_Clamp>::GetRHI(),
			GSceneRenderTargets.GetCharacterLightingTexture(), Offsets, Weights, Side * Side);
		DrawDenormalizedQuad(0, 0, Width, Height, 0, 0, SourceWidth, SourceHeight,
			Width, Height, SourceWidth, SourceHeight);
		RHICopyToResolveTarget(Target.GetRenderTargetSurface(), TRUE, FResolveParams());
	}

	class FSceneCaptureCharacterProbe : public FSceneCaptureProbe
	{
	public:
		FSceneCaptureCharacterProbe(const USceneCaptureCharacterComponent& Component, const AActor* InOwner)
			: FSceneCaptureProbe(InOwner, Component.TextureTarget, MakeRetailShowFlags(CharacterCaptureShowMask),
				FLinearColor(Component.ClearColor), Component.FrameRate, Component.PostProcess,
				Component.ViewState, Component.bSkipUpdateIfOwnerOccluded,
				Component.MaxUpdateDist, Component.MaxStreamingUpdateDist)
			, ViewMatrix(Component.ViewMatrix)
			, ProjectionMatrix(Component.ProjMatrix)
			, SampleTarget(Component.RenderTarget1)
			, PreviousTarget(Component.RenderTarget2)
			, bHadPreviousCapture(Component.bHasEverCaptured)
		{}

		void CaptureScene(FSceneRenderer* MainRenderer) override
		{
			if (bCaptureComplete && bBlendComplete)
			{
				return;
			}

			const FSceneViewFamily& ParentFamily = MainRenderer->ViewFamily;
			FTextureRenderTargetResource* Sample = SampleTarget ? SampleTarget->GetRenderTargetResource() : NULL;
			if (Sample && MainRenderer->Views.Num() && !bCaptureComplete)
			{
				LastCaptureTime = ParentFamily.CurrentWorldTime;

				FCharacterLightingRenderTarget Target;
				FSceneViewFamilyContext Family(&Target, MainRenderer->Scene, ShowFlags, ParentFamily.CurrentWorldTime,
					ParentFamily.DeltaWorldTime, ParentFamily.CurrentRealTime);
				const FMatrix CaptureRotation = FRotationMatrix(FRotator(0, -16384, 0)) *
					FRotationMatrix(FRotator(-16384, 0, 0));
				Family.Views.AddItem(new FSceneView(&Family, ViewState, INDEX_NONE, &ParentFamily,
					NULL, ViewActor, PostProcess, NULL, NULL, 0, 0, Target.GetSizeX(), Target.GetSizeY(),
					ViewMatrix * CaptureRotation, ProjectionMatrix, BackgroundColor,
					FLinearColor(0, 0, 0, 0), FLinearColor::White, TArray<FPrimitiveSceneInfo*>(),
					1.0f, 0.0f, FALSE, FALSE));
				FSceneRenderer Renderer(&Family, NULL, MainRenderer->CanvasTransform, TRUE, FALSE);
				Renderer.Render();
				RHICopyToResolveTarget(Target.GetRenderTargetSurface(), TRUE, FResolveParams());
				DownsampleCharacterLighting(Target, *Sample);
				bCaptureComplete = ++CaptureFrameCount >= GNumActiveGPUsForRendering;
			}

			if (!bCaptureComplete || bBlendComplete)
			{
				return;
			}

			FTextureRenderTargetResource* Previous = PreviousTarget ? PreviousTarget->GetRenderTargetResource() : NULL;
			FTextureRenderTargetResource* Output = TextureTarget->GetRenderTargetResource();
			if (!Sample || !Previous || !Output)
			{
				return;
			}
			const FLOAT Elapsed = ParentFamily.CurrentWorldTime - LastCaptureTime;
			const FLOAT BlendTime = bHadPreviousCapture ? Clamp(Elapsed, 0.0f, CharacterCaptureBlendDuration)
				: CharacterCaptureBlendDuration;

			BindCharacterLightingTarget(*Output);
			TShaderMapRef<FTdInterpolateVertexShader> VertexShader(GetGlobalShaderMap());
			TShaderMapRef<FTdInterpolatePixelShader> PixelShader(GetGlobalShaderMap());
			static FGlobalBoundShaderState BoundShaderState;
			SetGlobalBoundShaderState(BoundShaderState, GFilterVertexDeclaration.VertexDeclarationRHI,
				*VertexShader, *PixelShader, sizeof(FFilterVertex));
			PixelShader->SetParameters(Sample->TextureRHI, Previous->TextureRHI, BlendTime);
			// The native filter uses a normalized 4x4 interpolation quad on the bound output viewport.
			DrawDenormalizedQuad(0, 0, 4, 4, 0, 0, 4, 4, 4, 4, 4, 4);
			RHICopyToResolveTarget(Output->GetRenderTargetSurface(), TRUE, FResolveParams());
			bBlendComplete = BlendTime >= CharacterCaptureBlendDuration;
		}

	private:
		FMatrix ViewMatrix;
		FMatrix ProjectionMatrix;
		UBOOL bCaptureComplete = FALSE;
		UTextureRenderTarget2D* SampleTarget;
		UTextureRenderTarget2D* PreviousTarget;
		UBOOL bHadPreviousCapture;
		UBOOL bBlendComplete = FALSE;
		INT CaptureFrameCount = 0;
	};
	class FSceneCaptureProbeReflect : public FSceneCaptureProbe
	{
	public:
		FSceneCaptureProbeReflect(USceneCaptureReflectComponent& Component, const AActor* Owner, const FPlane& Plane)
			: FSceneCaptureProbe(Owner, Component.TextureTarget, Component.GetSceneShowFlags(),
				FLinearColor(Component.ClearColor), Component.FrameRate, Component.PostProcess,
				GetCaptureViewState(Component), Component.bSkipUpdateIfOwnerOccluded,
				Component.MaxUpdateDist, Component.MaxStreamingUpdateDist)
			, MirrorPlane(Plane)
			, FarCullingDistanceSquared(Square(Component.FarCullingDistance))
			, bLiteReflection(Component.bLiteReflection)
		{}

		void CaptureScene(FSceneRenderer* MainRenderer) override;
	private:
		FPlaneStorage MirrorPlane;
		FLOAT FarCullingDistanceSquared;
		UBOOL bLiteReflection;
	};

	class FSceneCaptureProbePortal : public FSceneCaptureProbe
	{
	public:
		FSceneCaptureProbePortal(USceneCapturePortalComponent& Component, const AActor* Owner,
			const FMatrix& Transform, const AActor* Destination, const FPlane& Plane)
			: FSceneCaptureProbe(Owner, Component.TextureTarget, Component.GetSceneShowFlags(),
				FLinearColor(Component.ClearColor), Component.FrameRate, Component.PostProcess,
				GetCaptureViewState(Component), Component.bSkipUpdateIfOwnerOccluded,
				Component.MaxUpdateDist, Component.MaxStreamingUpdateDist)
			, SrcToDestChangeBasisM(Transform)
			, DestViewActor(Destination)
			, ClipPlane(Plane)
		{}

		void CaptureScene(FSceneRenderer* MainRenderer) override;
		UBOOL GetViewActorLocation(FVector& Location) const override
		{
			if (!DestViewActor)
			{
				return FSceneCaptureProbe::GetViewActorLocation(Location);
			}
			Location = DestViewActor->Location;
			return TRUE;
		}
	private:
		FMatrix SrcToDestChangeBasisM;
		const AActor* DestViewActor;
		FPlaneStorage ClipPlane;
	};

	const Native* FindSceneCapturePortalComponentNative(const TCHAR* Name)
	{
		static const Native SetParameters = static_cast<Native>(&USceneCapturePortalComponent::execSetCaptureParameters);
		return appStrcmp(Name, TEXT("intUSceneCapturePortalComponentexecSetCaptureParameters")) == 0 ? &SetParameters : NULL;
	}

	struct FCaptureRect
	{
		FLOAT X;
		FLOAT Y;
		FLOAT SizeX;
		FLOAT SizeY;
	};

	FCaptureRect GetCaptureRect(const FSceneView& ParentView, const FTextureRenderTargetResource& Target)
	{
		const FLOAT SizeX = Target.GetSizeX();
		const FLOAT SizeY = Target.GetSizeY();
		const FLOAT RatioX = SizeX / GSceneRenderTargets.GetBufferSizeX();
		const FLOAT RatioY = SizeY / GSceneRenderTargets.GetBufferSizeY();
		return {
			ParentView.RenderTargetX * RatioX,
			ParentView.RenderTargetY * RatioY,
			Min(ParentView.RenderTargetSizeX * RatioX, SizeX),
			Min(ParentView.RenderTargetSizeY * RatioY, SizeY)
		};
	}


}

void InitializeRetailSceneCaptureComponentRegistrant(INT& Lookup)
{
	USceneCaptureComponent::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindSceneCaptureComponentNative);
}

void InitializeRetailSceneCaptureCharacterComponentRegistrant(INT& Lookup)
{
	USceneCaptureCharacterComponent::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindSceneCaptureCharacterComponentNative);
}

void InitializeRetailSceneCapturePortalComponentRegistrant(INT& Lookup)
{
	USceneCapturePortalComponent::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindSceneCapturePortalComponentNative);
}

USceneCaptureComponent::USceneCaptureComponent()
{
	bNeedsSceneUpdate = TRUE;
}

void USceneCaptureComponent::Attach()
{
	Super::Attach();
	bNeedsSceneUpdate = TRUE;
}

void USceneCaptureComponent::Detach(UBOOL bWillReattach)
{
	if (Scene)
	{
		Scene->RemoveSceneCapture(this);
	}
	Super::Detach(bWillReattach);
}

void USceneCaptureComponent::SetParentToWorld(const FMatrix& ParentToWorld)
{
	if (Scene)
	{
		Scene->RemoveSceneCapture(this);
		Scene->AddSceneCapture(this);
	}
}

void USceneCaptureComponent::Tick(FLOAT DeltaTime)
{
	Super::Tick(DeltaTime);
	if (Scene && bNeedsSceneUpdate && GSceneRenderTargets.IsInitialized()
		&& GSceneRenderTargets.GetBufferSizeX() && GSceneRenderTargets.GetBufferSizeY())
	{
		Scene->RemoveSceneCapture(this);
		Scene->AddSceneCapture(this);
		bNeedsSceneUpdate = FALSE;
	}
}

void USceneCaptureComponent::FinishDestroy()
{
	if (ViewState)
	{
		ViewState->Destroy();
		ViewState = NULL;
	}
	Super::FinishDestroy();
}

void USceneCaptureComponent::SetFrameRate(FLOAT NewFrameRate)
{
	if (FrameRate != NewFrameRate)
	{
		FrameRate = NewFrameRate;
		bNeedsSceneUpdate = TRUE;
	}
}

EShowFlags USceneCaptureComponent::GetSceneShowFlags()
{
	QWORD Mask = 0x04023bc213003262ULL;
	switch (ViewMode)
	{
	case SceneCapView_Unlit:
		Mask = 0x04023bc213002262ULL;
		break;
	case SceneCapView_LitNoShadows:
		Mask = 0x04023bc213003242ULL;
		break;
	case SceneCapView_Wire:
		Mask = 0x040233c213000a22ULL;
		break;
	}

	EShowFlags Flags = MakeRetailShowFlags(Mask);
	if (!bEnableFog)
	{
		Flags &= ~SHOW_Fog;
	}
	if (!bEnablePostProcess)
	{
		Flags &= ~SHOW_PostProcess;
	}
	return Flags;
}

USceneCaptureCharacterComponent::USceneCaptureCharacterComponent()
	: ViewMatrix(FMatrix::Identity)
	, ProjMatrix(FMatrix::Identity)
{}

UBOOL USceneCaptureCharacterComponent::IsValidComponent() const
{
	return GEngine && GEngine->bCaptureCharacterLighting && Super::IsValidComponent();
}

namespace
{
void Clamp2DProjectionParameters(FLOAT& NearPlane, FLOAT& FarPlane, FLOAT& FieldOfView)
{
	NearPlane = Max(NearPlane, 1.0f);
	if (FarPlane > 0.0f)
	{
		FarPlane = Clamp(FarPlane, NearPlane, FLT_MAX);
	}
	FieldOfView = Clamp(FieldOfView, 1.0f, 179.0f);
}
}

void USceneCaptureCharacterComponent::ClampCaptureParameters()
{
	Clamp2DProjectionParameters(NearPlane, FarPlane, FieldOfView);
}

void USceneCaptureCharacterComponent::Attach()
{
	ClampCaptureParameters();
	Super::Attach();
}

void USceneCaptureCharacterComponent::SetParentToWorld(const FMatrix& ParentToWorld)
{
	if (!GEngine || !GEngine->bCaptureCharacterLighting)
	{
		return;
	}
	if (bHasEverCaptured && (GWorld->GetTimeSeconds() - LastRenderTime < CharacterCaptureInterval
		|| (LastRenderLocation - Owner->Location).SizeSquared() < CharacterCaptureMovementSquared))
	{
		return;
	}
	if (bUpdateMatrices)
	{
		ViewMatrix = ParentToWorld.Inverse();
		ViewMatrix = ViewMatrix * FRotationMatrix(ViewMatrix.Rotator()).Inverse() * CaptureAxisPermutation();
	}
	Super::SetParentToWorld(ParentToWorld);
}

namespace
{
FMatrix MakeCapturePerspective(UTextureRenderTarget2D* TextureTarget, FLOAT FieldOfView, FLOAT NearPlane, FLOAT FarPlane)
{
	const FLOAT Width = TextureTarget ? TextureTarget->GetSurfaceWidth() : GSceneRenderTargets.GetBufferSizeX();
	const FLOAT Height = TextureTarget ? TextureTarget->GetSurfaceHeight() : GSceneRenderTargets.GetBufferSizeY();
	const FLOAT InvTangent = 1.0f / appTan(FieldOfView * (PI / 360.0f));
	const FLOAT DepthScale = FarPlane > 0.0f ? FarPlane / (FarPlane - NearPlane) : 0.999f;
	return FMatrix(FPlane(InvTangent, 0, 0, 0), FPlane(0, InvTangent / Height * Width, 0, 0),
		FPlane(0, 0, DepthScale, 1), FPlane(0, 0, -NearPlane * DepthScale, 0));
}

class FSceneCaptureProbe2D : public FSceneCaptureProbe
{
public:
	explicit FSceneCaptureProbe2D(USceneCapture2DComponent& Capture)
		: FSceneCaptureProbe(Capture.GetOwner(), Capture.TextureTarget, Capture.GetSceneShowFlags(),
			FLinearColor(Capture.ClearColor), Capture.FrameRate, Capture.PostProcess, GetCaptureViewState(Capture),
			Capture.bSkipUpdateIfOwnerOccluded, Capture.MaxUpdateDist, Capture.MaxStreamingUpdateDist),
		  View(Capture.ViewMatrix), Projection(Capture.ProjMatrix) {}

	void CaptureScene(FSceneRenderer* Main) override
	{
		FTextureRenderTargetResource* Target = TextureTarget ? TextureTarget->GetRenderTargetResource() : NULL;
		const FSceneViewFamily& Parent = Main->ViewFamily;
		if (!Target || !Parent.Views.Num() || !UpdateRequired(Parent))
		{
			return;
		}
		LastCaptureTime = Parent.CurrentWorldTime;
		FSceneViewFamilyContext Family(Target, Main->Scene, ShowFlags, Parent.CurrentWorldTime,
			Parent.DeltaWorldTime, Parent.CurrentRealTime);
		Family.Views.AddItem(new FSceneView(&Family, ViewState, INDEX_NONE, &Parent, NULL, ViewActor,
			PostProcess, NULL, NULL, 0, 0, Target->GetSizeX(), Target->GetSizeY(), View, Projection,
			BackgroundColor, FLinearColor(0, 0, 0, 0), FLinearColor::White, TArray<FPrimitiveSceneInfo*>(),
			1.0f, 0.0f, FALSE, FALSE));
		FSceneRenderer Renderer(&Family, NULL, Main->CanvasTransform, FALSE, FALSE);
		Renderer.Render();
		RHICopyToResolveTarget(Target->GetRenderTargetSurface(), FALSE, FResolveParams());
	}
private:
	FMatrix View;
	FMatrix Projection;
};
static_assert(sizeof(FSceneCaptureProbe2D) == 0xc0);

class FSceneCaptureProbeCube : public FSceneCaptureProbe
{
public:
	explicit FSceneCaptureProbeCube(USceneCaptureCubeMapComponent& Capture)
		: FSceneCaptureProbe(Capture.GetOwner(), Capture.TextureTarget, Capture.GetSceneShowFlags(),
			FLinearColor(Capture.ClearColor), Capture.FrameRate, Capture.PostProcess, GetCaptureViewState(Capture),
			Capture.bSkipUpdateIfOwnerOccluded, Capture.MaxUpdateDist, Capture.MaxStreamingUpdateDist)
		, WorldLocation(Capture.WorldLocation)
		, NearPlane(Capture.NearPlane)
		, FarPlane(Capture.FarPlane)
		, bTdSpecialCubeMapLayout(Capture.bTdSpecialCubeMapLayout)
	{}

	void CaptureScene(FSceneRenderer* Main) override
	{
		FTextureRenderTargetResource* Resource = TextureTarget ? TextureTarget->GetRenderTargetResource() : NULL;
		const FSceneViewFamily& Parent = Main->ViewFamily;
		if (!Resource || !Parent.Views.Num() || !UpdateRequired(Parent))
		{
			return;
		}

		LastCaptureTime = Parent.CurrentWorldTime;
		const FPerspectiveMatrix Projection(PI * 0.25f, Resource->GetSizeX(), Resource->GetSizeY(), NearPlane, FarPlane);
		FTextureRenderTargetCubeResource* Target = Resource->GetTextureRenderTargetCubeResource();
		check(Target);
		const TArray<FPrimitiveSceneInfo*> HiddenPrimitives;

		for (INT FaceIndex = CubeFace_PosX; FaceIndex < CubeFace_MAX; ++FaceIndex)
		{
			const ECubeFace Face = static_cast<ECubeFace>(FaceIndex);
			Target->SetCurrentTargetFace(Face);
			FSceneViewFamilyContext Family(Target, Main->Scene, ShowFlags, Parent.CurrentWorldTime,
				Parent.DeltaWorldTime, Parent.CurrentRealTime);
			const FMatrix View = MakeCubeFaceViewMatrix(Face, WorldLocation, bTdSpecialCubeMapLayout);
			Family.Views.AddItem(new FSceneView(&Family, ViewState, INDEX_NONE, &Parent, NULL, ViewActor,
				PostProcess, NULL, NULL, 0, 0, Resource->GetSizeX(), Resource->GetSizeY(), View, Projection,
				BackgroundColor, FLinearColor(0, 0, 0, 0), FLinearColor::White, HiddenPrimitives));
			FSceneRenderer Renderer(&Family, NULL, Main->CanvasTransform, FALSE, FALSE);
			Renderer.Render();

			FResolveParams Resolve;
			Resolve.CubeFace = Face;
			RHICopyToResolveTarget(Resource->GetRenderTargetSurface(), FALSE, Resolve);
		}
	}

private:
	FVector WorldLocation;
	FLOAT NearPlane;
	FLOAT FarPlane;
	UBOOL bTdSpecialCubeMapLayout;
};
static_assert(sizeof(FSceneCaptureProbeCube) == 0x58);

const Native* FindSceneCapture2DNative(const TCHAR* Name)
{
	static const Native SetView = static_cast<Native>(&USceneCapture2DComponent::execSetView);
	static const Native SetParameters = static_cast<Native>(&USceneCapture2DComponent::execSetCaptureParameters);
	if (!appStrcmp(Name, TEXT("intUSceneCapture2DComponentexecSetView"))) return &SetView;
	if (!appStrcmp(Name, TEXT("intUSceneCapture2DComponentexecSetCaptureParameters"))) return &SetParameters;
	return NULL;
}
}

void InitializeRetailSceneCapture2DComponentRegistrant(INT& Lookup)
{
	USceneCapture2DComponent::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindSceneCapture2DNative);
}

void USceneCapture2DComponent::Attach()
{
	Clamp2DProjectionParameters(NearPlane, FarPlane, FieldOfView);
	Super::Attach();
}

void USceneCapture2DComponent::SetParentToWorld(const FMatrix& ParentToWorld)
{
	if (bUpdateMatrices)
	{
		ViewMatrix = ParentToWorld.Inverse() * CaptureAxisPermutation();
	}
	Super::SetParentToWorld(ParentToWorld);
}

void USceneCapture2DComponent::SetView(FVector Location, FRotator Rotation)
{
	ViewMatrix = FRotationTranslationMatrix(Rotation, Location).Inverse() * CaptureAxisPermutation();
	bNeedsSceneUpdate = TRUE;
}

void USceneCapture2DComponent::UpdateProjMatrix()
{
	if (bUpdateMatrices)
	{
		ProjMatrix = MakeCapturePerspective(TextureTarget, FieldOfView, NearPlane, FarPlane);
	}
}

void USceneCapture2DComponent::execSetCaptureParameters(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT_OPTX(UTextureRenderTarget2D, NewTextureTarget, TextureTarget);
	P_GET_FLOAT_OPTX(NewFOV, FieldOfView);
	P_GET_FLOAT_OPTX(NewNearPlane, NearPlane);
	P_GET_FLOAT_OPTX(NewFarPlane, FarPlane);
	P_FINISH;
	TextureTarget = NewTextureTarget;
	FieldOfView = NewFOV;
	NearPlane = NewNearPlane;
	FarPlane = NewFarPlane;
	Clamp2DProjectionParameters(NearPlane, FarPlane, FieldOfView);
	const UBOOL WasUpdating = bUpdateMatrices;
	bUpdateMatrices = TRUE;
	UpdateProjMatrix();
	bUpdateMatrices = WasUpdating;
	if (ASceneCaptureActor* Actor = Cast<ASceneCaptureActor>(GetOwner()))
	{
		Actor->SyncComponents();
	}
	bNeedsSceneUpdate = TRUE;
}

FSceneCaptureProbe* USceneCapture2DComponent::CreateSceneCaptureProbe()
{
	UpdateProjMatrix();
	return new FSceneCaptureProbe2D(*this);
}

FSceneCaptureProbe* USceneCaptureCubeMapComponent::CreateSceneCaptureProbe()
{
	return new FSceneCaptureProbeCube(*this);
}

void USceneCaptureCharacterComponent::UpdateProjection()
{
	if (bUpdateMatrices)
	{
		ProjMatrix = MakeCapturePerspective(TextureTarget, FieldOfView, NearPlane, FarPlane);
	}
}

void USceneCaptureCharacterComponent::execSetView(FFrame& Stack, RESULT_DECL)
{
	P_GET_STRUCT(FVector, NewLocation);
	P_GET_STRUCT(FRotator, NewRotation);
	P_FINISH;
	ViewMatrix = FRotationTranslationMatrix(NewRotation, NewLocation).Inverse() * CaptureAxisPermutation();
	bNeedsSceneUpdate = TRUE;
}

void USceneCaptureCharacterComponent::execSetCaptureParameters(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT_OPTX(UTextureRenderTarget2D, NewTextureTarget, TextureTarget);
	P_GET_FLOAT_OPTX(NewFOV, FieldOfView);
	P_GET_FLOAT_OPTX(NewNearPlane, NearPlane);
	P_GET_FLOAT_OPTX(NewFarPlane, FarPlane);
	P_FINISH;

	TextureTarget = NewTextureTarget;
	FieldOfView = NewFOV;
	NearPlane = NewNearPlane;
	FarPlane = NewFarPlane;
	ClampCaptureParameters();

	const UBOOL bWasUpdating = bUpdateMatrices;
	bUpdateMatrices = TRUE;
	UpdateProjection();
	bUpdateMatrices = bWasUpdating;
	if (APawn* Pawn = Cast<APawn>(Owner))
	{
		Pawn->InitializeVisualComponents();
	}
	bNeedsSceneUpdate = TRUE;
}

FSceneCaptureProbe* USceneCaptureCharacterComponent::CreateSceneCaptureProbe()
{
	if (!GEngine || !GEngine->bCaptureCharacterLighting)
	{
		return NULL;
	}

	UpdateProjection();
	if (!TextureTarget)
	{
		return NULL;
	}
	LastRenderLocation = Owner->Location;
	LastRenderTime = GWorld->GetTimeSeconds();
	GetCaptureViewState(*this);
	FSceneCaptureProbe* Probe = new FSceneCaptureCharacterProbe(*this, Owner);
	bHasEverCaptured = TRUE;
	Exchange(RenderTarget1, RenderTarget2);
	return Probe;
}

FSceneCaptureProbe::~FSceneCaptureProbe() = default;

UBOOL FSceneCaptureProbe::UpdateRequired(const FSceneViewFamily& Family)
{
	LastCaptureTime = Min(Family.CurrentWorldTime, LastCaptureTime);
	if (ViewActor)
	{
		if (bSkipUpdateIfOwnerOccluded && Family.CurrentWorldTime - ViewActor->LastRenderTime > 1.0f)
		{
			return FALSE;
		}
		if (MaxUpdateDistSq > 0.0f)
		{
			UBOOL bInRange = FALSE;
			for (INT Index = 0; Index < Family.Views.Num(); ++Index)
			{
				if ((ViewActor->Location - FVector(Family.Views(Index)->ViewOrigin)).SizeSquared() <= MaxUpdateDistSq)
				{
					bInRange = TRUE;
					break;
				}
			}
			if (!bInRange)
			{
				return FALSE;
			}
		}
	}
	return (TimeBetweenCaptures == 0.0f && LastCaptureTime == 0.0f)
		|| (TimeBetweenCaptures > 0.0f && Family.CurrentWorldTime - LastCaptureTime >= TimeBetweenCaptures);
}

FVector FSceneCaptureProbe::GetProbeLocation() const
{
	return ViewActor ? ViewActor->Location : FVector(0.0f);
}

UBOOL FSceneCaptureProbe::GetViewActorLocation(FVector& Location) const
{
	if (ViewActor)
	{
		Location = ViewActor->Location;
		return TRUE;
	}
	return FALSE;
}

FSceneCaptureProbe* USceneCaptureReflectComponent::CreateSceneCaptureProbe()
{
	FVector Normal = Owner ? Owner->Rotation.Vector() : FVector(0, 0, 1);
	Normal.Normalize();
	return new FSceneCaptureProbeReflect(*this, Owner, FPlane(Owner ? Owner->Location : FVector(0, 0, 0), Normal));
}

void FSceneCaptureProbeReflect::CaptureScene(FSceneRenderer* MainSceneRenderer)
{
	static_assert(offsetof(FSceneCaptureProbeReflect, MirrorPlane) == 0x40);
	static_assert(offsetof(FSceneCaptureProbeReflect, FarCullingDistanceSquared) == 0x50);

	const FSceneViewFamily& ParentFamily = MainSceneRenderer->ViewFamily;
	FTextureRenderTargetResource* Target = TextureTarget ? TextureTarget->GetRenderTargetResource() : NULL;
	if (!Target || !ParentFamily.Views.Num() || !UpdateRequired(ParentFamily))
	{
		return;
	}
	LastCaptureTime = ParentFamily.CurrentWorldTime;
	FSceneViewFamilyContext ViewFamily(Target, MainSceneRenderer->Scene, ShowFlags,
		ParentFamily.CurrentWorldTime, ParentFamily.DeltaWorldTime, ParentFamily.CurrentRealTime);
	const AVolume* ReflectionVolume = static_cast<const ASceneCaptureReflectActor*>(ViewActor)->ReflectionVolume;
	const INT ViewCount = GIsEditor ? 1 : ParentFamily.Views.Num();
	static const FLOAT MinMirrorPlaneDistance = -100.0f;
	const FPlane Plane = MirrorPlane.ToPlane();
	const TArray<FPrimitiveSceneInfo*> HiddenPrimitives;

	for (INT Index = 0; Index < ViewCount; ++Index)
	{
		const FSceneView& ParentView = *ParentFamily.Views(Index);
		if (Plane.PlaneDot(FVector(ParentView.ViewOrigin)) < MinMirrorPlaneDistance)
		{
			continue;
		}
		if (ReflectionVolume)
		{
			const FBox Bounds = ReflectionVolume->GetComponentsBoundingBox(TRUE);
			if (!ParentView.ViewFrustum.IntersectBox(Bounds.GetCenter(), Bounds.GetExtent()))
			{
				continue;
			}
		}

		const FMatrix ViewMatrix = FMirrorMatrix(Plane) * ParentView.ViewMatrix;
		const FClipProjectionMatrix Projection(ParentView.ProjectionMatrix, Plane.TransformBy(ViewMatrix));
		GSceneRenderTargets.Allocate(Target->GetSizeX(), Target->GetSizeY());
		const FCaptureRect Rect = GetCaptureRect(ParentView, *Target);
		ViewFamily.Views.AddItem(new FSceneView(&ViewFamily, ViewState, Index, &ParentFamily,
			NULL, ViewActor, PostProcess, NULL, NULL, Rect.X, Rect.Y, Rect.SizeX, Rect.SizeY,
			ViewMatrix, Projection, BackgroundColor, FLinearColor(0, 0, 0, 0), FLinearColor::White,
			HiddenPrimitives, 1.0f, FarCullingDistanceSquared, bLiteReflection, TRUE));
	}

	if (ViewFamily.Views.Num())
	{
		FSceneRenderer CaptureRenderer(&ViewFamily, NULL, MainSceneRenderer->CanvasTransform, FALSE, TRUE);
		CaptureRenderer.Render();
	}
	RHICopyToResolveTarget(Target->GetRenderTargetSurface(), FALSE, FResolveParams());
}

FSceneCaptureProbe* USceneCapturePortalComponent::CreateSceneCaptureProbe()
{
	const AActor* const Destination = ViewDestination ? ViewDestination : Owner;
	const FVector Facing = Owner->Rotation.Vector();
	const FMatrix DestinationWorldToLocal =
		FTranslationMatrix(-Destination->Location) * FInverseRotationMatrix(Destination->Rotation.Vector().Rotation());
	const FMatrix SourceLocalToWorld =
		FRotationMatrix((-Facing).Rotation()) * FTranslationMatrix(Owner->Location);
	const FPlane ClipPlane(Owner->Location, -Facing);
	return new FSceneCaptureProbePortal(*this, Owner,
		DestinationWorldToLocal * SourceLocalToWorld, Destination, ClipPlane);
}

void FSceneCaptureProbePortal::CaptureScene(FSceneRenderer* MainSceneRenderer)
{
	static_assert(offsetof(FSceneCaptureProbePortal, SrcToDestChangeBasisM) == 0x40);
	static_assert(offsetof(FSceneCaptureProbePortal, DestViewActor) == 0x80);
	static_assert(offsetof(FSceneCaptureProbePortal, ClipPlane) == 0x84);

	const FSceneViewFamily& ParentFamily = MainSceneRenderer->ViewFamily;
	FTextureRenderTargetResource* Target = TextureTarget ? TextureTarget->GetRenderTargetResource() : NULL;
	if (!Target || !ParentFamily.Views.Num() || !UpdateRequired(ParentFamily))
	{
		return;
	}
	LastCaptureTime = ParentFamily.CurrentWorldTime;
	FSceneViewFamilyContext ViewFamily(Target, MainSceneRenderer->Scene, ShowFlags,
		ParentFamily.CurrentWorldTime, ParentFamily.DeltaWorldTime, ParentFamily.CurrentRealTime);
	TArray<FPrimitiveSceneInfo*> HiddenPrimitives;
	for (INT Index = 0; Index < DestViewActor->Components.Num(); ++Index)
	{
		const UPrimitiveComponent* Component = Cast<UPrimitiveComponent>(DestViewActor->Components(Index));
		if (Component && Component->SceneInfo)
		{
			HiddenPrimitives.AddItem(Component->SceneInfo);
		}
	}
	const INT ViewCount = GIsEditor ? 1 : ParentFamily.Views.Num();
	for (INT Index = 0; Index < ViewCount; ++Index)
	{
		const FSceneView& ParentView = *ParentFamily.Views(Index);
		const FMatrix ViewMatrix = SrcToDestChangeBasisM * ParentView.ViewMatrix;
		const FClipProjectionMatrix Projection(ParentView.ProjectionMatrix, ClipPlane.ToPlane().TransformBy(ParentView.ViewMatrix));
		GSceneRenderTargets.Allocate(Target->GetSizeX(), Target->GetSizeY());
		const FCaptureRect Rect = GetCaptureRect(ParentView, *Target);
		ViewFamily.Views.AddItem(new FSceneView(&ViewFamily, ViewState, Index, &ParentFamily,
			NULL, ViewActor, PostProcess, NULL, NULL, Rect.X, Rect.Y, Rect.SizeX, Rect.SizeY,
			ViewMatrix, Projection, BackgroundColor, FLinearColor(0, 0, 0, 0), FLinearColor::White,
			HiddenPrimitives));
	}

	FSceneRenderer CaptureRenderer(&ViewFamily, NULL, MainSceneRenderer->CanvasTransform, FALSE, FALSE);
	CaptureRenderer.Render();
	RHICopyToResolveTarget(Target->GetRenderTargetSurface(), FALSE, FResolveParams());
}
void USceneCapturePortalComponent::execSetCaptureParameters(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT_OPTX(UTextureRenderTarget2D, NewTextureTarget, TextureTarget);
	P_GET_FLOAT_OPTX(NewScaleFOV, ScaleFOV);
	P_GET_OBJECT_OPTX(AActor, NewViewDest, ViewDestination);
	P_FINISH;

	TextureTarget = NewTextureTarget;
	ScaleFOV = NewScaleFOV;
	ViewDestination = NewViewDest;
	if (ASceneCaptureReflectActor* Actor = Cast<ASceneCaptureReflectActor>(Owner))
	{
		Actor->SyncComponents();
	}
	bNeedsSceneUpdate = TRUE;
}

#else

IMPLEMENT_CLASS(USceneCaptureComponent);
IMPLEMENT_CLASS(USceneCapture2DComponent);
IMPLEMENT_CLASS(USceneCapture2DHitMaskComponent);
IMPLEMENT_CLASS(USceneCaptureCubeMapComponent);
IMPLEMENT_CLASS(USceneCaptureReflectComponent);
IMPLEMENT_CLASS(USceneCapturePortalComponent);
IMPLEMENT_CLASS(ASceneCaptureActor);
IMPLEMENT_CLASS(ASceneCapture2DActor);
IMPLEMENT_CLASS(ASceneCaptureCubeMapActor);
IMPLEMENT_CLASS(ASceneCaptureReflectActor);
IMPLEMENT_CLASS(ASceneCapturePortalActor);
 
// WRH - 2007/07/20 - Disable occlusion queries on capture probes on PS3.
// They are only rendered once and just create stale queries that hang around forever.
#if PS3
static UBOOL GUseOcclusionQueriesForSceneCaptures = FALSE;
#else
static UBOOL GUseOcclusionQueriesForSceneCaptures = TRUE;
#endif


/*-----------------------------------------------------------------------------
USceneCaptureComponent
-----------------------------------------------------------------------------*/

/** 
* Constructor 
*/
USceneCaptureComponent::USceneCaptureComponent()
{
}

/**
 * Adds a capture proxy for this component to the scene
 */
void USceneCaptureComponent::Attach()
{
    Super::Attach();

	PostProcessProxies.Empty();

	// Create the post-process scene proxies here because the engine will crash if a 
	// material effect proxy referencing a MIC is created on the rendering thread.
	if( bEnablePostProcess && PostProcess )
	{
		for( INT EffectIndex = 0; EffectIndex < PostProcess->Effects.Num(); ++EffectIndex )
		{
			UPostProcessEffect* Effect = PostProcess->Effects(EffectIndex);
			FPostProcessSettings* WorldSettings = Effect->bUseWorldSettings ? &GWorld->GetWorldInfo()->DefaultPostProcessSettings : NULL;
			FPostProcessSceneProxy* Proxy = Effect->CreateSceneProxy(WorldSettings);

			if( Proxy )
			{
				PostProcessProxies.AddItem(Proxy);
			}
		}
	}

	if (Scene && bEnabled)
	{
		Scene->AddSceneCapture(this);
	}
}

/**
* Removes a capture proxy for thsi component from the scene
*/
void USceneCaptureComponent::Detach( UBOOL bWillReattach )
{
	if( Scene )
	{
		// remove this capture component from the scene
		Scene->RemoveSceneCapture(this);
	}

	Super::Detach( bWillReattach );
}

void USceneCaptureComponent::UpdateTransform()
{
	Super::UpdateTransform();

	if( Scene )
	{
		Scene->RemoveSceneCapture(this);

		if (bEnabled)
		{
			Scene->AddSceneCapture(this);
		}
	}
}

/**
 * Tick the component to handle updates
 */
void USceneCaptureComponent::Tick( FLOAT DeltaTime )
{
	Super::Tick( DeltaTime );
}

/**
* Map the various capture view settings to show flags.
*/
EShowFlags USceneCaptureComponent::GetSceneShowFlags()
{
	// start with default settings
	EShowFlags Result = SHOW_DefaultGame & (~SHOW_SceneCaptureUpdates);

	// lighting modes
	switch( ViewMode )
	{
	case SceneCapView_Unlit:
		Result = SHOW_ViewMode_Unlit|(Result&~SHOW_ViewMode_Mask);
		break;
	case SceneCapView_Wire:
		Result = SHOW_ViewMode_Wireframe|(Result&~SHOW_ViewMode_Mask);
		break;
	case SceneCapView_Lit:
		Result = SHOW_ViewMode_Lit|(Result&~SHOW_ViewMode_Mask);
		break;
	case SceneCapView_LitNoShadows:
		Result &= ~SHOW_DynamicShadows;
		Result = SHOW_ViewMode_Lit|(Result&~SHOW_ViewMode_Mask);
		break;
	default:		
		break;

	}
	// toggle fog
	if( !bEnableFog ) 
	{
		Result &= ~SHOW_Fog;
	}
	// toggle post-processing
	if( !bEnablePostProcess ) 
	{
		Result &= ~SHOW_PostProcess;
	}
	return Result;
}

void USceneCaptureComponent::FinishDestroy()
{
	Super::FinishDestroy();
}

void USceneCaptureComponent::SetFrameRate(FLOAT NewFrameRate)
{
	if (NewFrameRate != FrameRate)
	{
		FrameRate = NewFrameRate;
		BeginDeferredReattach();
	}
}

void USceneCaptureComponent::SetEnabled(UBOOL bEnable)
{
	if (bEnabled != bEnable)
	{
		bEnabled = bEnable;
		BeginDeferredReattach();
	}
}

/*-----------------------------------------------------------------------------
FSceneCaptureProbe
-----------------------------------------------------------------------------*/

FSceneCaptureProbe::~FSceneCaptureProbe()
{
	for (INT ViewStateIndex = 0; ViewStateIndex < ViewStates.Num(); ViewStateIndex++)
	{
		if (ViewStates(ViewStateIndex) != NULL)
		{ 
			ViewStates(ViewStateIndex)->Destroy(); 
			ViewStates(ViewStateIndex) = NULL;
		}
	}
	ViewStates.Empty();
}

/** 
* Determine if a capture is needed based on TimeBetweenCaptures and LastCaptureTime
* @param CurrentTime - seconds since start of play in the world
* @return TRUE if the capture needs to be updated
*/
UBOOL FSceneCaptureProbe::UpdateRequired(const FSceneViewFamily& ViewFamily)
{
	// Skip rendering if the render target texture hasn't been bound for at least a second
	FTextureRenderTargetResource* RTResource = TextureTarget ? TextureTarget->GetRenderTargetResource() : NULL;
	if (bSkipUpdateIfTextureUsersOccluded && (RTResource != NULL) && (!GIsEditor || ViewFamily.bRealtimeUpdate))
	{
		if (GCurrentTime - RTResource->LastRenderTime > 1.0f)
		{
			return FALSE;
		}
	}

	LastCaptureTime = Min<FLOAT>(ViewFamily.CurrentWorldTime,LastCaptureTime);
	if (ViewActor != NULL)
	{
		if (bSkipUpdateIfOwnerOccluded && ViewFamily.CurrentWorldTime - ViewActor->LastRenderTime > 1.0f)
		{
			return FALSE;
		}
		else if (MaxUpdateDistSq > 0.f)
		{
			UBOOL bInRange = FALSE;
			for (INT i = 0; i < ViewFamily.Views.Num(); i++)
			{
				if ((ViewActor->Location - ViewFamily.Views(i)->ViewOrigin).SizeSquared() <= MaxUpdateDistSq)
				{
					bInRange = TRUE;
					break;
				}
			}
			if (!bInRange)
			{
				return FALSE;
			}
		}
	}

    return (	(TimeBetweenCaptures == 0 && LastCaptureTime == 0) ||
				(TimeBetweenCaptures > 0 && (ViewFamily.CurrentWorldTime - LastCaptureTime) >= TimeBetweenCaptures)		);
}

/**
 *	Return the location of the probe (the actual portal).
 *
 *	@return	FVector		The location of the probes ViewActor
 */
FVector FSceneCaptureProbe::GetProbeLocation() const
{
	if (ViewActor)
	{
		return ViewActor->Location;
	}

	return FVector(0.0f);
}

/**
*	Return the location of the ViewActor of the probe.
*
*	@param  FVector		The location of the probes ViewActor
*	@return	TRUE if view actor exist and location is valid
*/
UBOOL FSceneCaptureProbe::GetViewActorLocation(FVector & ViewLocation) const
{
	if (ViewActor)
	{
		ViewLocation = ViewActor->Location;
		return TRUE;
	}

	return FALSE;
}

/*-----------------------------------------------------------------------------
USceneCapture2DComponent
-----------------------------------------------------------------------------*/

/**
 * Attach a new 2d capture component
 */
void USceneCapture2DComponent::Attach()
{
	// clamp near/far clip distances
	NearPlane = Max( NearPlane, MIN_NEAR_PLANE );
	if (FarPlane > 0.f)
	{
		FarPlane = Clamp<FLOAT>( FarPlane, NearPlane, MAX_FAR_PLANE );
	}
	// clamp fov
	FieldOfView = Clamp<FLOAT>( FieldOfView, 1.f, 179.f );	

    Super::Attach();
}

/**
* Sets the ParentToWorld transform the component is attached to.
* @param ParentToWorld - The ParentToWorld transform the component is attached to.
*/
void USceneCapture2DComponent::SetParentToWorld(const FMatrix& ParentToWorld)
{
	// only affects the view matrix
	if( bUpdateMatrices )
	{
		// set view to location/orientation of parent
		ViewMatrix = ParentToWorld.Inverse();
		// swap axis st. x=z,y=x,z=y (unreal coord space) so that z is up
		ViewMatrix = ViewMatrix * FMatrix(
				FPlane(0,	0,	1,	0),
				FPlane(1,	0,	0,	0),
				FPlane(0,	1,	0,	0),
				FPlane(0,	0,	0,	1)); 
	}

	Super::SetParentToWorld( ParentToWorld );
}

/** 
 * Update the projection matrix using the fov,near,far,aspect
 */
void USceneCapture2DComponent::UpdateProjMatrix()
{
	// matrix updates can be skipped  
	if( bUpdateMatrices	)
	{
		if (FarPlane > 0.f)
		{
			// projection matrix based on the fov,near/far clip settings
			ProjMatrix = FPerspectiveMatrix(
				FieldOfView * (FLOAT)PI / 360.0f,
				TextureTarget ? (FLOAT)TextureTarget->GetSurfaceWidth() : (FLOAT)GSceneRenderTargets.GetBufferSizeX(),
				TextureTarget ? (FLOAT)TextureTarget->GetSurfaceHeight() : (FLOAT)GSceneRenderTargets.GetBufferSizeY(),
				NearPlane,
				FarPlane
				);
		}
		else
		{
			ProjMatrix = FPerspectiveMatrix(
				FieldOfView * (FLOAT)PI / 360.0f,
				TextureTarget ? (FLOAT)TextureTarget->GetSurfaceWidth() : (FLOAT)GSceneRenderTargets.GetBufferSizeX(),
				TextureTarget ? (FLOAT)TextureTarget->GetSurfaceHeight() : (FLOAT)GSceneRenderTargets.GetBufferSizeY(),
				NearPlane
				);
		}
	}
}

/**
* Create a new probe with info needed to render the scene
*/
FSceneCaptureProbe* USceneCapture2DComponent::CreateSceneCaptureProbe() 
{	
	// make sure projection matrix is updated before adding to scene
	UpdateProjMatrix();

	// any info from the component needed for capturing the scene should be copied to the probe
	return new FSceneCaptureProbe2D(
		Owner,
		TextureTarget,
		GetSceneShowFlags(),
		FLinearColor(ClearColor),
		bEnabled ? FrameRate : 0,
		PostProcess,
		bUseMainScenePostProcessSettings,
		bSkipUpdateIfTextureUsersOccluded,
		bSkipUpdateIfOwnerOccluded,
		bSkipRenderingDepthPrepass,
		MaxUpdateDist,
		MaxStreamingUpdateDist,
		MaxViewDistanceOverride,
		ViewMatrix,
		ProjMatrix); 
}

/** interface for changing TextureTarget, FOV, and clip planes */
void USceneCapture2DComponent::execSetCaptureParameters(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT_OPTX(UTextureRenderTarget2D, NewTextureTarget, TextureTarget);
	P_GET_FLOAT_OPTX(NewFOV, FieldOfView);
	P_GET_FLOAT_OPTX(NewNearPlane, NearPlane);
	P_GET_FLOAT_OPTX(NewFarPlane, FarPlane);
	P_FINISH;

	// set the parameters
	TextureTarget = NewTextureTarget;
	FieldOfView = NewFOV;
	NearPlane = NewNearPlane;
	FarPlane = NewFarPlane;

	// clamp near/far clip distances
	NearPlane = Max(NearPlane, MIN_NEAR_PLANE);
	if (FarPlane > 0.f)
	{
		FarPlane = Clamp<FLOAT>(FarPlane, NearPlane, MAX_FAR_PLANE);
	}
	// clamp fov
	FieldOfView = Clamp<FLOAT>(FieldOfView, 1.f, 179.f);

	// force update projection matrix
	UBOOL bOldUpdateMatrices = bUpdateMatrices;
	bUpdateMatrices = TRUE;
	UpdateProjMatrix();
	bUpdateMatrices = bOldUpdateMatrices;

	// update the sync components
	ASceneCaptureActor* CaptureActor = Cast<ASceneCaptureActor>(GetOwner());
	if (CaptureActor != NULL)
	{
		CaptureActor->SyncComponents();
	}

	BeginDeferredReattach();
}

/** changes the view location and rotation
 * @note: unless bUpdateMatrices is false, this will get overwritten as soon as the component or its owner moves
 */
void USceneCapture2DComponent::SetView(FVector NewLocation, FRotator NewRotation)
{
	ViewMatrix = FRotationTranslationMatrix(NewRotation, NewLocation).Inverse();
	// swap axis st. x=z,y=x,z=y (unreal coord space) so that z is up
	ViewMatrix = ViewMatrix * FMatrix(
			FPlane(0,	0,	1,	0),
			FPlane(1,	0,	0,	0),
			FPlane(0,	1,	0,	0),
			FPlane(0,	0,	0,	1)); 
	BeginDeferredReattach();
}

/*-----------------------------------------------------------------------------
FSceneCaptureProbe2D
-----------------------------------------------------------------------------*/

/**
* Called by the rendering thread to render the scene for the capture
* @param	MainSceneRenderer - parent scene renderer with info needed 
*			by some of the capture types.
*/
void FSceneCaptureProbe2D::CaptureScene( FSceneRenderer* MainSceneRenderer )
{
	check(MainSceneRenderer);

	// render target resource to render with
	FTextureRenderTargetResource* RTResource = TextureTarget ? TextureTarget->GetRenderTargetResource() : NULL;
	if( RTResource &&
		MainSceneRenderer->ViewFamily.Views.Num() &&
		UpdateRequired(MainSceneRenderer->ViewFamily) )
	{
		LastCaptureTime = MainSceneRenderer->ViewFamily.CurrentWorldTime;

		// should have a 2d render target resource
		check(RTResource->GetTextureRenderTarget2DResource());
		// create a temp view family for rendering the scene. use the same scene as parent
		FSceneViewFamilyContext ViewFamily(
 			RTResource,
 			(FSceneInterface*)MainSceneRenderer->Scene,
 			ShowFlags,
 			MainSceneRenderer->ViewFamily.CurrentWorldTime,
			MainSceneRenderer->ViewFamily.DeltaWorldTime,
			MainSceneRenderer->ViewFamily.CurrentRealTime, 
			FALSE, 
			FALSE, 
			FALSE, 
			TRUE, 
			TRUE, 
			1.0f, 
			FALSE, 
			TRUE	// Force the renderer to write its results to the RenderTarget
 			);

		const FPostProcessSettings *PPSettings = (bUseMainScenePostProcessSettings ? MainSceneRenderer->ViewFamily.Views(0)->PostProcessSettings : NULL);

		// allocate view state, if necessary
		if (ViewStates.Num() == 0)
		{
			ViewStates.AddItem(GUseOcclusionQueriesForSceneCaptures ? AllocateViewState() : NULL);
		}

		// Get a list of primitives to hide from the capture
		TSet<UPrimitiveComponent*> HiddenPrimitives;
		AWorldInfo* WorldInfo = GWorld->GetWorldInfo();
		if (WorldInfo != NULL && WorldInfo->GRI != NULL)
		{
			WorldInfo->GRI->UpdateHiddenComponentsForSceneCapture(HiddenPrimitives);
		}

		// create a view for the capture
		FSceneView* View = new FSceneView(
			&ViewFamily,
			ViewStates(0),
			-1,
			(const FSceneViewFamily*)&(MainSceneRenderer->ViewFamily),
			NULL,
			ViewActor,
			PostProcess,
			PPSettings,
			NULL,
			0,
			0,
			RTResource->GetSizeX(),
			RTResource->GetSizeY(),
			ViewMatrix,
			ProjMatrix,
			BackgroundColor,
			FLinearColor(0.f,0.f,0.f,0.f),
			FLinearColor::White,
			HiddenPrimitives
			);

		// add the view to the family
		ViewFamily.Views.AddItem(View);

		// create a new scene renderer for rendering the capture
		FSceneRenderer* CaptureSceneRenderer = CreateSceneCaptureRenderer(
			View,
			&ViewFamily,
			PostProcessProxies,
			NULL,
			MainSceneRenderer->CanvasTransform,
			TRUE
			);
		CaptureSceneRenderer->MaxViewDistanceSquaredOverride = (MaxViewDistanceOverrideSq > 0.0f) ? MaxViewDistanceOverrideSq : MAX_FLT;
		CaptureSceneRenderer->bUseDepthOnlyPass = !bSkipRenderingDepthPrepass;

		DOUBLE SavedTextureUpdateTime = RTResource->LastRenderTime;

		// render the scene to the target
		CaptureSceneRenderer->Render();

		// restore the texture update time if we're selectively updating based on it
		// so that any bits with the texture mapped in the capture don't count towards needing to render
		if (bSkipUpdateIfTextureUsersOccluded)
		{
			RTResource->LastRenderTime = SavedTextureUpdateTime;
		}
		
		// copy the results of the scene rendering from the target surface to its texture
		RHICopyToResolveTarget(RTResource->GetRenderTargetSurface(), FALSE, FResolveParams());

		DeleteSceneCaptureRenderer(CaptureSceneRenderer);
	}
}

/*-----------------------------------------------------------------------------
USceneCapture2DHitMaskComponent
-----------------------------------------------------------------------------*/

/**
* Attach a new 2d capture component
*/
void USceneCapture2DHitMaskComponent::Attach()
{
	Super::Attach();

	// set mesh that this needs to render  
	if ( Owner )
	{
		// find proper attach skeletalmesh component
		USkeletalMeshComponent * AttachSkeletalMeshComponent=NULL;

		if ( Owner->GetAPawn() )
		{
			AttachSkeletalMeshComponent = Owner->GetAPawn()->Mesh;
		}
		else if ( Owner->IsA(ASkeletalMeshActor::StaticClass()))
		{
			ASkeletalMeshActor * SMA = CastChecked<ASkeletalMeshActor>(Owner);
			AttachSkeletalMeshComponent = SMA->SkeletalMeshComponent;
		}
		else 
		{
			Owner->Components.FindItemByClass(&AttachSkeletalMeshComponent);
		}

		if ( SkeletalMeshComp != AttachSkeletalMeshComponent)
		{
			SkeletalMeshComp = AttachSkeletalMeshComponent;
			BeginDeferredReattach();
		}
	}
}

/**
* Sets the ParentToWorld transform the component is attached to.
* @param ParentToWorld - The ParentToWorld transform the component is attached to.
*/
void USceneCapture2DHitMaskComponent::SetParentToWorld(const FMatrix& ParentToWorld)
{
	// To avoid readdition to scene, calling ActorComponent::SetParentToWorld
	// Check USceneCaptureComponent::SetParentToWorld
	UActorComponent::SetParentToWorld( ParentToWorld );
}

/** When parent transforms, to prevent super behavior of re-attaching **/
void USceneCapture2DHitMaskComponent::UpdateTransform()
{
	// To avoid readdition to scene, calling ActorComponent::SetParentToWorld
	// Check USceneCaptureComponent::UpdateTransform
	UActorComponent::UpdateTransform();
}
/**
* Create a new probe with info needed to render the scene
*/
FSceneCaptureProbe* USceneCapture2DHitMaskComponent::CreateSceneCaptureProbe() 
{	
	if (SkeletalMeshComp)
	{
		// any info from the component needed for capturing the scene should be copied to the probe
		return new FSceneCaptureProbe2DHitMask(
			SkeletalMeshComp,
			TextureTarget, 
			MaterialIndex,
			ForceLOD, 
			FadingStartTimeSinceHit, 
			FadingPercentage, 
			FadingDurationTime,
			FadingIntervalTime, 
			HitMaskCullDistance); 
	}

	return NULL;
}

/** interface for changing TextureTarget */
void USceneCapture2DHitMaskComponent::execSetCaptureTargetTexture(FFrame& Stack, RESULT_DECL)
{
 	P_GET_OBJECT(UTextureRenderTarget2D, NewTextureTarget);
 	P_FINISH;

	TextureTarget = NewTextureTarget;
	BeginDeferredReattach();
}

/** Set Capture Parameters 
	 *  This sent message to render thread with parameter information
	 *  Render thread will modify the texture
	 */
void USceneCapture2DHitMaskComponent::SetCaptureParameters( const FVector & InMaskPosition, const FLOAT InMaskRadius, const FVector& InStartPosition, const UBOOL bOnlyWhenFacing )
{
	// make sure skeletalmeshcomponent is attached
	if ( SkeletalMeshComp && SkeletalMeshComp->IsAttached() && SkeletalMeshComp->SceneInfo )
	{
		FHitMaskMaterialInfo MaskInfo(InMaskPosition, InMaskRadius, InStartPosition, bOnlyWhenFacing, SkeletalMeshComp->SceneInfo);

		// set flag, so that when detached, it should send delete message
		// even if this mask has been deleted long time ago
		SkeletalMeshComp->bNeedsToDeleteHitMask = TRUE;

		// if capture info exists
		if ( CaptureInfo )
		{
			// Send a command to the rendering thread to update parameter
			ENQUEUE_UNIQUE_RENDER_COMMAND_THREEPARAMETER(
				FHitMaskUpdateCommand,
				FCaptureSceneInfo*,CaptureInfo,CaptureInfo,
				FHitMaskMaterialInfo, MaskInfo, MaskInfo,
				FLOAT, CurrentTime, GWorld->GetTimeSeconds(),
			{
				FSceneCaptureProbe2DHitMask * SceneProbe = (FSceneCaptureProbe2DHitMask*)CaptureInfo->SceneCaptureProbe;
				// add the newly created capture info to the list of captures in the scene
				SceneProbe->AddMask(MaskInfo, CurrentTime);
			});
		}
	}
}

/** Mask information - Hit World Position, Start Position, Radius **/
void USceneCapture2DHitMaskComponent::execSetCaptureParameters(FFrame& Stack, RESULT_DECL)
{
	P_GET_VECTOR(InMaskPosition);
	P_GET_FLOAT(InMaskRadius);
	P_GET_VECTOR(InStartPosition);
	P_GET_UBOOL(InOnlyWhenFacing);
 	P_FINISH;
	
	SetCaptureParameters(InMaskPosition, InMaskRadius, InStartPosition, InOnlyWhenFacing);
}

/** Set Fading Start Time Since Hit
 *  Will update the value in render thread - SceneProbe
 */
void USceneCapture2DHitMaskComponent::SetFadingStartTimeSinceHit( const FLOAT InFadingStartTimeSinceHit )
{
	if ( SkeletalMeshComp && SkeletalMeshComp->SceneInfo )
	{
		// if capture info exists
		if ( CaptureInfo )
		{
			// Send a command to the rendering thread to update parameter
			ENQUEUE_UNIQUE_RENDER_COMMAND_TWOPARAMETER(
				FHitMaskUpdateFadingParameterCommand,
				FCaptureSceneInfo*,CaptureInfo,CaptureInfo,
				FLOAT, InFadingStartTimeSinceHit, InFadingStartTimeSinceHit,
			{
				FSceneCaptureProbe2DHitMask * SceneProbe = (FSceneCaptureProbe2DHitMask*)CaptureInfo->SceneCaptureProbe;
				// update Fading Start Time
				SceneProbe->SetFadingStartTimeSinceHit(InFadingStartTimeSinceHit);
			});
		}
	}
}

/** Mask information - Hit World Position, Start Position, Radius **/
void USceneCapture2DHitMaskComponent::execSetFadingStartTimeSinceHit(FFrame& Stack, RESULT_DECL)
{
	P_GET_FLOAT(InFadingStartTimeSinceHit);
	P_FINISH;

	SetFadingStartTimeSinceHit(InFadingStartTimeSinceHit);
}

/*-----------------------------------------------------------------------------
FSceneCaptureProbe2D
-----------------------------------------------------------------------------*/
/** Constructor **/
FSceneCaptureProbe2DHitMask::FSceneCaptureProbe2DHitMask(
							USkeletalMeshComponent * InMeshComponent,
							UTextureRenderTarget* InTextureTarget, 
							INT	InMaterialIndex,
							INT InForceLOD, 
							FLOAT InFadingStartTimeSinceHit, 
							FLOAT InFadingPercentage, 
							FLOAT InFadingDurationTime,
							FLOAT InFadingIntervalTime,
							FLOAT InMaskCullDistance
							)
:	FSceneCaptureProbe(NULL,InTextureTarget,0,FLinearColor::Black,30,NULL,FALSE,FALSE,FALSE,FALSE,0.f,0.f,0.f)
,	MeshComponent(InMeshComponent)
, 	LastAddedTime(0.f)
,	MaterialIndex(InMaterialIndex)
, 	ForceLOD(InForceLOD)
, 	FadingStartTimeSinceHit(InFadingStartTimeSinceHit)
,	FadingPercentage(InFadingPercentage)
,	FadingDurationTime(InFadingDurationTime)
,	FadingIntervalTime(InFadingIntervalTime)
,	MaskCullDistance(InMaskCullDistance)
{
	check (MeshComponent);
}


/**
* Added by the game thread via render thread to add mask
* @param	HitMask			HitMask information it needs
*/
void FSceneCaptureProbe2DHitMask::AddMask(const FHitMaskMaterialInfo& HitMask, FLOAT CurrentTime)
{
	// should be done by render thread
	check(IsInRenderingThread());

	// create new gore mesh material info
	new(MaskList) FHitMaskMaterialInfo(HitMask);
	LastAddedTime = CurrentTime;
}

/**
*	Callback function to clear anything if dependent 
*	when PrimitiveComponent is detached
*/
void FSceneCaptureProbe2DHitMask::Clear(const UPrimitiveComponent * ComponentToBeDetached)
{
	check (IsInRenderingThread());

	// if this is same component as check component, clear the list
	if ( MeshComponent == ComponentToBeDetached )
	{
		// empty all list
		MaskList.Empty();
	}
}

/**
*	Callback function to clear anything if dependent 
*	when PrimitiveComponent is detached
*/
void FSceneCaptureProbe2DHitMask::Update(const UPrimitiveComponent * ComponentToBeDetached)
{
	check (IsInRenderingThread());

	// if this is same component as check component, clear the list
	if ( MeshComponent == ComponentToBeDetached && MeshComponent->SceneInfo && MeshComponent->SceneInfo->Proxy )
	{
		// iterate list and render to the target
		for( INT MaskID = 0; MaskID < MaskList.Num(); ++MaskID )
		{
			FHitMaskMaterialInfo& MaskInfo = MaskList(MaskID);
			MaskInfo.SceneInfo = MeshComponent->SceneInfo;
		}
	}
}


/** 
 * Update FadingStarttimesinceHit. It's used when disabling - i.e. when pawn is dead
 */
void FSceneCaptureProbe2DHitMask::SetFadingStartTimeSinceHit(const FLOAT InFadingStartTimeSinceHit)
{
	FadingStartTimeSinceHit = InFadingStartTimeSinceHit;
}
	 
/**
* Called by the rendering thread to render the scene for the capture
* @param	MainSceneRenderer - parent scene renderer with info needed 
*			by some of the capture types.
*/
void FSceneCaptureProbe2DHitMask::CaptureScene( FSceneRenderer* MainSceneRenderer )
{
	check( MainSceneRenderer );
	check( MeshComponent );

	if ( GWorld == NULL || MeshComponent->HiddenGame) 
	{
		// if GWorld is NULL, clear it and return
		MaskList.Empty();
		return;
	}

	// render target resource to render with
	FTextureRenderTarget2DResource* RTResource2D = TextureTarget && TextureTarget->GetRenderTargetResource() ? TextureTarget->GetRenderTargetResource()->GetTextureRenderTarget2DResource() : NULL;
	if( RTResource2D && LastAddedTime>0.f )
	{
		FLOAT TimeSeconds = MainSceneRenderer->ViewFamily.CurrentWorldTime;

		// Have items on the list?
		if ( MaskList.Num() > 0 )
		{
			LastCaptureTime = MainSceneRenderer->ViewFamily.CurrentWorldTime;

			// iterate list and render to the target
			for( INT MaskID = 0; MaskID < MaskList.Num(); ++MaskID )
			{
				const FHitMaskMaterialInfo& MaskInfo = MaskList(MaskID);
				// Go iterate through to find which PrimitiveSceneInfo belongs to this mesh. 
				// I can't access MeshComponent::SceneInfo data since it can be removed anytime by game thread. 
				const FPrimitiveSceneInfo* PrimitiveSceneInfo = MaskInfo.SceneInfo;
				if (PrimitiveSceneInfo)
				{
					FSkeletalMeshSceneProxy* Proxy = (FSkeletalMeshSceneProxy*)PrimitiveSceneInfo->Proxy;

					// if proxy is still there - when primitive gets re-attached, proxy can be null
					if ( Proxy )
					{
						// create view family/view
						FSceneViewFamilyContext ViewFamily(
							RTResource2D,
							(FSceneInterface*)MainSceneRenderer->Scene,
							SHOW_SkeletalMeshes|SHOW_Materials,
							MainSceneRenderer->ViewFamily.CurrentWorldTime,
							MainSceneRenderer->ViewFamily.DeltaWorldTime,
							MainSceneRenderer->ViewFamily.CurrentRealTime, 
							FALSE, 
							FALSE, 
							FALSE, 
							TRUE, 
							TRUE, 
							1.0f, 
							FALSE, 
							TRUE	// Force the renderer to write its results to the RenderTarget
							);

						// create a view for the capture
						FViewInfo* View = new FViewInfo(
							&ViewFamily,
							NULL,
							-1,
							(const FSceneViewFamily*)&(MainSceneRenderer->ViewFamily),
							NULL,
							NULL,
							NULL,
							NULL,
							NULL,
							0,
							0,
							0,
							0,
							RTResource2D->GetSizeX(), 
							RTResource2D->GetSizeY(), 
							FMatrix::Identity, 
							FMatrix::Identity,
							FLinearColor::Black, 
							FLinearColor::White, 
							FLinearColor::White, 
							TSet<UPrimitiveComponent*>()
							);

						// add the view to the family
						ViewFamily.Views.AddItem(View);

						// Setup the rendertarget.
						RHISetRenderTarget(RTResource2D->GetRenderTargetSurface(), NULL);
						RHISetViewParameters(*View);
						RHISetMobileHeightFogParams(View->HeightFogParams);

						// Additive doesn't work for Xbox render target since it's reused
						//RHISetBlendState(TStaticBlendState<BO_Add, BF_One, BF_One, BO_Add, BF_One, BF_One>::GetRHI());

						RHISetBlendState(TStaticBlendState<>::GetRHI());

						// only delete mask list if rendered
						// Need to handle, SDPG_World and SDPG_Foreground. 
						for ( INT DPGIndex=SDPG_World; DPGIndex<=SDPG_Foreground; ++DPGIndex )
						{
							// Draw the mesh
							TDynamicPrimitiveDrawer<FHitMaskDrawingPolicyFactory> Drawer(
								View,DPGIndex,FHitMaskDrawingPolicyFactory::ContextType(MaskInfo.MaskLocation, MaskInfo.MaskStartPosition, MaskInfo.MaskRadius, MaskCullDistance, MaskInfo.MaskOnlyWhenFacing, RTResource2D),TRUE);

							Drawer.SetPrimitive(PrimitiveSceneInfo);

							// Only the section they want to generate mask
							Proxy->DrawDynamicElementsByMaterial(
								&Drawer,
								View,
								DPGIndex,
								0, 
								ForceLOD, 
								MaterialIndex);
						}
					}

					// Now I need to resolve everytime to reserve multiple hits
					RHICopyToResolveTarget(RTResource2D->GetRenderTargetSurface(), FALSE, FResolveParams());
				}

				MaskList.Remove(MaskID--);
			}
		}
		// Fading part
		else if ( FadingStartTimeSinceHit > 0.f && TimeSeconds - LastAddedTime > FadingStartTimeSinceHit && TimeSeconds - LastAddedTime < FadingStartTimeSinceHit+FadingDurationTime && TimeSeconds - LastCaptureTime > FadingIntervalTime )
		{
			// during this time, fade out
			LastCaptureTime = TimeSeconds;

			// Slowly fading out by setting color 0.99 resulting 0.99 * texture color
			// Although color seems a lot fast fading
			FLinearColor Color = FLinearColor(FadingPercentage, FadingPercentage, FadingPercentage, 1.f);
			FBatchedElements BatchedElements;
			FLOAT MinX = -1.0f - GPixelCenterOffset / ((FLOAT)RTResource2D->GetSizeX() * 0.5f);
			FLOAT MaxX = +1.0f - GPixelCenterOffset / ((FLOAT)RTResource2D->GetSizeX() * 0.5f);
			FLOAT MinY = +1.0f + GPixelCenterOffset / ((FLOAT)RTResource2D->GetSizeY() * 0.5f);
			FLOAT MaxY = -1.0f + GPixelCenterOffset / ((FLOAT)RTResource2D->GetSizeY() * 0.5f);

			INT V00 = BatchedElements.AddVertex(FVector4(MinX,MinY,0,1),FVector2D(0,0),Color,FHitProxyId());
			INT V10 = BatchedElements.AddVertex(FVector4(MaxX,MinY,0,1),FVector2D(1,0),Color,FHitProxyId());
			INT V01 = BatchedElements.AddVertex(FVector4(MinX,MaxY,0,1),FVector2D(0,1),Color,FHitProxyId());
			INT V11 = BatchedElements.AddVertex(FVector4(MaxX,MaxY,0,1),FVector2D(1,1),Color,FHitProxyId());
			RHISetRenderTarget(RTResource2D->GetRenderTargetSurface(),NULL);	
			// Draw a quad using the generated vertices.
			BatchedElements.AddTriangle(V00,V10,V11,RTResource2D,BLEND_Opaque);
			BatchedElements.AddTriangle(V00,V11,V01,RTResource2D,BLEND_Opaque);
			BatchedElements.Draw(FMatrix::Identity,RTResource2D->GetSizeX(),RTResource2D->GetSizeY(),FALSE);
			// Copy (resolve) the rendered image from the frame buffer to its render target texture
			RHICopyToResolveTarget(	RTResource2D->GetRenderTargetSurface(),	FALSE,	FResolveParams() );		
		}
	}
}

/*-----------------------------------------------------------------------------
USceneCaptureCubeMapComponent
-----------------------------------------------------------------------------*/

/**
* Create a new probe with info needed to render the scene
*/
FSceneCaptureProbe* USceneCaptureCubeMapComponent::CreateSceneCaptureProbe() 
{
	// any info from the component needed for capturing the scene should be copied to the probe
	return new FSceneCaptureProbeCube(
											Owner,
											TextureTarget,
											GetSceneShowFlags(),
											FLinearColor(ClearColor),
											bEnabled ? FrameRate : 0,
											PostProcess,
											bUseMainScenePostProcessSettings,
											bSkipUpdateIfTextureUsersOccluded,
											bSkipUpdateIfOwnerOccluded,
											bSkipRenderingDepthPrepass,
											MaxUpdateDist,
											MaxStreamingUpdateDist,
											MaxViewDistanceOverride,
											WorldLocation,
											NearPlane,
											FarPlane
											);
}

/*-----------------------------------------------------------------------------
FSceneCaptureProbeCube
-----------------------------------------------------------------------------*/

/**
* Called by the rendering thread to render the scene for the capture
* @param	MainSceneRenderer - parent scene renderer with info needed 
*			by some of the capture types.
*/
void FSceneCaptureProbeCube::CaptureScene( FSceneRenderer* MainSceneRenderer )
{
	check(MainSceneRenderer);

	// render target resource to render with
	FTextureRenderTargetResource* RTResource = TextureTarget ? TextureTarget->GetRenderTargetResource() : NULL;
	if( RTResource &&
		MainSceneRenderer->ViewFamily.Views.Num() &&
		UpdateRequired(MainSceneRenderer->ViewFamily) )
	{
		LastCaptureTime = MainSceneRenderer->ViewFamily.CurrentWorldTime;

		// projection matrix based on the fov,near/far clip settings
		// each face always uses a 90 degree field of view
		FPerspectiveMatrix ProjMatrix(
			90.f * (FLOAT)PI / 360.0f,
			(FLOAT)RTResource->GetSizeX(),
			(FLOAT)RTResource->GetSizeY(),
			NearPlane,
			FarPlane
			);

		// allocate view state, if necessary
		if (ViewStates.Num() == 0)
		{
			ViewStates.AddItem(GUseOcclusionQueriesForSceneCaptures ? AllocateViewState() : NULL);
		}

		// Get a list of primitives to hide from the cube map capture
		TSet<UPrimitiveComponent*> HiddenPrimitives;
		AWorldInfo* WorldInfo = GWorld->GetWorldInfo();
		if (WorldInfo != NULL && WorldInfo->GRI != NULL)
		{
			WorldInfo->GRI->UpdateHiddenComponentsForSceneCapture(HiddenPrimitives);
		}

		// should have a cube render target resource
		FTextureRenderTargetCubeResource* RTCubeResource = RTResource->GetTextureRenderTargetCubeResource();		
		check(RTCubeResource);
        // render scene once for each cube face
		for( INT FaceIdx=CubeFace_PosX; FaceIdx < CubeFace_MAX; FaceIdx++ )
		{
			// set current target face on cube render target
			RTCubeResource->SetCurrentTargetFace((ECubeFace)FaceIdx);
			// create a temp view family for rendering the scene. use the same scene as parent
			FSceneViewFamilyContext ViewFamily(
				RTCubeResource,
				(FSceneInterface*)MainSceneRenderer->Scene,
				ShowFlags,
				MainSceneRenderer->ViewFamily.CurrentWorldTime,
				MainSceneRenderer->ViewFamily.DeltaWorldTime,
				MainSceneRenderer->ViewFamily.CurrentRealTime, 
				FALSE, 
				FALSE, 
				FALSE, 
				TRUE, 
				TRUE, 
				1.0f, 
				FALSE, 
				TRUE	// Force the renderer to write its results to the RenderTarget
				);			
			// create a view for the capture
			FSceneView* View = new FSceneView(
				&ViewFamily,
				ViewStates(0),
				-1,
				(const FSceneViewFamily*)&(MainSceneRenderer->ViewFamily),
				NULL,
				ViewActor,
				PostProcess,
				NULL,
				NULL,
				0,
				0,
				RTResource->GetSizeX(),
				RTResource->GetSizeY(),
				CalcCubeFaceViewMatrix((ECubeFace)FaceIdx),
				ProjMatrix,
				BackgroundColor,
				FLinearColor(0.f,0.f,0.f,0.f),
				FLinearColor::White,
				HiddenPrimitives
				);

			// add the view to the family
			ViewFamily.Views.AddItem(View);
			// create a new scene renderer for rendering the capture
			FSceneRenderer* CaptureSceneRenderer = CreateSceneCaptureRenderer(
				View, 
				&ViewFamily,
				PostProcessProxies,
				NULL,
				MainSceneRenderer->CanvasTransform,
				TRUE
				);
			CaptureSceneRenderer->MaxViewDistanceSquaredOverride = (MaxViewDistanceOverrideSq > 0.0f) ? MaxViewDistanceOverrideSq : MAX_FLT;
			CaptureSceneRenderer->bUseDepthOnlyPass = !bSkipRenderingDepthPrepass;

			DOUBLE SavedTextureUpdateTime = RTResource->LastRenderTime;

			// render the scene to the target
			CaptureSceneRenderer->Render();

			// restore the texture update time if we're selectively updating based on it
			// so that any bits with the texture mapped in the capture don't count towards needing to render
			if (bSkipUpdateIfTextureUsersOccluded)
			{
				RTResource->LastRenderTime = SavedTextureUpdateTime;
			}

			// copy the results of the scene rendering from the target surface to its texture
			FResolveParams ResolveParams;
			ResolveParams.CubeFace = (ECubeFace)FaceIdx;
			RHICopyToResolveTarget(RTResource->GetRenderTargetSurface(), FALSE, ResolveParams);

			DeleteSceneCaptureRenderer(CaptureSceneRenderer);
		}
	}
}

/**
* Generates a view matrix for a cube face direction 
* @param	Face - enum for the cube face to use as the facing direction
* @return	view matrix for the cube face direction
*/
FMatrix FSceneCaptureProbeCube::CalcCubeFaceViewMatrix(ECubeFace Face)
{
	return MakeCubeFaceViewMatrix(Face, WorldLocation, FALSE);
}

/*-----------------------------------------------------------------------------
USceneCaptureReflectComponent
-----------------------------------------------------------------------------*/

/**
* Attach a new reflect capture component
*/
void USceneCaptureReflectComponent::Attach()
{
	Super::Attach();
}

/**
* Create a new probe with info needed to render the scene
*/
FSceneCaptureProbe* USceneCaptureReflectComponent::CreateSceneCaptureProbe() 
{ 
	// use the actor's view direction as the reflecting normal
	FVector ViewActorDir( Owner ? Owner->Rotation.Vector() : FVector(0,0,1) );
	ViewActorDir.Normalize();
	FVector ViewActorPos( Owner ? Owner->Location : FVector(0,0,0) );

	// create the mirror plane	
	FPlane MirrorPlane = FPlane( ViewActorPos, ViewActorDir );

	// any info from the component needed for capturing the scene should be copied to the probe
	return new FSceneCaptureProbeReflect(
								Owner,
								TextureTarget,
								GetSceneShowFlags(),
								FLinearColor(ClearColor),
								bEnabled ? FrameRate : 0,
								PostProcess,
								bUseMainScenePostProcessSettings,
								bSkipUpdateIfTextureUsersOccluded,
								bSkipUpdateIfOwnerOccluded,
								bSkipRenderingDepthPrepass,
								MaxUpdateDist,
								MaxStreamingUpdateDist,
								MaxViewDistanceOverride,
								MirrorPlane
								);
}

/*-----------------------------------------------------------------------------
FSceneCaptureProbeReflect
-----------------------------------------------------------------------------*/

/**
 * Wrapper for performing occlusion queries on a UPrimitiveComponent object
 *
 */
class FPrimitiveComponentOcclusionWrapper
{
protected:
	UPrimitiveComponent* Component;
	FBoxSphereBounds Bounds;
	UBOOL bIgnoreNearPlaneIntersection;
	UBOOL bAllowApproximateOcclusion;
public:
	inline FPrimitiveComponentOcclusionWrapper(UPrimitiveComponent* InComponent, UBOOL bInIgnoreNearPlaneIntersection, UBOOL bInAllowApproximateOcclusion)
		:	Component(InComponent)
		,	Bounds(Component->Bounds)
		,	bIgnoreNearPlaneIntersection(bInIgnoreNearPlaneIntersection)
		,	bAllowApproximateOcclusion(bInAllowApproximateOcclusion)
	{
		Bounds.BoxExtent = Bounds.BoxExtent * OCCLUSION_SLOP + OCCLUSION_SLOP;
		Bounds.SphereRadius = Bounds.SphereRadius * OCCLUSION_SLOP + OCCLUSION_SLOP;
	}

	inline INT GetVisibilityId() const
	{
		//@todo - okay to use precomputed visibility on the game thread?
		return INDEX_NONE;
	}

	inline UPrimitiveComponent* GetComponent() const
	{
		return Component;
	}

	inline UBOOL IgnoresNearPlaneIntersection() const
	{
		return bIgnoreNearPlaneIntersection;
	}

	inline UBOOL AllowsApproximateOcclusion() const
	{
		return bAllowApproximateOcclusion;
	}

	inline UBOOL IsOccludable(FViewInfo&) const
	{
		return TRUE;
	}

	inline FLOAT PixelPercentageOnFirstFrame() const
	{
		return GEngine->MaxOcclusionPixelsFraction;
	}

	inline const FBoxSphereBounds& GetOccluderBounds() const
	{
		return Bounds;
	}

	inline UBOOL RequiresOcclusionForCorrectness() const
	{
		return FALSE;
	}
};

/** 
* Determine if a capture is needed based on the given ViewFamily
* @param ViewFamily - the main renderer's ViewFamily
* @return TRUE if the capture needs to be updated
*/
UBOOL FSceneCaptureProbeReflect::UpdateRequired( const FSceneViewFamily& ViewFamily )
{
	if (bSkipUpdateIfOwnerOccluded)
	{
		UStaticMeshComponent* PrimComponent;
		INT PrimIndex = INDEX_NONE;
		if (const_cast<AActor*>(ViewActor)->Components.FindItemByClass<UStaticMeshComponent>(&PrimComponent, &PrimIndex) == FALSE)
		{
			// If the mesh doesn't exist, we can't do any better job of determining if an update is needed.
			return ((TimeBetweenCaptures == 0 && LastCaptureTime == 0) ||
				(TimeBetweenCaptures > 0 && (ViewFamily.CurrentWorldTime - LastCaptureTime) >= TimeBetweenCaptures));
		}
		else if (PrimComponent->HiddenGame)
		{
			// We've got a mesh but it's not visible, so we need to explicitly do occlusion queries for it
			PrimComponent->UpdateBounds();

			// Check to see if the reflection plane actor static mesh is in the frustum for at least one view.
			UBOOL bIsVisible = FALSE;
			for (INT ViewIndex = 0; (ViewIndex < ViewFamily.Views.Num()) && !bIsVisible; ViewIndex++)
			{
				const FSceneView* const View = ViewFamily.Views(ViewIndex);

				if (View->ViewFrustum.IntersectBox(PrimComponent->Bounds.Origin, PrimComponent->Bounds.BoxExtent))
				{
					bIsVisible = TRUE;
				}
			}

			if (!bIsVisible)
			{
				return FALSE;
			}

			// Might be visible, do an occlusion query in every view to be sure
			FPrimitiveComponentOcclusionWrapper Primitive(PrimComponent, TRUE, FALSE);
			for (INT ViewIndex = 0; ViewIndex < ViewFamily.Views.Num(); ViewIndex++)
			{
				// NOTE: Assuming this cast is always safe!
				FViewInfo* View = (FViewInfo*)ViewFamily.Views(ViewIndex);
				FSceneViewState* SceneViewState = static_cast<FSceneViewState*>(View->State);
				checkSlow(SceneViewState != NULL);

				UBOOL bIsDefinitelyUnoccluded;
				UBOOL bIsOccluded = SceneViewState->UpdatePrimitiveOcclusion(Primitive, *View, ViewFamily.CurrentRealTime, TRUE, /*out*/bIsDefinitelyUnoccluded);

				if (!bIsOccluded)
				{
					// Update the last rendered time so the parent FSceneCaptureProbe call will determine that it's visible and needs an update
					const_cast<AActor*>(ViewActor)->LastRenderTime = ViewFamily.CurrentRealTime;
					break;
				}
			}
		}
	}

	return FSceneCaptureProbe::UpdateRequired(ViewFamily);
}

/**
* Called by the rendering thread to render the scene for the capture
* @param	MainSceneRenderer - parent scene renderer with info needed 
*			by some of the capture types.
*/
void FSceneCaptureProbeReflect::CaptureScene( FSceneRenderer* MainSceneRenderer )
{
	check(MainSceneRenderer);

	// render target resource to render with
	FTextureRenderTargetResource* RTResource = TextureTarget ? TextureTarget->GetRenderTargetResource() : NULL;
	if (RTResource != NULL && MainSceneRenderer->ViewFamily.Views.Num() && UpdateRequired(MainSceneRenderer->ViewFamily) &&
		GSceneRenderTargets.GetBufferSizeX() > 0 &&
		GSceneRenderTargets.GetBufferSizeY() > 0)
	{ 
		// make sure the render targets are clamped to the existing scene buffer sizes since we never render outside of the view region
		RTResource->ClampSize(GSceneRenderTargets.GetBufferSizeX(),GSceneRenderTargets.GetBufferSizeY());
		
		LastCaptureTime = MainSceneRenderer->ViewFamily.CurrentWorldTime;
		// should have a 2d render target resource
		check(RTResource->GetTextureRenderTarget2DResource());
		// create a temp view family for rendering the scene. use the same scene as parent
		FSceneViewFamilyContext ViewFamily(
			RTResource,
			(FSceneInterface*)MainSceneRenderer->Scene,
			ShowFlags,
			MainSceneRenderer->ViewFamily.CurrentWorldTime,
			MainSceneRenderer->ViewFamily.DeltaWorldTime,
			MainSceneRenderer->ViewFamily.CurrentRealTime, 
			FALSE, 
			FALSE, 
			FALSE, 
			TRUE, 
			TRUE, 
			1.0f, 
			FALSE, 
			TRUE	// Force the renderer to write its results to the RenderTarget
			);

		INT MaxViewIdx = GIsEditor ? 1 : MainSceneRenderer->ViewFamily.Views.Num(); 

		// allocate view state, if necessary
		if (ViewStates.Num() != MaxViewIdx)
		{
			ViewStates.Empty(MaxViewIdx);
			for (INT ViewIndex = 0; ViewIndex < MaxViewIdx; ViewIndex++)
			{
				ViewStates.AddItem(GUseOcclusionQueriesForSceneCaptures ? AllocateViewState() : NULL);
			}
		}

		// Get a list of primitives to hide from the capture
		TSet<UPrimitiveComponent*> HiddenPrimitives;
		AWorldInfo* WorldInfo = GWorld->GetWorldInfo();
		if (WorldInfo != NULL && WorldInfo->GRI != NULL)
		{
			WorldInfo->GRI->UpdateHiddenComponentsForSceneCapture(HiddenPrimitives);
		}

		for( INT ViewIdx=0; ViewIdx < MaxViewIdx; ViewIdx++ )
		{
			// use the first view as the parent
			FSceneView* ParentView = (FSceneView*)MainSceneRenderer->ViewFamily.Views(ViewIdx);

			// create a mirror matrix and premultiply the view transform by it
			FMirrorMatrix MirrorMatrix( MirrorPlane );
			FMatrix ViewMatrix(MirrorMatrix * ParentView->ViewMatrix);

			// transform the clip plane so that it is in view space
			FPlane MirrorPlaneViewSpace = MirrorPlane.TransformBy(ViewMatrix);

			// create a skewed projection matrix that aligns the near plane with the mirror plane
			// so that items behind the plane are properly clipped
			FClipProjectionMatrix ClipProjectionMatrix( ParentView->ProjectionMatrix, MirrorPlaneViewSpace );
 
			FLOAT X = (FLOAT)RTResource->GetSizeX() * ((FLOAT)ParentView->RenderTargetX / GSceneRenderTargets.GetBufferSizeX());
			FLOAT Y = (FLOAT)RTResource->GetSizeY() * ((FLOAT)ParentView->RenderTargetY / GSceneRenderTargets.GetBufferSizeY());
			FLOAT SizeX = (FLOAT)RTResource->GetSizeX() * ((FLOAT)ParentView->RenderTargetSizeX / GSceneRenderTargets.GetBufferSizeX());
			FLOAT SizeY = (FLOAT)RTResource->GetSizeY() * ((FLOAT)ParentView->RenderTargetSizeY / GSceneRenderTargets.GetBufferSizeY());

			// create a view for the capture
			FSceneView* View = new FSceneView(
				&ViewFamily,
				ViewStates(ViewIdx),
				ViewIdx,
				(const FSceneViewFamily*)&(MainSceneRenderer->ViewFamily),
				NULL,
				ViewActor,
				PostProcess,
				NULL,
				NULL,
				X,
				Y,
				SizeX,
				SizeY,
				ViewMatrix,
				ClipProjectionMatrix,
				BackgroundColor,
				FLinearColor(0.f,0.f,0.f,0.f),
				FLinearColor::White,
				HiddenPrimitives
				);

			
			// add the view to the family
			ViewFamily.Views.AddItem(View);
		}
		
		// create a new scene renderer for rendering the capture
		FSceneRenderer* CaptureSceneRenderer = ::new FSceneRenderer(
			&ViewFamily,
			NULL,
			MainSceneRenderer->CanvasTransform,
			TRUE
#if UE3_RETAIL_TD
			, TRUE
#endif
			);
		CaptureSceneRenderer->MaxViewDistanceSquaredOverride = (MaxViewDistanceOverrideSq > 0.0f) ? MaxViewDistanceOverrideSq : MAX_FLT;
		CaptureSceneRenderer->bUseDepthOnlyPass = !bSkipRenderingDepthPrepass;

		DOUBLE SavedTextureUpdateTime = RTResource->LastRenderTime;

		// render the scene to the target
		CaptureSceneRenderer->Render();

		// restore the texture update time if we're selectively updating based on it
		// so that any bits with the texture mapped in the capture don't count towards needing to render
		if (bSkipUpdateIfTextureUsersOccluded)
		{
			RTResource->LastRenderTime = SavedTextureUpdateTime;
		}

		// copy the results of the scene rendering from the target surface to its texture
		RHICopyToResolveTarget(RTResource->GetRenderTargetSurface(), FALSE, FResolveParams());

		delete CaptureSceneRenderer;
	}
}

/*-----------------------------------------------------------------------------
USceneCapturePortalComponent
-----------------------------------------------------------------------------*/

/**
* Attach a new portal capture component
*/
void USceneCapturePortalComponent::Attach()
{
	Super::Attach();
}

void USceneCapturePortalComponent::execSetCaptureParameters(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT_OPTX(UTextureRenderTarget2D, NewTextureTarget, TextureTarget);
	P_GET_FLOAT_OPTX(NewScaleFOV, ScaleFOV);
	P_GET_ACTOR_OPTX(NewViewDest, ViewDestination);
	P_FINISH;

	// set the parameters
	TextureTarget = NewTextureTarget;
	ScaleFOV = NewScaleFOV;
	ViewDestination = NewViewDest;

	// update the sync components
	ASceneCaptureActor* CaptureActor = Cast<ASceneCaptureActor>(GetOwner());
	if (CaptureActor != NULL)
	{
		CaptureActor->SyncComponents();
	}

	BeginDeferredReattach();
}

/**
* Create a new probe with info needed to render the scene
*/
FSceneCaptureProbe* USceneCapturePortalComponent::CreateSceneCaptureProbe() 
{
	// source actor is always owner
	AActor* SrcActor = Owner;
	// each portal has a destination actor (default to our Owner if one is not avaialble)
	AActor* DestActor = ViewDestination ? ViewDestination : Owner;
	check(SrcActor && DestActor);

	FRotator SrcRotation = SrcActor->Rotation;

	// form a transform that takes a point relative to the dest actor and places it 
	// in that same relative location with respect to the source actor.
	// Notice that all roll is take off the rotation in this calculation. This is intentional
	// because we don't want the actor's roll to cause the rendered scene to be rolled.
	FMatrix DestWorldToLocalM( FTranslationMatrix( -DestActor->Location ) * 
		FInverseRotationMatrix( FVector(DestActor->Rotation.Vector()).Rotation() )
		);

	// invert the source rotation because when viewing the portal we will be looking through the actor
	FMatrix SrcLocalToWorldM( FRotationMatrix( FVector(-SrcRotation.Vector()).Rotation() ) *
		FTranslationMatrix( SrcActor->Location )
		);

	// Transform for source to destination view
	FMatrix SrcToDestChangeBasisM = DestWorldToLocalM * SrcLocalToWorldM;

	// create the Clip plane (negated because we want to clip things BEHIND the source actor's plane
	FPlane ClipPlane = FPlane( SrcActor->Location, -SrcRotation.Vector() );

	// any info from the component needed for capturing the scene should be copied to the probe
	return new FSceneCaptureProbePortal(
		Owner,
		TextureTarget,
		GetSceneShowFlags(),
		FLinearColor(ClearColor),
		bEnabled ? FrameRate : 0,
		PostProcess,
		bUseMainScenePostProcessSettings,
		bSkipUpdateIfTextureUsersOccluded,
		bSkipUpdateIfOwnerOccluded,
		bSkipRenderingDepthPrepass,
		MaxUpdateDist,
		MaxStreamingUpdateDist,
		MaxViewDistanceOverride,
		SrcToDestChangeBasisM,
		DestActor,
		ClipPlane
		);
}

/*-----------------------------------------------------------------------------
FSceneCaptureProbePortal
-----------------------------------------------------------------------------*/

/**
* Called by the rendering thread to render the scene for the capture
* @param	MainSceneRenderer - parent scene renderer with info needed 
*			by some of the capture types.
*/
void FSceneCaptureProbePortal::CaptureScene( FSceneRenderer* MainSceneRenderer )
{
	// render target resource to render with
	FTextureRenderTargetResource* RTResource = TextureTarget ? TextureTarget->GetRenderTargetResource() : NULL;
	if (RTResource != NULL && MainSceneRenderer->ViewFamily.Views.Num() && UpdateRequired(MainSceneRenderer->ViewFamily) &&
		GSceneRenderTargets.GetBufferSizeX() > 0 && GSceneRenderTargets.GetBufferSizeY() > 0)
	{
		// make sure the render targets are clamped to the existing scene buffer sizes since we never render outside of the view region
		RTResource->ClampSize(GSceneRenderTargets.GetBufferSizeX(),GSceneRenderTargets.GetBufferSizeY());

		LastCaptureTime = MainSceneRenderer->ViewFamily.CurrentWorldTime;
		// should have a 2d render target resource
		check(RTResource->GetTextureRenderTarget2DResource());
		// create a temp view family for rendering the scene. use the same scene as parent
		FSceneViewFamilyContext ViewFamily(
			RTResource,
			(FSceneInterface*)MainSceneRenderer->Scene,
			ShowFlags,
			MainSceneRenderer->ViewFamily.CurrentWorldTime,
			MainSceneRenderer->ViewFamily.DeltaWorldTime,
			MainSceneRenderer->ViewFamily.CurrentRealTime, 
			FALSE, 
			FALSE, 
			FALSE, 
			TRUE, 
			TRUE, 
			1.0f, 
			FALSE, 
			TRUE	// Force the renderer to write its results to the RenderTarget
			);

		// all prim components from the destination portal should be hidden
		TSet<UPrimitiveComponent*> HiddenPrimitives;
		for( INT CompIdx=0; CompIdx < DestViewActor->Components.Num(); CompIdx++ )
		{
			UPrimitiveComponent* PrimitiveComponent = Cast<UPrimitiveComponent>(DestViewActor->Components(CompIdx));
			if( PrimitiveComponent && !PrimitiveComponent->bIgnoreHiddenActorsMembership )
			{
				HiddenPrimitives.Add(PrimitiveComponent);
			}
		}

		INT MaxViewIdx = GIsEditor ? 1 : MainSceneRenderer->ViewFamily.Views.Num(); 

		// allocate view state, if necessary
		if (ViewStates.Num() != MaxViewIdx)
		{
			ViewStates.Empty(MaxViewIdx);
			for (INT ViewIndex = 0; ViewIndex < MaxViewIdx; ViewIndex++)
			{
				ViewStates.AddItem(GUseOcclusionQueriesForSceneCaptures ? AllocateViewState() : NULL);
			}
		}

		for( INT ViewIdx=0; ViewIdx < MaxViewIdx; ViewIdx++ )
		{
			// use the first view as the parent
			FSceneView* ParentView = (FSceneView*)MainSceneRenderer->ViewFamily.Views(ViewIdx);

			// transform view matrix so that it is relative to Destination 
			FMatrix ViewMatrix = SrcToDestChangeBasisM * ParentView->ViewMatrix;			
			
			// transform the clip plane so that it is in view space
			FPlane MirrorPlaneViewSpace = ClipPlane.TransformBy(ParentView->ViewMatrix);

			// create a skewed projection matrix that aligns the near plane with the mirror plane
			// so that items behind the plane are properly clipped
			FClipProjectionMatrix ClipProjectionMatrix( ParentView->ProjectionMatrix, MirrorPlaneViewSpace );

			FLOAT X = (FLOAT)RTResource->GetSizeX() * ((FLOAT)ParentView->RenderTargetX / GSceneRenderTargets.GetBufferSizeX());
			FLOAT Y = (FLOAT)RTResource->GetSizeY() * ((FLOAT)ParentView->RenderTargetY / GSceneRenderTargets.GetBufferSizeY());
			FLOAT SizeX = (FLOAT)RTResource->GetSizeX() * ((FLOAT)ParentView->RenderTargetSizeX / GSceneRenderTargets.GetBufferSizeX());
			FLOAT SizeY = (FLOAT)RTResource->GetSizeY() * ((FLOAT)ParentView->RenderTargetSizeY / GSceneRenderTargets.GetBufferSizeY());

			// create a view for the capture
			FSceneView* View = new FSceneView(
				&ViewFamily,
				ViewStates(ViewIdx),
				ViewIdx,
				(const FSceneViewFamily*)&(MainSceneRenderer->ViewFamily),
				NULL,
				ViewActor,
				PostProcess,
				NULL,
				NULL,
				X,
				Y,
				SizeX,
				SizeY,
				ViewMatrix,
				ClipProjectionMatrix,
				BackgroundColor,
				FLinearColor(0.f,0.f,0.f,0.f),
				FLinearColor::White,
				HiddenPrimitives
				);
			// add the view to the family
			ViewFamily.Views.AddItem(View);
		}

		// create a new scene renderer for rendering the capture
		FSceneRenderer* CaptureSceneRenderer = ::new FSceneRenderer(
			&ViewFamily,
			NULL,
			MainSceneRenderer->CanvasTransform,
			TRUE
			);
		CaptureSceneRenderer->MaxViewDistanceSquaredOverride = (MaxViewDistanceOverrideSq > 0.0f) ? MaxViewDistanceOverrideSq : MAX_FLT;
		CaptureSceneRenderer->bUseDepthOnlyPass = !bSkipRenderingDepthPrepass;

		DOUBLE SavedTextureUpdateTime = RTResource->LastRenderTime;

		// render the scene to the target
		CaptureSceneRenderer->Render();

		// restore the texture update time if we're selectively updating based on it
		// so that any bits with the texture mapped in the capture don't count towards needing to render
		if (bSkipUpdateIfTextureUsersOccluded)
		{
			RTResource->LastRenderTime = SavedTextureUpdateTime;
		}
 
		// copy the results of the scene rendering from the target surface to its texture
		RHICopyToResolveTarget(RTResource->GetRenderTargetSurface(), FALSE, FResolveParams());

		delete CaptureSceneRenderer;
	}

}

/**
*	Return the location of the ViewActor of the probe.
*
*	@param  FVector		The location of the probes ViewActor
*	@return	TRUE if view actor exist and location is valid
*/
UBOOL FSceneCaptureProbePortal::GetViewActorLocation(FVector & ViewLocation) const
{
	if (DestViewActor)
	{
		ViewLocation = DestViewActor->Location;
		return TRUE;
	}

	return FSceneCaptureProbe::GetViewActorLocation(ViewLocation);
}

/*-----------------------------------------------------------------------------
ASceneCapture2DActor
-----------------------------------------------------------------------------*/

/**
 * Sync updated properties
 */
/*-----------------------------------------------------------------------------
ASceneCaptureReflectActor
-----------------------------------------------------------------------------*/

/*-----------------------------------------------------------------------------
FSceneCaptureProxy
-----------------------------------------------------------------------------*/

/**
* Constructor
*
* @param InViewport - parent viewport to use for rendering
* @param InParentViewFamily - view family of parent needed for rendering a scene capture
*/
FSceneCaptureProxy::FSceneCaptureProxy(FViewport* InViewport, const FSceneViewFamily* InParentViewFamily)
: Viewport(InViewport)
, ParentViewFamily(InParentViewFamily)
{	
}

/**
* Render the scene capture probe without relying on regular viewport rendering of the scene
* Note that this call will Begin/End frame without swapping
*
* @param CaptureProbe - the probe to render, will be deleted after rendering is completed on the render thread
* @param bFlushRendering - TRUE if render commands should be flushed and block for it to finish
*/
void FSceneCaptureProxy::Render(FSceneCaptureProbe* CaptureProbe,UBOOL bFlushRendering)
{
	// create a temp parent scene renderer which will get deleted after we render the scene
	FSceneRenderer* SceneRenderer = new FSceneRenderer(ParentViewFamily,NULL,FCanvas::CalcBaseTransform2D(Viewport->GetSizeX(),Viewport->GetSizeY()),TRUE);
	
	// parameters to use on ther render thread
	struct FCaptureParams
	{
		FSceneCaptureProbe* CaptureProbe;
		FViewport* Viewport;
		FSceneRenderer*	SceneRenderer;	
	};
	
	FCaptureParams CaptureParams =
	{
		CaptureProbe,
		Viewport,
		SceneRenderer,
	};

	// queue scene capture on render thread
	ENQUEUE_UNIQUE_RENDER_COMMAND_ONEPARAMETER(
		SceneCaptureProxyRenderCommand,
		FCaptureParams,Params,CaptureParams,
	{
		// render the scene capture probe 
		Params.Viewport->BeginRenderFrame();
		FMemMark MemStackMark(GRenderingThreadMemStack);
		Params.CaptureProbe->CaptureScene(Params.SceneRenderer);
		Params.Viewport->EndRenderFrame(FALSE,FALSE);

		// delete the probe and the scene renderer on the render thread when finished
		delete Params.CaptureProbe;
		delete Params.SceneRenderer;			
	});
	// force flush if needed
	if( bFlushRendering )
	{
		FlushRenderingCommands();
	}
}
#endif // UE3_RETAIL_TD

void USceneCaptureCubeMapComponent::Attach()
{
	NearPlane = Max(NearPlane, MIN_NEAR_PLANE);
	FarPlane = Clamp(FarPlane, NearPlane, MAX_FAR_PLANE);
	Super::Attach();
}

void USceneCaptureCubeMapComponent::SetParentToWorld(const FMatrix& ParentToWorld)
{
	WorldLocation = ParentToWorld.GetOrigin();
	Super::SetParentToWorld(ParentToWorld);
}

void ASceneCaptureCubeMapActor::Init()
{
	if (GEngine->SceneCaptureCubeActorMaterial && !CubeMaterialInst)
	{
		CubeMaterialInst = ConstructObject<UMaterialInstanceConstant>(
			UMaterialInstanceConstant::StaticClass(),
#if UE3_RETAIL_TD
			GetTransientPackage(),
#else
			INVALID_OBJECT,
#endif
			NAME_None, RF_Transient, NULL);
		CubeMaterialInst->SetParent(GEngine->SceneCaptureCubeActorMaterial);
	}

	if (StaticMesh && CubeMaterialInst)
	{
		if (StaticMesh->Materials.Num() == 0)
		{
			StaticMesh->Materials.Add();
		}
		StaticMesh->Materials(0) = CubeMaterialInst;
	}
}

void ASceneCaptureCubeMapActor::PostLoad()
{
	Super::PostLoad();
	Init();
	SyncComponents();
}

void ASceneCaptureCubeMapActor::Spawned()
{
	Super::Spawned();
	Init();
	SyncComponents();
}

void ASceneCaptureCubeMapActor::FinishDestroy()
{
	if (StaticMesh)
	{
		for (INT Index = 0; Index < StaticMesh->Materials.Num(); ++Index)
		{
			if (StaticMesh->Materials(Index) == CubeMaterialInst)
			{
				StaticMesh->Materials(Index) = NULL;
			}
		}
	}
	CubeMaterialInst = NULL;
	Super::FinishDestroy();
}

void ASceneCaptureCubeMapActor::SyncComponents()
{
	if (USceneCaptureCubeMapComponent* Capture = Cast<USceneCaptureCubeMapComponent>(SceneCapture))
	{
		if (CubeMaterialInst)
		{
			CubeMaterialInst->SetTextureParameterValue(FName(TEXT("TexCube")), Capture->TextureTarget);
		}
	}
}

void ASceneCaptureActor::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	SyncComponents();
	Super::PostEditChangeProperty(PropertyChangedEvent);
}

/** synchronize components after load */
void ASceneCaptureActor::PostLoad()
{
	Super::PostLoad();
	SyncComponents();
}

#if WITH_EDITOR || UE3_RETAIL_TD
void ASceneCaptureActor::CheckForErrors()
{
	Super::CheckForErrors();
	if( SceneCapture == NULL )
	{
#if UE3_RETAIL_TD
		GWarn->MapCheck_Add(MCTYPE_WARNING, this, *FString::Printf(
			TEXT("%s : SceneCaptureActor has NULL SceneCapture property - please delete!"), *GetName()),
			TEXT("SceneCaptureNull"));
#else
		GWarn->MapCheck_Add( MCTYPE_WARNING, this, *FString::Printf( LocalizeSecure( LocalizeUnrealEd( "MapCheck_Message_SceneCaptureNull" ), *GetName() ) ), TEXT( "SceneCaptureNull" ) );
#endif
	}
}
#endif

void ASceneCaptureReflectActor::Init()
{
	if( GEngine->SceneCaptureReflectActorMaterial && !ReflectMaterialInst )
	{
		// create new instance
		// note that it has to be RF_Transient or the map won't save
		ReflectMaterialInst = ConstructObject<UMaterialInstanceConstant>( 
			UMaterialInstanceConstant::StaticClass(),
#if UE3_RETAIL_TD
			GetTransientPackage(),
#else
			INVALID_OBJECT,
#endif
			NAME_None, 
			RF_Transient, 
			NULL );

		// init with the parent material
		ReflectMaterialInst->SetParent( GEngine->SceneCaptureReflectActorMaterial );		
	}

	if( StaticMesh && ReflectMaterialInst )
	{
		// assign the material instance to the static mesh plane
		if( StaticMesh->Materials.Num() == 0 )
		{
			// add a slot if needed
			StaticMesh->Materials.Add();
		}
		// only one material entry
		StaticMesh->Materials(0) = ReflectMaterialInst;
	}
}

/**
 * Called when the actor is loaded
 */
void ASceneCaptureReflectActor::PostLoad()
{
	Super::PostLoad();

	// initialize components
    Init();	

	// update
	SyncComponents();
}

/**
 * Called when the actor is spawned
 */
void ASceneCaptureReflectActor::Spawned()
{
	Super::Spawned();

	// initialize components
    Init();	

	// update
	SyncComponents();
}

/**
 * Called when the actor is destroyed
 */
void ASceneCaptureReflectActor::FinishDestroy()
{
	// clear the references to the reflect material instance
	if( StaticMesh )
	{
        for( INT i=0; i < StaticMesh->Materials.Num(); i++ )
		{
			if( StaticMesh->Materials(i) == ReflectMaterialInst ) {
				StaticMesh->Materials(i) = NULL;
			}
		}
	}
	ReflectMaterialInst = NULL;

	Super::FinishDestroy();
}

/**
 * Sync updated properties
 */
void ASceneCaptureReflectActor::SyncComponents()
{
	USceneCaptureReflectComponent* SceneCaptureReflect = Cast<USceneCaptureReflectComponent>(SceneCapture);	

	if( !SceneCaptureReflect )
		return;

	if( ReflectMaterialInst )
	{
		// update the material instance texture parameter
        ReflectMaterialInst->SetTextureParameterValue( FName(TEXT("ScreenTex")), SceneCaptureReflect->TextureTarget );        
	}
}

/*-----------------------------------------------------------------------------
ASceneCapturePortalActor
-----------------------------------------------------------------------------*/

/**
* Sync updated properties
*/
void ASceneCapturePortalActor::SyncComponents()
{
	USceneCapturePortalComponent* SceneCapturePortal = Cast<USceneCapturePortalComponent>(SceneCapture);

	if( !SceneCapturePortal )
		return;

	if( ReflectMaterialInst )
	{
		// update the material instance texture parameter
		ReflectMaterialInst->SetTextureParameterValue( FName(TEXT("ScreenTex")), SceneCapturePortal->TextureTarget );        
	}
}

#if UE3_RETAIL_TD
namespace UE3::RetailEngine
{
UClass* StaticClassSceneCaptureReflectComponent() { return USceneCaptureReflectComponent::StaticClass(); }
UClass* StaticClassSceneCaptureActor() { return ASceneCaptureActor::StaticClass(); }
UClass* StaticClassSceneCapture2DActor() { return ASceneCapture2DActor::StaticClass(); }
UClass* StaticClassSceneCaptureCubeMapActor() { return ASceneCaptureCubeMapActor::StaticClass(); }
UClass* StaticClassSceneCaptureCubeMapComponent() { return USceneCaptureCubeMapComponent::StaticClass(); }
UClass* StaticClassSceneCaptureReflectActor() { return ASceneCaptureReflectActor::StaticClass(); }
UClass* StaticClassSceneCapturePortalActor() { return ASceneCapturePortalActor::StaticClass(); }
}
#endif

void ASceneCapture2DActor::SyncComponents()
{
	USceneCapture2DComponent* SceneCapture2D = Cast<USceneCapture2DComponent>(SceneCapture);

	// update the draw frustum component to match the scene capture settings
	if( DrawFrustum &&
		SceneCapture2D )
	{
		//@r2t todo - texture on near plane doesn't display ATM
		// set texture to display on near plane
        DrawFrustum->Texture = SceneCapture2D->TextureTarget;
		// FOV
		DrawFrustum->FrustumAngle = SceneCapture2D->FieldOfView;
        // near/far plane
		const FLOAT MIN_NEAR_DIST = 50.f;
		const FLOAT MIN_FAR_DIST = 200.f;
		DrawFrustum->FrustumStartDist = Max( SceneCapture2D->NearPlane, MIN_NEAR_DIST );
		DrawFrustum->FrustumEndDist = Max( SceneCapture2D->FarPlane, MIN_FAR_DIST );
		// update aspect ratio
		if( SceneCapture2D->TextureTarget )
		{
			FLOAT fAspect = (FLOAT)SceneCapture2D->TextureTarget->SizeX / (FLOAT)SceneCapture2D->TextureTarget->SizeY;
			DrawFrustum->FrustumAspectRatio = fAspect;
		}
	}
}
