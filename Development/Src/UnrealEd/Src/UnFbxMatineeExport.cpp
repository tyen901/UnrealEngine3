#include "Engine.h"
#if WITH_FBX
#include "UnFbxExporter.h"
#include "UnFbxExportMaterial.h"
#include "UnFbxSceneDocument.h"

namespace UnFbx
{
static DWORD CurveFlags(BYTE Mode)
{
	switch (Mode)
	{
	case CIM_Linear: return UFBXW_KEYFRAME_LINEAR;
	case CIM_CurveAuto: return UFBXW_KEYFRAME_INTERPOLATION_CUBIC | UFBXW_KEYFRAME_TANGENT_AUTO_LEGACY;
	case CIM_CurveAutoClamped: return UFBXW_KEYFRAME_INTERPOLATION_CUBIC | UFBXW_KEYFRAME_TANGENT_AUTO_LEGACY_CLAMPED;
	case CIM_CurveUser: return UFBXW_KEYFRAME_CUBIC_USER_UNIFIED;
	case CIM_CurveBreak: return UFBXW_KEYFRAME_CUBIC_USER_BROKEN;
	default: return UFBXW_KEYFRAME_CONSTANT;
	}
}

static FLOAT DistinctTime(FLOAT Time, const TArray<FChannelKey>& Keys)
{
	return Keys.Num() && Time < Keys.Last().Time + 0.000001f ? Keys.Last().Time + 0.01f : Time;
}

void CFbxExporter::ExportTrackMove(ufbxw_node Node, UInterpTrackInstMove& Instance, UInterpTrackMove& Track, FLOAT Length)
{
	ufbxw_scene* Scene = Document->Scene;
	const ufbxw_anim_layer Layer = ufbxw_get_default_anim_layer(Scene);
	const bool Split = Track.SubTracks.Num() != 0;
	if (Split && Track.SubTracks.Num() != 6) { bFailed = TRUE; return; }
	ufbxw_anim_prop Properties[2] = {};
	for (INT Channel = 0; Channel < 6; ++Channel)
	{
		const INT Axis = Channel % 3;
		const bool Position = Channel < 3;
		const FLOAT Sign = (Axis == 1 || (!Position && Axis == 2)) ? -1.f : 1.f;
		const FInterpCurveVector& Combined = Position ? Track.PosTrack : Track.EulerTrack;
		const UInterpTrackMoveAxis* AxisTrack = Split ? Cast<UInterpTrackMoveAxis>(Track.SubTracks(Channel)) : NULL;
		if (Split && !AxisTrack) { bFailed = TRUE; return; }
		const INT Authored = Split ? AxisTrack->FloatTrack.Points.Num() : Combined.Points.Num();
		const INT Count = bBakeKeys ? (INT)(Length * 30.f) + Authored : Authored;
		if (!Count) continue;
		ufbxw_anim_prop& Property = Properties[Channel / 3];
		if (!Property.id) Property = Position ? ufbxw_node_animate_translation(Scene, Node, Layer) :
			ufbxw_node_animate_rotation(Scene, Node, Layer);
		TArray<FChannelKey> Keys;
		Keys.Reserve(Count);
		for (INT I = 0; I < Count; ++I)
		{
			FChannelKey Key = {};
			if (bBakeKeys)
			{
				Key.Time = FLOAT(I) * Length / Count;
				Key.Flags = UFBXW_KEYFRAME_CONSTANT;
			}
			else if (Split)
			{
				const FInterpCurvePoint<FLOAT>& P = AxisTrack->FloatTrack.Points(I);
				Key.Time = P.InVal; Key.In = P.ArriveTangent; Key.Out = P.LeaveTangent; Key.Flags = CurveFlags(P.InterpMode);
			}
			else
			{
				const FInterpCurvePoint<FVector>& P = Combined.Points(I);
				Key.Time = P.InVal; Key.In = P.ArriveTangent[Axis]; Key.Out = P.LeaveTangent[Axis]; Key.Flags = CurveFlags(P.InterpMode);
			}
			Key.Time = DistinctTime(Key.Time, Keys);
			FVector LocalPos, WorldPos;
			FRotator LocalRot, WorldRot;
			if (Split || bBakeKeys) Track.GetKeyTransformAtTime(&Instance, Key.Time, LocalPos, LocalRot);
			else
			{
				if (!Track.PosTrack.Points.IsValidIndex(I) || !Track.EulerTrack.Points.IsValidIndex(I)) { bFailed = TRUE; return; }
				LocalPos = Track.PosTrack.Points(I).OutVal;
				LocalRot = FRotator(FQuat::MakeFromEuler(Track.EulerTrack.Points(I).OutVal));
			}
			Track.ComputeWorldSpaceKeyTransform(&Instance, LocalPos, LocalRot, WorldPos, WorldRot);
			Key.Value = (Position ? WorldPos : WorldRot.Euler())[Axis] * Sign;
			Keys.AddItem(Key);
		}
		AddChannel(*Document, ufbxw_anim_get_curve(Scene, Property, Axis), Keys, true, Split);
	}
}

void CFbxExporter::ExportTrackFloat(const FPlacement& Nodes, UInterpTrackFloatProp& Track)
{
	if (!Track.FloatTrack.Points.Num()) return;
	const FString Name = Track.PropertyName.GetNameString();
	const bool Fov = Name == TEXT("FOVAngle") && Nodes.Camera.id;
	const char* Property = NULL;
	if (Fov) Property = "FocalLength";
	else if (Name == TEXT("Brightness")) Property = "UE_Intensity";
	else if (Name == TEXT("FalloffExponent")) Property = "UE_FalloffExponent";
	else if (Name == TEXT("Radius")) Property = "UE_Radius";
	else if (Name == TEXT("AspectRatio")) Property = "UE_AspectRatio";
	else if (Name == TEXT("DOF_FocusDistance")) Property = "UE_DOF_FocusDistance";
	else if (Name == TEXT("DOF_FocusInnerRadius")) Property = "UE_DOF_FocusInnerRadius";
	else if (Name == TEXT("DOF_BlurKernelSize")) Property = "UE_DOF_BlurKernelSize";
	else if (Name == TEXT("MotionBlur_Amount")) Property = "UE_MotionBlur_Amount";
	if (!Property) return;
	ufbxw_scene* Scene = Document->Scene;
	const ufbxw_id Owner = Fov ? Nodes.Camera.id : Nodes.Actor.id;
	if (ufbxw_get_prop_data_type(Scene, Owner, Property) == UFBXW_PROP_DATA_NONE) return;
	const ufbxw_anim_prop Anim = ufbxw_animate_prop(Scene, Owner, Property, ufbxw_get_default_anim_layer(Scene));
	ufbxw_anim_set_default_value(Scene, Anim, 0, Track.FloatTrack.Points(0).OutVal);
	const double Aperture = Fov ? ufbxw_get_real(Scene, Owner, "FilmWidth") : 0;
	TArray<FChannelKey> Keys;
	for (INT I = 0; I < Track.FloatTrack.Points.Num(); ++I)
	{
		const FInterpCurvePoint<FLOAT>& P = Track.FloatTrack.Points(I);
		const FChannelKey Key = { DistinctTime(P.InVal, Keys), Fov ? (FLOAT)CameraFocalLength(Aperture,P.OutVal) : P.OutVal,
			P.ArriveTangent, P.LeaveTangent, CurveFlags(P.InterpMode) };
		Keys.AddItem(Key);
	}
	AddChannel(*Document, ufbxw_anim_get_curve(Scene, Anim, 0), Keys, false, false);
}

void CFbxExporter::ExportMatinee(USeqAct_Interp* Matinee)
{
	if (!Document || !Matinee) return;
	const bool Init = !Matinee->InterpData;
	if (Init) Matinee->InitInterp();
	for (INT I = 0; I < Matinee->GroupInst.Num(); ++I)
	{
		UInterpGroupInst* Group = Matinee->GroupInst(I);
		AActor* Actor = Group->GetGroupActor();
		if (!Group->Group || !Actor) continue;
		if (ACameraActor* Camera = Cast<ACameraActor>(Actor)) ExportCamera(Camera, Matinee);
		else if (ALight* Light = Cast<ALight>(Actor)) ExportLight(Light, Matinee);
		const FPlacement& Nodes = ExportActor(*Actor, Matinee);
		const INT Count = Min(Group->TrackInst.Num(), Group->Group->InterpTracks.Num());
		for (INT J = 0; J < Count; ++J)
		{
			UInterpTrack* Track = Group->Group->InterpTracks(J);
			if (UInterpTrackInstMove* Instance = Cast<UInterpTrackInstMove>(Group->TrackInst(J)))
			{
				if (UInterpTrackMove* Move = Cast<UInterpTrackMove>(Track))
					ExportTrackMove(Nodes.Actor, *Instance, *Move, Matinee->InterpData->InterpLength);
			}
			else if (Cast<UInterpTrackInstFloatProp>(Group->TrackInst(J)))
			{
				if (UInterpTrackFloatProp* Float = Cast<UInterpTrackFloatProp>(Track)) ExportTrackFloat(Nodes, *Float);
			}
		}
	}
	if (Init) Matinee->TermInterp();
}
}
#endif
