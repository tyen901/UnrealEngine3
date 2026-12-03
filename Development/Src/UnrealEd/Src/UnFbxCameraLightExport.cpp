#include "Engine.h"
#if WITH_FBX
#include "UnFbxExporter.h"
#include "UnFbxExportMaterial.h"
#include "UnFbxSceneDocument.h"

namespace UnFbx
{
void CFbxExporter::ExportLight(ALight* Actor, USeqAct_Interp* Matinee)
{
	if (!Document || !Actor || !Actor->LightComponent) return;
	FPlacement& Nodes = ExportActor(*Actor, Matinee);
	if (Nodes.Light.id) return;
	ufbxw_scene* Scene = Document->Scene;
	const ufbxw_light Light = Nodes.Light = ufbxw_create_light(Scene, Nodes.AttributeNode);
	ufbxw_set_name(Scene, Light.id, TCHAR_TO_UTF8(*GetActorNodeName(Actor, Matinee)));
	const ULightComponent& Base = *Actor->LightComponent;
	ufbxw_light_set_intensity(Scene, Light, Base.Brightness * 100.0);
	const ufbxw_vec3 Color = { Base.LightColor.R / 255.0, Base.LightColor.G / 255.0, Base.LightColor.B / 255.0 };
	ufbxw_light_set_color(Scene, Light, Color);
	AddUserNumber(Scene, Nodes.Actor, "UE_Intensity", Base.Brightness);
	if (UPointLightComponent* Point = Cast<UPointLightComponent>(Actor->LightComponent))
	{
		if (USpotLightComponent* Spot = Cast<USpotLightComponent>(Point))
		{
			ufbxw_light_set_type(Scene, Light, UFBXW_LIGHT_SPOT);
			ufbxw_light_set_inner_angle(Scene, Light, appIsNearlyZero(Spot->InnerConeAngle) ? 0.01 : Spot->InnerConeAngle);
			ufbxw_light_set_outer_angle(Scene, Light, Spot->OuterConeAngle);
		}
		ufbxw_set_bool(Scene, Light.id, "EnableFarAttenuation", true);
		ufbxw_set_real(Scene, Light.id, "FarAttenuationEnd", Point->Radius);
		AddUserNumber(Scene, Nodes.Actor, "UE_Radius", Point->Radius);
		AddUserNumber(Scene, Nodes.Actor, "UE_FalloffExponent", Point->FalloffExponent);
	}
	else if (Actor->LightComponent->IsA(UDirectionalLightComponent::StaticClass()))
		ufbxw_light_set_type(Scene, Light, UFBXW_LIGHT_DIRECTIONAL);
}

void CFbxExporter::ExportCamera(ACameraActor* Actor, USeqAct_Interp* Matinee)
{
	if (!Document || !Actor) return;
	FPlacement& Nodes = ExportActor(*Actor, Matinee);
	if (Nodes.Camera.id) return;
	ufbxw_scene* Scene = Document->Scene;
	const ufbxw_camera Camera = Nodes.Camera = ufbxw_create_camera(Scene, Nodes.AttributeNode);
	ufbxw_set_name(Scene, Camera.id, TCHAR_TO_UTF8(*GetActorNodeName(Actor, NULL)));
	SetPerspective(Scene, Camera, Actor->AspectRatio, Actor->FOVAngle);
	AddUserNumber(Scene, Nodes.Actor, "UE_AspectRatio", Actor->AspectRatio);

	const FPostProcessSettings& Post = Actor->CamOverridePostProcess;
	if (Post.bEnableDOF)
	{
		ufbxw_set_bool(Scene, Camera.id, "UseDepthOfField", true);
		if (Post.DOF_FocusType == FOCUS_Distance || Post.DOF_FocusType == FOCUS_Position)
		{
			ufbxw_set_int(Scene, Camera.id, "FocusSource", 1); // Specific distance
			ufbxw_set_real(Scene, Camera.id, "FocusDistance", Post.DOF_FocusType == FOCUS_Distance ?
				Post.DOF_FocusDistance : (Actor->Location - Post.DOF_FocusPosition).Size());
		}
		AddUserNumber(Scene, Nodes.Actor, "UE_DOF_FocusDistance", Post.DOF_FocusDistance);
		AddUserNumber(Scene, Nodes.Actor, "UE_DOF_FocusInnerRadius", Post.DOF_FocusInnerRadius);
		AddUserNumber(Scene, Nodes.Actor, "UE_DOF_BlurKernelSize", Post.DOF_BlurKernelSize);
	}
	else if (Post.bEnableMotionBlur)
	{
		ufbxw_set_bool(Scene, Camera.id, "UseMotionBlur", true);
		ufbxw_set_real(Scene, Camera.id, "Motion Blur Intensity", Post.MotionBlur_Amount);
		AddUserNumber(Scene, Nodes.Actor, "UE_MotionBlur_Amount", Post.MotionBlur_Amount);
	}
}
}
#endif
