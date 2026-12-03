#pragma once
#include "UnFbxSceneDocument.h"

namespace UnFbx
{
struct FBoneKey
{
	ufbxw_vec3 Position, Rotation;
	uint32_t Flags;
};

class FBoneCurveWriter
{
	FMeshDocument& Document;
	ufbxw_scene* Scene;
	ufbxw_anim_prop Translation, Rotation;
	ufbxw_vec3 Previous, Offset;
	bool Started;
	static double Unwind(double Value, double Last, double& Bias)
	{
		const double Delta = Value + Bias - Last;
		if (Delta >= 180.0) Bias -= 360.0;
		else if (Delta <= -180.0) Bias += 360.0;
		return Value + Bias;
	}
public:
	FBoneCurveWriter(FMeshDocument& In, ufbxw_node Node) : Document(In), Scene(In.Scene), Started(false)
	{
		const ufbxw_anim_layer Layer = ufbxw_get_default_anim_layer(Scene);
		Translation = ufbxw_node_animate_translation(Scene, Node, Layer);
		Rotation = ufbxw_node_animate_rotation(Scene, Node, Layer);
		Offset = Previous = ufbxw_vec3();
	}
	void Add(ufbxw_ktime Time, FBoneKey Key)
	{
		if (Started)
		{
			Key.Rotation.x = Unwind(Key.Rotation.x, Previous.x, Offset.x);
			Key.Rotation.y = Unwind(Key.Rotation.y, Previous.y, Offset.y);
			Key.Rotation.z = Unwind(Key.Rotation.z, Previous.z, Offset.z);
		}
		Document.IncludeKeyRange(Time, Time);
		Previous = Key.Rotation;
		Started = true;
		ufbxw_anim_add_keyframe_vec3(Scene, Translation, Time, Key.Position, Key.Flags);
		ufbxw_anim_add_keyframe_vec3(Scene, Rotation, Time, Key.Rotation, Key.Flags);
	}
};
}
