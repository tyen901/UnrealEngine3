#pragma once
#include "UnFbxMeshDocument.h"

namespace UnFbx
{
inline void AddUserNumber(ufbxw_scene* Scene, ufbxw_node Node, const char* Name, double Value)
{
	ufbxw_add_real(Scene, Node.id, Name, UFBXW_PROP_TYPE_FLOAT, Value);
	ufbxw_override_prop_flags(Scene, Node.id, Name, UFBXW_PROP_FLAG_USER_DEFINED | UFBXW_PROP_FLAG_ANIMATABLE);
}

inline double CameraFocalLength(double FilmWidthInches, double FieldOfView)
{
	return (FilmWidthInches * 25.4 * 0.5) / tan(FieldOfView * 0.00872664625997164788462);
}

inline void SetPerspective(ufbxw_scene* Scene, ufbxw_camera Camera, double Aspect, double FieldOfView)
{
	const double FilmHeight = 0.612;
	ufbxw_set_int(Scene, Camera.id, "CameraProjectionType", 0);
	ufbxw_set_int(Scene, Camera.id, "AspectRatioMode", 1); // Fixed ratio
	ufbxw_set_real(Scene, Camera.id, "AspectWidth", Aspect);
	ufbxw_set_real(Scene, Camera.id, "AspectHeight", 1.0);
	ufbxw_set_real(Scene, Camera.id, "FilmAspectRatio", Aspect);
	ufbxw_set_real(Scene, Camera.id, "FilmHeight", FilmHeight);
	ufbxw_set_real(Scene, Camera.id, "FilmWidth", Aspect * FilmHeight);
	ufbxw_set_int(Scene, Camera.id, "ApertureMode", 3); // Focal length
	ufbxw_set_real(Scene, Camera.id, "FocalLength", CameraFocalLength(Aspect * FilmHeight, FieldOfView));
	ufbxw_set_real(Scene, Camera.id, "NearPlane", 10.0);
	ufbxw_set_real(Scene, Camera.id, "FarPlane", 100000.0);
}

inline ufbxw_ktime ToKeyTime(double Seconds)
{
	return (ufbxw_ktime)(Seconds * UFBXW_KTIME_SECOND + (Seconds < 0 ? -0.5 : 0.5));
}
struct FChannelKey
{
	float Time, Value, In, Out;
	uint32_t Flags;
};

template <typename Channel>
inline void AddChannel(FMeshDocument& Doc, ufbxw_anim_curve Curve, const Channel& Keys,
	bool MoveTrack, bool SplitAxis)
{
	if (!Keys.Num()) return;
	Doc.IncludeKeyRange(ToKeyTime(Keys(0).Time), ToKeyTime(Keys(Keys.Num()-1).Time));
	for (int I = 0; I < Keys.Num(); ++I)
	{
		const FChannelKey& Key = Keys(I);
		ufbxw_keyframe_real Out = {};
		Out.time = ToKeyTime(Key.Time);
		Out.value = Key.Value;
		Out.flags = Key.Flags;
		if (I)
		{
			const double Span = Key.Time - Keys(I-1).Time;
			Out.slope_left = (SplitAxis ? Keys(I-1).Out : Key.In) / Span;
		}
		float ThirdSpan = I+1 < Keys.Num() ? (Keys(I+1).Time-Key.Time)/3.0f : 0.333f;
		if (MoveTrack && fabs(ThirdSpan-Key.Time) < 0.0001) ThirdSpan = 0.00333f;
		Out.slope_right = (Key.Out / 3.0f) / ThirdSpan;
		ufbxw_anim_curve_add_keyframe_key(Doc.Scene, Curve, Out);
	}
}

}
