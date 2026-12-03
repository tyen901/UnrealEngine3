#include "EnginePrivate.h"
#include "EngineCameraClassesProfile.h"
#include "UnCoreNative.h"

#if defined(UE3_RETAIL_NATIVE_LOOKUP)

static_assert(sizeof(AAnimatedCamera) == 0x5b4);

IMPLEMENT_CLASS(AAnimatedCamera);

namespace
{
	const ACameraActor* DefaultCameraActor()
	{
		return ACameraActor::StaticClass()->GetDefaultObject<ACameraActor>();
	}

	template <typename Visitor>
	void VisitAnimatedCameraFields(Visitor&& Visit)
	{
		Visit(&ACameraActor::AspectRatio);
		Visit(&ACameraActor::FOVAngle);
		Visit(&AActor::DrawScale);
		Visit(&AActor::DrawScale3D);
	}

	template <typename Visitor>
	void VisitAnimatedPostProcessFields(Visitor&& Visit)
	{
		Visit(&FPostProcessSettings::Bloom_Scale);
		Visit(&FPostProcessSettings::DOF_FalloffExponent);
		Visit(&FPostProcessSettings::DOF_BlurKernelSize);
		Visit(&FPostProcessSettings::DOF_MaxNearBlurAmount);
		Visit(&FPostProcessSettings::DOF_MaxFarBlurAmount);
		Visit(&FPostProcessSettings::DOF_FocusInnerRadius);
		Visit(&FPostProcessSettings::DOF_FocusDistance);
		Visit(&FPostProcessSettings::MotionBlur_MaxVelocity);
		Visit(&FPostProcessSettings::MotionBlur_Amount);
		Visit(&FPostProcessSettings::MotionBlur_CameraRotationThreshold);
		Visit(&FPostProcessSettings::MotionBlur_CameraTranslationThreshold);
		Visit(&FPostProcessSettings::Scene_Desaturation);
		Visit(&FPostProcessSettings::Scene_HighLights);
		Visit(&FPostProcessSettings::Scene_MidTones);
		Visit(&FPostProcessSettings::Scene_Shadows);
	}

	void ClearCameraPose(ACameraActor& Camera)
	{
		Camera.Location = FVector(0.f, 0.f, 0.f);
		Camera.Rotation = FRotator(0, 0, 0);
	}

	void ResetAnimatedCamera(ACameraActor* Camera)
	{
		if (Camera)
		{
			ClearCameraPose(*Camera);
			const ACameraActor& Defaults = *DefaultCameraActor();
			VisitAnimatedCameraFields([&](auto Field)
			{
				Camera->*Field = Defaults.*Field;
			});
			VisitAnimatedPostProcessFields([&](auto Field)
			{
				Camera->CamOverridePostProcess.*Field = Defaults.CamOverridePostProcess.*Field;
			});
		}
	}

	void AccumulateCameraSettings(const ACameraActor* Sample, ACameraActor* Accumulator, FLOAT Weight)
	{
		if (Sample && Accumulator)
		{
			const ACameraActor& Defaults = *DefaultCameraActor();
			VisitAnimatedCameraFields([&](auto Field)
			{
				Accumulator->*Field += ((Sample->*Field) - (Defaults.*Field)) * Weight;
			});
			VisitAnimatedPostProcessFields([&](auto Field)
			{
				Accumulator->CamOverridePostProcess.*Field +=
					(Sample->CamOverridePostProcess.*Field - Defaults.CamOverridePostProcess.*Field) * Weight;
			});
		}
	}

	const Native* FindAnimatedCameraNative(const TCHAR* Name)
	{
		static const struct
		{
			const TCHAR* Name;
			Native Function;
		} Entries[] =
		{
			{ TEXT("intAAnimatedCameraexecStopCameraAnim"), static_cast<Native>(&AAnimatedCamera::execStopCameraAnim) },
			{ TEXT("intAAnimatedCameraexecPlayCameraAnim"), static_cast<Native>(&AAnimatedCamera::execPlayCameraAnim) },
			{ TEXT("intAAnimatedCameraexecApplyCameraModifiersNative"), static_cast<Native>(&AAnimatedCamera::execApplyCameraModifiersNative) },
		};

		for (const auto& Entry : Entries)
		{
			if (appStrcmp(Name, Entry.Name) == 0)
			{
				return &Entry.Function;
			}
		}
		return nullptr;
	}
}

void InitializeRetailAnimatedCameraRegistrant(INT& Lookup)
{
	AAnimatedCamera::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindAnimatedCameraNative);
}

UBOOL AAnimatedCamera::PlayCameraAnim(UCameraAnim* Anim, FLOAT Rate, FLOAT Scale, FLOAT BlendInTime,
	FLOAT BlendOutTime, UBOOL bLoop, UBOOL bRandomStartTime, FLOAT Duration)
{
	if (!FreeAnims.Num())
	{
		return FALSE;
	}

	UCameraAnimInst* Inst = FreeAnims.Pop();
	if (!Inst)
	{
		return FALSE;
	}

	ActiveAnims.AddItem(Inst);
	Inst->Play(Anim, AnimCameraActor, Rate, Scale, BlendInTime, BlendOutTime, bLoop, bRandomStartTime, Duration);
	return TRUE;
}

void AAnimatedCamera::StopCameraAnim(UCameraAnim* Anim, UBOOL bImmediate)
{
	for (INT Index = 0; Index < ActiveAnims.Num(); ++Index)
	{
		UCameraAnimInst* Inst = ActiveAnims(Index);
		if (Inst->CamAnim == Anim)
		{
			Inst->Stop(bImmediate);
		}
	}
}

void AAnimatedCamera::ModifyPostProcessSettings(FPostProcessSettings& Settings) const
{
	if (ActiveAnims.Num())
	{
		const FPostProcessSettings& Accumulated = AccumulatorCameraActor->CamOverridePostProcess;
		if (const ACameraActor* Defaults = DefaultCameraActor())
		{
			VisitAnimatedPostProcessFields([&](auto Field)
			{
				Settings.*Field += Accumulated.*Field - Defaults->CamOverridePostProcess.*Field;
			});
		}
	}
}

void AAnimatedCamera::ApplyCameraModifiersNative(FLOAT DeltaTime, FTPOV& POV)
{
	ResetAnimatedCamera(AccumulatorCameraActor);
	for (INT Index = 0; Index < ActiveAnims.Num(); ++Index)
	{
		UCameraAnimInst* Inst = ActiveAnims(Index);
		ResetAnimatedCamera(AnimCameraActor);
		Inst->AdvanceAnim(DeltaTime, FALSE);

		const FLOAT Weight = Inst->CurrentBlendWeight;
		AccumulateCameraSettings(AnimCameraActor, AccumulatorCameraActor, Weight);
		AccumulatorCameraActor->Location += AnimCameraActor->Location * Weight;
		AccumulatorCameraActor->Rotation.Pitch += static_cast<INT>(static_cast<FLOAT>(AnimCameraActor->Rotation.Pitch) * Weight);
		AccumulatorCameraActor->Rotation.Yaw += static_cast<INT>(static_cast<FLOAT>(AnimCameraActor->Rotation.Yaw) * Weight);
		AccumulatorCameraActor->Rotation.Roll += static_cast<INT>(static_cast<FLOAT>(AnimCameraActor->Rotation.Roll) * Weight);

		if (Inst->bFinished)
		{
			ActiveAnims.RemoveItem(Inst);
			FreeAnims.AddItem(Inst);
		}
	}

	const FRotationMatrix CameraToWorld(POV.Rotation);
	POV.Location += CameraToWorld.TransformNormal(AccumulatorCameraActor->Location);
	POV.Rotation += AccumulatorCameraActor->Rotation;
	POV.FOV += AccumulatorCameraActor->FOVAngle - DefaultCameraActor()->FOVAngle;
	ClearCameraPose(*AnimCameraActor);
}

void AAnimatedCamera::execApplyCameraModifiersNative(FFrame& Stack, RESULT_DECL)
{
	P_GET_FLOAT(DeltaTime);
	P_GET_STRUCT_REF(FTPOV, POV);
	P_FINISH;
	ApplyCameraModifiersNative(DeltaTime, POV);
}

void AAnimatedCamera::execPlayCameraAnim(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(UCameraAnim, Anim);
	P_GET_FLOAT_OPTX(Rate, 1.f);
	P_GET_FLOAT_OPTX(Scale, 1.f);
	P_GET_FLOAT_OPTX(BlendInTime, 0.f);
	P_GET_FLOAT_OPTX(BlendOutTime, 0.f);
	P_GET_UBOOL_OPTX(bLoop, FALSE);
	P_GET_UBOOL_OPTX(bRandomStartTime, FALSE);
	P_GET_FLOAT_OPTX(Duration, 0.f);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = PlayCameraAnim(Anim, Rate, Scale, BlendInTime, BlendOutTime, bLoop, bRandomStartTime, Duration);
}

void AAnimatedCamera::execStopCameraAnim(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(UCameraAnim, Anim);
	P_GET_UBOOL_OPTX(bImmediate, FALSE);
	P_FINISH;
	StopCameraAnim(Anim, bImmediate);
}

#endif
