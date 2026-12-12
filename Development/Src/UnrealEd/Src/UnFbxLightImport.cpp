#include "UnrealEd.h"

#if WITH_FBX

#include "UnFbxMatineeImport.h"
#include "UnFbxSourceData.h"

namespace UnFbx
{
void ImportMatineeLight(const ufbx_light& Light, const ufbx_node& Node, ULightComponent& Component)
{
	UPointLightComponent* Point = Cast<UPointLightComponent>(&Component);
	USpotLightComponent* Spot = Cast<USpotLightComponent>(&Component);
	switch (Light.type)
	{
	case UFBX_LIGHT_POINT:
		if (!Point || Spot)
		{
			warnf(NAME_Error, TEXT("FBX Light type 'Point' does not match Unreal light component"));
			return;
		}
		break;
	case UFBX_LIGHT_SPOT:
		if (!Spot)
		{
			warnf(NAME_Error, TEXT("FBX Light type 'Spot' does not match Unreal light component"));
			return;
		}
		break;
	case UFBX_LIGHT_DIRECTIONAL:
		if (!Component.IsA(UDirectionalLightComponent::StaticClass()))
		{
			warnf(NAME_Error, TEXT("FBX Light type 'Directional' does not match Unreal light component"));
			return;
		}
		break;
	default:
		return;
	}

	Component.Modify();
	Component.LightColor = FColor(BYTE(255.0 * Light.color.x), BYTE(255.0 * Light.color.y), BYTE(255.0 * Light.color.z));
	Component.Brightness = (FLOAT)Light.intensity;
	Component.CastShadows = Light.cast_shadows;
	if (Spot)
	{
		Spot->InnerConeAngle = (FLOAT)Light.inner_angle;
		Spot->OuterConeAngle = (FLOAT)Light.outer_angle;
	}
	if (Point)
	{
		const ufbx_prop* Radius = ufbx_find_prop(&Node.props, "UE_Radius");
		const ufbx_prop* Falloff = ufbx_find_prop(&Node.props, "UE_FalloffExponent");
		Point->Radius = Radius ? (FLOAT)Radius->value_real : Light.decay == UFBX_LIGHT_DECAY_NONE ?
			FLT_MAX : (FLOAT)ufbx_find_real(&Light.props, "DecayStart", 0.0);
		if (Falloff)
		{
			Point->FalloffExponent = (FLOAT)Falloff->value_real;
		}
	}
	Component.BeginDeferredReattach();
}
}

#endif
