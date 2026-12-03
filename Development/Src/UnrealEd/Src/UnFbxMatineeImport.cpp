/*
* Copyright 2010 Autodesk, Inc.  All Rights Reserved.
*
* Permission to use, copy, modify, and distribute this software in object
* code form for any purpose and without fee is hereby granted, provided
* that the above copyright notice appears in all copies and that both
* that copyright notice and the limited warranty and restricted rights
* notice below appear in all supporting documentation.
*
* AUTODESK PROVIDES THIS PROGRAM "AS IS" AND WITH ALL FAULTS.
* AUTODESK SPECIFICALLY DISCLAIMS ANY AND ALL WARRANTIES, WHETHER EXPRESS
* OR IMPLIED, INCLUDING WITHOUT LIMITATION THE IMPLIED WARRANTY
* OF MERCHANTABILITY OR FITNESS FOR A PARTICULAR USE OR NON-INFRINGEMENT
* OF THIRD PARTY RIGHTS.  AUTODESK DOES NOT WARRANT THAT THE OPERATION
* OF THE PROGRAM WILL BE UNINTERRUPTED OR ERROR FREE.
*
* In no event shall Autodesk, Inc. be liable for any direct, indirect,
* incidental, special, exemplary, or consequential damages (including,
* but not limited to, procurement of substitute goods or services;
* loss of use, data, or profits; or business interruption) however caused
* and on any theory of liability, whether in contract, strict liability,
* or tort (including negligence or otherwise) arising in any way out
* of such code.
*
* This software is provided to the U.S. Government with the same rights
* and restrictions as described herein.
*/

#include "UnrealEd.h"

#if WITH_FBX

#include "EngineInterpolationClasses.h"
#include "EngineSequenceClassesProfile.h"
#include "UnLinkedObjDrawUtils.h"
#include "UnFbxMatineeImport.h"
#include "UnFbxSourceData.h"

namespace UnFbx
{
namespace
{
const INT TransformChannelCount = 6;

struct FCurveSpan
{
	DOUBLE First;
	DOUBLE Last;
	UBOOL bAnimated;

	FCurveSpan() : First(0.0), Last(0.0), bAnimated(FALSE) {}

	void Include(const ufbx_anim_curve* Curve)
	{
		if (Curve && Curve->keyframes.count > 1)
		{
			First = bAnimated ? Min(First, Curve->min_time) : Curve->min_time;
			Last = bAnimated ? Max(Last, Curve->max_time) : Curve->max_time;
			bAnimated = TRUE;
		}
	}
};

const ufbx_anim_curve* FindCurve(const ufbx_anim_layer& Layer, const ufbx_element& Element, const char* Property, INT Axis)
{
	const ufbx_anim_prop* Animated = ufbx_find_anim_prop(&Layer, &Element, Property);
	return Animated ? Animated->anim_value->curves[Axis] : NULL;
}

FCurveSpan FindPropertySpan(const ufbx_anim_stack& Stack, const ufbx_element& Element, const char* Property)
{
	FCurveSpan Span;
	for (size_t Layer = 0; Layer < Stack.layers.count; ++Layer)
	{
		Span.Include(FindCurve(*Stack.layers.data[Layer], Element, Property, 0));
	}
	return Span;
}

template<typename Callback>
void ForEachFrame(const FCurveSpan& Span, DOUBLE Rate, Callback Visit)
{
	Visit(Span.First);
	for (DOUBLE Frame = floor(Span.First * Rate) + 1.0; Frame / Rate < Span.Last; Frame += 1.0)
	{
		const DOUBLE Time = Frame / Rate;
		if (Time > Span.First && (FLOAT)Time < (FLOAT)Span.Last)
		{
			Visit(Time);
		}
	}
	if ((FLOAT)Span.Last > (FLOAT)Span.First)
	{
		Visit(Span.Last);
	}
}

EInterpCurveMode KeyMode(const ufbx_keyframe& Key)
{
	switch (Key.interpolation)
	{
	case UFBX_INTERPOLATION_CUBIC: return Key.tangent_is_broken ? CIM_CurveBreak : CIM_CurveUser;
	case UFBX_INTERPOLATION_LINEAR: return CIM_Linear;
	default: return CIM_Constant;
	}
}

FLOAT Slope(const ufbx_tangent& Tangent)
{
	return Tangent.dx != 0.f ? Tangent.dy / Tangent.dx : 0.f;
}

struct FScalarKey
{
	FLOAT Value;
	FLOAT Arrive;
	FLOAT Leave;
	EInterpCurveMode Mode;
};

FScalarKey ReadKey(const ufbx_anim_curve& Curve, size_t Index)
{
	const ufbx_keyframe& Source = Curve.keyframes.data[Index];
	FScalarKey Key = { (FLOAT)Source.value, 0.f, 0.f, KeyMode(Source) };
	if (Source.interpolation == UFBX_INTERPOLATION_CUBIC)
	{
		Key.Arrive = Slope(Source.left);
		Key.Leave = Slope(Source.right);
	}
	return Key;
}

const ufbx_node* FindAttributeNode(const ufbx_node& Node, ufbx_element_type Type)
{
	if (Node.attrib_type == Type) return &Node;
	for (size_t Child = 0; Child < Node.children.count; ++Child)
	{
		const ufbx_node* Candidate = Node.children.data[Child];
		if (Candidate->attrib_type == Type) return Candidate;
	}
	return NULL;
}

AActor* FindMatineeActor(USeqAct_Interp& Sequence, const FString& Name)
{
	if (Sequence.InterpData)
	{
		if (UInterpGroupInst* Existing = Sequence.FindFirstGroupInstByName(Name))
		{
			if (AActor* Actor = Existing->GetGroupActor())
			{
				return Actor;
			}
		}
	}
	return FindObject<AActor>(ANY_PACKAGE, *Name);
}

UInterpGroupInst* CreateMatineeGroup(USeqAct_Interp* MatineeSequence, AActor* Actor, FString GroupName)
{
	// There are no groups for this actor: create the Matinee group data structure.
	UInterpGroup* MatineeGroupData = ConstructObject<UInterpGroup>( UInterpGroup::StaticClass(), MatineeSequence->InterpData, NAME_None, RF_Transactional );
	MatineeGroupData->GroupName = FName( *GroupName );
	MatineeSequence->InterpData->InterpGroups.AddItem(MatineeGroupData);

	// Instantiate the Matinee group data structure.
	UInterpGroupInst* MatineeGroup = ConstructObject<UInterpGroupInst>( UInterpGroupInst::StaticClass(), MatineeSequence, NAME_None, RF_Transactional );
	MatineeSequence->GroupInst.AddItem(MatineeGroup);
	MatineeGroup->InitGroupInst(MatineeGroupData, Actor);
	MatineeGroup->SaveGroupActorState();
	MatineeSequence->UpdateConnectorsFromData();

	// Retrieve the Kismet connector for the new group.
	INT ConnectorIndex = MatineeSequence->FindConnectorIndex(MatineeGroupData->GroupName.ToString(), LOC_VARIABLE);
	FIntPoint ConnectorPos = MatineeSequence->GetConnectionLocation(LOC_VARIABLE, ConnectorIndex);

	// Look for this actor in the Kismet object variables
	USequence* Sequence = MatineeSequence->ParentSequence;
	INT ObjectCount = Sequence->SequenceObjects.Num();
	USeqVar_Object* KismetVariable = NULL;
	for (INT ObjectIndex = 0; ObjectIndex < ObjectCount; ++ObjectIndex)
	{
		USeqVar_Object* Variable = Cast<USeqVar_Object>(Sequence->SequenceObjects(ObjectIndex));
		if (Variable != NULL && Variable->ObjValue == Actor)
		{
			KismetVariable = Variable;
			break;
		}
	}

	if (KismetVariable == NULL)
	{
		// Create the object variable in Kismet.
		KismetVariable = ConstructObject<USeqVar_Object>( USeqVar_Object::StaticClass(), Sequence, NAME_None, RF_Transactional );
		KismetVariable->ObjValue = Actor;
		KismetVariable->ObjPosX = MatineeSequence->ObjPosX + ConnectorIndex * LO_MIN_SHAPE_SIZE * 3 / 2; // ConnectorPos.X is not yet valid. It becomes valid only at the first render.
		KismetVariable->ObjPosY = ConnectorPos.Y + LO_MIN_SHAPE_SIZE * 2;
		Sequence->AddSequenceObject(KismetVariable);
		KismetVariable->OnCreated();
	}

	// Connect this new object variable with the Matinee group data connector.
	FSeqVarLink& VariableConnector = MatineeSequence->VariableLinks(ConnectorIndex);
	VariableConnector.LinkedVariables.AddItem(KismetVariable);
	KismetVariable->OnConnect(MatineeSequence, ConnectorIndex);

	// Dirty the Kismet sequence
	Sequence->Modify();

	return MatineeGroup;
}


UInterpTrackMove& ResetMovementTrack(UInterpGroupInst& Group)
{
	UInterpTrackMove* Track = NULL;
	for (INT Index = 0; Index < Group.Group->InterpTracks.Num() && !Track; ++Index)
	{
		Track = Cast<UInterpTrackMove>(Group.Group->InterpTracks(Index));
	}
	if (!Track)
	{
		Track = ConstructObject<UInterpTrackMove>(UInterpTrackMove::StaticClass(), Group.Group, NAME_None, RF_Transactional);
		UInterpTrackInstMove* Instance = ConstructObject<UInterpTrackInstMove>(UInterpTrackInstMove::StaticClass(), &Group, NAME_None, RF_Transactional);
		Group.Group->InterpTracks.AddItem(Track);
		Group.TrackInst.AddItem(Instance);
		Instance->InitTrackInst(Track);
	}
	Track->Modify();
	Track->PosTrack.Reset();
	Track->EulerTrack.Reset();
	Track->LookupTrack.Points.Reset();
	for (INT Axis = 0; Axis < Track->SubTracks.Num(); ++Axis)
	{
		UInterpTrackMoveAxis& Sub = *CastChecked<UInterpTrackMoveAxis>(Track->SubTracks(Axis));
		Sub.Modify();
		Sub.FloatTrack.Reset();
		Sub.LookupTrack.Points.Reset();
	}
	return *Track;
}

UInterpTrackFloatProp& ResetPropertyTrack(UInterpGroupInst& Group, const TCHAR* Name)
{
	for (INT Index = 0; Index < Group.Group->InterpTracks.Num(); ++Index)
	{
		UInterpTrackFloatProp* Track = Cast<UInterpTrackFloatProp>(Group.Group->InterpTracks(Index));
		if (Track && Track->PropertyName == Name)
		{
			Track->Modify();
			Track->FloatTrack.Reset();
			return *Track;
		}
	}

	UInterpTrackFloatProp* Track = ConstructObject<UInterpTrackFloatProp>(UInterpTrackFloatProp::StaticClass(), Group.Group, NAME_None, RF_Transactional);
	UInterpTrackInstFloatProp* Instance = ConstructObject<UInterpTrackInstFloatProp>(UInterpTrackInstFloatProp::StaticClass(), &Group, NAME_None, RF_Transactional);
	Group.Group->InterpTracks.AddItem(Track);
	Group.TrackInst.AddItem(Instance);
	Track->PropertyName = Name;
	Track->TrackTitle = Name;
	Instance->InitTrackInst(Track);
	return *Track;
}

FLOAT CameraFov(const ufbx_camera& Camera, DOUBLE FocalLength)
{
	const DOUBLE ApertureInches = Camera.aperture_mode == UFBX_APERTURE_MODE_VERTICAL ?
		Camera.film_size_inch.y : Camera.film_size_inch.x * Camera.squeeze_ratio;
	const DOUBLE Radians = 2.0 * atan2(ApertureInches * 25.4, 2.0 * FocalLength);
	return (FLOAT)(Radians * (180.0 / PI));
}

void ImportAnimatedProperty(const ufbx_anim_stack& Stack, DOUBLE Rate, UInterpGroupInst& Group,
	const TCHAR* TrackName, const ufbx_element& Element, const char* Property, const ufbx_camera* Lens = NULL)
{
	const FCurveSpan Span = FindPropertySpan(Stack, Element, Property);
	if (!Span.bAnimated) return;

	FInterpCurveFloat& Curve = ResetPropertyTrack(Group, TrackName).FloatTrack;
	if (Stack.layers.count == 1)
	{
		const ufbx_anim_curve& Source = *FindCurve(*Stack.layers.data[0], Element, Property, 0);
		for (size_t Index = 0; Index < Source.keyframes.count; ++Index)
		{
			const ufbx_keyframe& SourceKey = Source.keyframes.data[Index];
			const FScalarKey Key = ReadKey(Source, Index);
			FInterpCurvePoint<FLOAT> Point;
			Point.InVal = (FLOAT)SourceKey.time;
			Point.OutVal = Lens ? CameraFov(*Lens, Key.Value) : Key.Value;
			Point.ArriveTangent = Index > 0 ? Key.Arrive * (FLOAT)(SourceKey.time - Source.keyframes.data[Index - 1].time) : 0.f;
			Point.LeaveTangent = Index + 1 < Source.keyframes.count ? Key.Leave * (FLOAT)(Source.keyframes.data[Index + 1].time - SourceKey.time) : 0.f;
			Point.InterpMode = Key.Mode;
			Curve.Points.AddItem(Point);
		}
	}
	else
	{
		ForEachFrame(Span, Rate, [&](DOUBLE Time)
		{
			const FLOAT Value = (FLOAT)ufbx_evaluate_prop(Stack.anim, &Element, Property, Time).value_real;
			Curve.Points.AddItem(FInterpCurvePoint<FLOAT>((FLOAT)Time, Lens ? CameraFov(*Lens, Value) : Value, 0.f, 0.f, CIM_Linear));
		});
	}
}

void ImportCamera(const ufbx_anim_stack& Stack, DOUBLE Rate, const ufbx_node& ActorNode,
	const ufbx_camera& Camera, ACameraActor& Actor, UInterpGroupInst& Group)
{
	Actor.Modify();
	Actor.AspectRatio = (FLOAT)ufbx_find_real(&Camera.props, "FilmAspectRatio", Camera.aspect_ratio);
	Actor.FOVAngle = CameraFov(Camera, Camera.focal_length_mm);
	ImportAnimatedProperty(Stack, Rate, Group, TEXT("AspectRatio"), ActorNode.element, "UE_AspectRatio");
	ImportAnimatedProperty(Stack, Rate, Group, TEXT("FOVAngle"), Camera.element, "FocalLength", &Camera);
	if (ufbx_find_int(&Camera.props, "UseDepthOfField", 0))
	{
		if (FindPropertySpan(Stack, ActorNode.element, "UE_DOF_FocusDistance").bAnimated)
		{
			Actor.CamOverridePostProcess.DOF_FocusDistance = (FLOAT)ufbx_find_real(&Camera.props, "FocusDistance", 0.0);
			ImportAnimatedProperty(Stack, Rate, Group, TEXT("CamOverridePostProcess.DOF_FocusDistance"), ActorNode.element, "UE_DOF_FocusDistance");
		}
	}
	else if (ufbx_find_int(&Camera.props, "UseMotionBlur", 0))
	{
		if (FindPropertySpan(Stack, ActorNode.element, "UE_MotionBlur_Amount").bAnimated)
		{
			Actor.CamOverridePostProcess.MotionBlur_Amount = (FLOAT)ufbx_find_real(&Camera.props, "Motion Blur Intensity", 0.0);
			ImportAnimatedProperty(Stack, Rate, Group, TEXT("CamOverridePostProcess.MotionBlur_Amount"), ActorNode.element, "UE_MotionBlur_Amount");
		}
	}
}

UBOOL IsAlignedCurve(const ufbx_anim_curve& A, const ufbx_anim_curve& B)
{
	if (A.keyframes.count != B.keyframes.count) return FALSE;
	for (size_t Index = 0; Index < A.keyframes.count; ++Index)
	{
		if (A.keyframes.data[Index].time != B.keyframes.data[Index].time ||
			A.keyframes.data[Index].interpolation != B.keyframes.data[Index].interpolation)
		{
			return FALSE;
		}
	}
	return TRUE;
}

UBOOL HasPivotTransform(const ufbx_node& Node)
{
	const char* const Properties[] = {
		UFBX_RotationOffset, UFBX_RotationPivot, UFBX_ScalingOffset, UFBX_ScalingPivot,
		UFBX_PreRotation, UFBX_PostRotation
	};
	for (INT Index = 0; Index < ARRAY_COUNT(Properties); ++Index)
	{
		const ufbx_vec3 V = ufbx_find_vec3(&Node.props, Properties[Index], ufbx_zero_vec3);
		if (V.x != 0.0 || V.y != 0.0 || V.z != 0.0) return TRUE;
	}
	return Node.camera || Node.light || Node.rotation_order != UFBX_ROTATION_ORDER_XYZ;
}

ufbx_vec3 CameraRotation(ufbx_quat Rotation)
{
	const ufbx_matrix SwapXY = { 0,1,0, 1,0,0, 0,0,1, 0,0,0 };
	const ufbx_matrix CameraToWorld = { -1,0,0, 0,0,1, 0,1,0, 0,0,0 };
	ufbx_transform Transform = ufbx_identity_transform;
	Transform.rotation = Rotation;
	const ufbx_matrix Local = ufbx_transform_to_matrix(&Transform);
	const ufbx_matrix Camera = ufbx_matrix_mul(&Local, &CameraToWorld);
	const ufbx_matrix Reflected = ufbx_matrix_mul(&SwapXY, &Camera);
	const ufbx_matrix Converted = ufbx_matrix_mul(&Reflected, &SwapXY);
	return ufbx_quat_to_euler(ufbx_matrix_to_transform(&Converted).rotation, UFBX_ROTATION_ORDER_XYZ);
}

ufbx_anim* MakeAttributeAnimation(const ufbx_scene& Scene, const ufbx_anim_stack& Stack, const ufbx_node& Node)
{
	if (!Node.camera && !Node.light) return NULL;

	ufbx_prop_override_desc Override = {};
	Override.element_id = Node.element_id;
	Override.prop_name.data = UFBX_PostRotation;
	Override.prop_name.length = sizeof(UFBX_PostRotation) - 1;
	if (!Node.light || Node.light->type != UFBX_LIGHT_POINT)
	{
		if (ufbx_find_prop_element(&Node.element, "LookAtProperty", UFBX_ELEMENT_NODE)) return NULL;
		const ufbx_vec3 Post = ufbx_find_vec3(&Node.props, UFBX_PostRotation, ufbx_zero_vec3);
		const ufbx_vec3 Correction = { Node.light ? 90.0 : 0.0, Node.camera ? 90.0 : 0.0, 0.0 };
		const ufbx_quat Adjusted = ufbx_quat_mul(
			ufbx_euler_to_quat(Post, UFBX_ROTATION_ORDER_XYZ),
			ufbx_euler_to_quat(Correction, UFBX_ROTATION_ORDER_XYZ));
		const ufbx_vec3 Value = ufbx_quat_to_euler(Adjusted, UFBX_ROTATION_ORDER_XYZ);
		Override.value.x = Value.x;
		Override.value.y = Value.y;
		Override.value.z = Value.z;
	}

	TArray<uint32_t> Layers;
	for (size_t Layer = 0; Layer < Stack.layers.count; ++Layer)
	{
		Layers.AddItem(Stack.layers.data[Layer]->typed_id);
	}
	ufbx_anim_opts Options = {};
	Options.layer_ids.data = &Layers(0);
	Options.layer_ids.count = Layers.Num();
	Options.prop_overrides.data = &Override;
	Options.prop_overrides.count = 1;
	return ufbx_create_anim(&Scene, &Options, NULL);
}

void GetTransform(const ufbx_scene& Scene, const ufbx_node& Node, const ufbx_anim& Animation, DOUBLE Time,
	ufbx_vec3& Position, ufbx_vec3& Rotation)
{
	const ufbx_transform Local = ufbx_evaluate_transform(&Animation, &Node, Time);
	const ufbx_matrix Matrix = ufbx_transform_to_matrix(&Local);
	const ufbx_matrix Parent = ufbx_matrix_mul(&Scene.root_node->node_to_world, &Matrix);
	const ufbx_transform Transform = ufbx_matrix_to_transform(&Parent);
	Position = Transform.translation;
	Rotation = Node.camera ? CameraRotation(Transform.rotation) :
		ufbx_quat_to_euler(Transform.rotation, UFBX_ROTATION_ORDER_XYZ);
}

void AppendMovementKey(UInterpTrackMove& Track, FLOAT Time, EInterpCurveMode Mode, const FScalarKey (&Keys)[TransformChannelCount])
{
	FName LookupName(NAME_None);
	if (Track.SubTracks.Num() > 0)
	{
		check(Track.SubTracks.Num() == TransformChannelCount);
		for (INT Axis = 0; Axis < TransformChannelCount; ++Axis)
		{
			UInterpTrackMoveAxis& Sub = *CastChecked<UInterpTrackMoveAxis>(Track.SubTracks(Axis));
			Sub.FloatTrack.Points.AddItem(FInterpCurvePoint<FLOAT>(Time, Keys[Axis].Value,
				Keys[Axis].Arrive, Keys[Axis].Leave, Keys[Axis].Mode));
			Sub.LookupTrack.AddPoint(Time, LookupName);
		}
		return;
	}

	// Combined legacy position curves use a different basis from split movement axes.
	Track.PosTrack.Points.AddItem(FInterpCurvePoint<FVector>(Time,
		FVector(Keys[1].Value, -Keys[0].Value, Keys[2].Value),
		FVector(Keys[1].Arrive, -Keys[0].Arrive, Keys[2].Arrive),
		FVector(Keys[1].Leave, -Keys[0].Leave, Keys[2].Leave), Mode));
	Track.EulerTrack.Points.AddItem(FInterpCurvePoint<FVector>(Time,
		FVector(Keys[3].Value, Keys[4].Value, Keys[5].Value),
		FVector(Keys[3].Arrive, Keys[4].Arrive, Keys[5].Arrive),
		FVector(Keys[3].Leave, Keys[4].Leave, Keys[5].Leave), Mode));
	Track.LookupTrack.AddPoint(Time, LookupName);
}

FCurveSpan FindTransformSpan(const ufbx_anim_stack& Stack, const ufbx_node& Node)
{
	FCurveSpan Span;
	for (size_t Layer = 0; Layer < Stack.layers.count; ++Layer)
	{
		for (INT Axis = 0; Axis < 3; ++Axis)
		{
			Span.Include(FindCurve(*Stack.layers.data[Layer], Node.element, UFBX_Lcl_Translation, Axis));
			Span.Include(FindCurve(*Stack.layers.data[Layer], Node.element, UFBX_Lcl_Rotation, Axis));
		}
	}
	return Span;
}

FLOAT ImportMovement(const ufbx_scene& Scene, const ufbx_anim_stack& Stack, const ufbx_node& Node,
	const FCurveSpan& Span, UInterpGroupInst& Group)
{
	UInterpTrackMove& Track = ResetMovementTrack(Group);
	AActor& Actor = *Group.GetGroupActor();
	Actor.Modify();
	const bool bCamera = Node.camera != NULL;
	const bool bPivot = HasPivotTransform(Node);
	const bool bSceneAxis = Scene.metadata.root_rotation.x != 0.0 || Scene.metadata.root_rotation.y != 0.0 ||
		Scene.metadata.root_rotation.z != 0.0;
	ufbx_anim* AttributeAnimation = MakeAttributeAnimation(Scene, Stack, Node);
	const ufbx_anim& Animation = AttributeAnimation ? *AttributeAnimation : *Stack.anim;

	const ufbx_anim_curve* Channels[TransformChannelCount] = {};
	const ufbx_anim_curve* Timing = NULL;
	UBOOL bDirect = Stack.layers.count == 1 && !bPivot && !bSceneAxis;
	for (INT Axis = 0; bDirect && Axis < TransformChannelCount; ++Axis)
	{
		const ufbx_anim_curve* Curve = FindCurve(*Stack.layers.data[0], Node.element,
			Axis < 3 ? UFBX_Lcl_Translation : UFBX_Lcl_Rotation, Axis % 3);
		Channels[Axis] = Curve;
		if (Curve && Curve->keyframes.count > 1)
		{
			if (Timing && !IsAlignedCurve(*Timing, *Curve))
			{
				bDirect = FALSE;
			}
			Timing = Timing ? Timing : Curve;
		}
	}

	const ufbx_vec3 DefaultPos = ufbx_find_vec3(&Node.props, UFBX_Lcl_Translation, ufbx_zero_vec3);
	const ufbx_vec3 DefaultRot = ufbx_find_vec3(&Node.props, UFBX_Lcl_Rotation, ufbx_zero_vec3);
	if (bDirect && Timing)
	{
		Actor.SetLocation(FVector(-DefaultPos.y, -DefaultPos.x, DefaultPos.z));
		Actor.SetRotation(FRotator::MakeFromEuler(FVector(DefaultRot.x, -DefaultRot.y, -DefaultRot.z)));
		for (size_t Index = 0; Index < Timing->keyframes.count; ++Index)
		{
			FScalarKey Keys[TransformChannelCount] = {};
			const EInterpCurveMode Mode = KeyMode(Timing->keyframes.data[Index]);
			for (INT Axis = 0; Axis < TransformChannelCount; ++Axis)
			{
				const ufbx_anim_curve* Curve = Channels[Axis];
				const FLOAT Sign = (Axis == 1 || Axis == 4 || Axis == 5) ? -1.f : 1.f;
				if (Curve && Curve->keyframes.count > 1)
				{
					Keys[Axis] = ReadKey(*Curve, Index);
				}
				else
				{
					Keys[Axis].Mode = Mode;
					Keys[Axis].Value = Curve && Curve->keyframes.count == 1 ? (FLOAT)Curve->keyframes.data[0].value :
						(FLOAT)(Axis < 3 ? DefaultPos.v[Axis] : DefaultRot.v[Axis - 3]);
				}
				Keys[Axis].Value *= Sign;
				Keys[Axis].Arrive *= Sign;
				Keys[Axis].Leave *= Sign;
			}
			AppendMovementKey(Track, (FLOAT)Timing->keyframes.data[Index].time, Mode, Keys);
		}
	}
	else
	{
		ufbx_vec3 Position, Rotation;
		GetTransform(Scene, Node, Animation, Span.First, Position, Rotation);
		Actor.SetLocation(FVector(-Position.y, -Position.x, Position.z));
		Actor.SetRotation(FRotator::MakeFromEuler(FVector(Rotation.x,
			bCamera ? Rotation.y : -Rotation.y, bCamera ? Rotation.z : -Rotation.z)));

		FVector Previous(0.f, 0.f, 0.f);
		UBOOL bFirst = TRUE;
		ForEachFrame(Span, Scene.settings.frames_per_second, [&](DOUBLE Time)
		{
			GetTransform(Scene, Node, Animation, Time, Position, Rotation);
			FVector Euler(Rotation.x, bCamera ? Rotation.y : -Rotation.y, bCamera ? Rotation.z : -Rotation.z);
			if (!bFirst)
			{
				for (INT Axis = 0; Axis < 3; ++Axis)
				{
					while (Euler[Axis] - Previous[Axis] > 180.f) Euler[Axis] -= 360.f;
					while (Euler[Axis] - Previous[Axis] < -180.f) Euler[Axis] += 360.f;
				}
			}
			const FScalarKey Keys[TransformChannelCount] = {
				{ (FLOAT)Position.x, 0.f, 0.f, CIM_Linear }, { (FLOAT)-Position.y, 0.f, 0.f, CIM_Linear }, { (FLOAT)Position.z, 0.f, 0.f, CIM_Linear },
				{ Euler.X, 0.f, 0.f, CIM_Linear }, { Euler.Y, 0.f, 0.f, CIM_Linear }, { Euler.Z, 0.f, 0.f, CIM_Linear }
			};
			AppendMovementKey(Track, (FLOAT)Time, CIM_Linear, Keys);
			Previous = Euler;
			bFirst = FALSE;
		});
	}
	ufbx_free_anim(AttributeAnimation);
	return (FLOAT)Span.Last;
}
}

UBOOL HasUnknownMatineeCameras(const ufbx_scene& Scene, USeqAct_Interp& Sequence)
{
	for (size_t Index = 0; Index < Scene.root_node->children.count; ++Index)
	{
		const ufbx_node& Node = *Scene.root_node->children.data[Index];
		if (FindAttributeNode(Node, UFBX_ELEMENT_CAMERA))
		{
			const AActor* Actor = FindMatineeActor(Sequence, FString(UTF8_TO_TCHAR(Node.name.data)));
			if (!Actor || Actor->bDeleteMe) return TRUE;
		}
	}
	return FALSE;
}

void ImportMatineeSequence(const ufbx_scene& Scene, USeqAct_Interp& Sequence, UBOOL bCreateUnknownCameras)
{
	if (!Scene.anim_stacks.count || !Scene.anim_stacks.data[0]->layers.count) return;
	const ufbx_anim_stack& Stack = *Scene.anim_stacks.data[0];
	const UBOOL bInit = Sequence.InterpData == NULL;
	if (bInit) Sequence.InitInterp();

	FLOAT Length = -1.f;
	for (size_t Index = 0; Index < Scene.root_node->children.count; ++Index)
	{
		const ufbx_node& Node = *Scene.root_node->children.data[Index];
		const FString Name(UTF8_TO_TCHAR(Node.name.data));
		const ufbx_node* CameraNode = FindAttributeNode(Node, UFBX_ELEMENT_CAMERA);
		AActor* Actor = FindMatineeActor(Sequence, Name);
		if (!Actor || Actor->bDeleteMe)
		{
			if (!bCreateUnknownCameras || !CameraNode) continue;
			Actor = GWorld->SpawnActor(ACameraActor::StaticClass(), UTF8_TO_TCHAR(CameraNode->camera->name.data));
			if (!Actor) continue;
		}

		const FCurveSpan Span = FindTransformSpan(Stack, Node);
		ACameraActor* Camera = CameraNode ? Cast<ACameraActor>(Actor) : NULL;
		UInterpGroupInst* Group = Sequence.FindGroupInst(Actor);
		if (Span.bAnimated || Camera)
		{
			if (!Group) Group = CreateMatineeGroup(&Sequence, Actor, Name);
			if (Span.bAnimated) Length = Max(Length, ImportMovement(Scene, Stack, Node, Span, *Group));
			if (Camera) ImportCamera(Stack, Scene.settings.frames_per_second, Node, *CameraNode->camera, *Camera, *Group);
		}

		if (ALight* Light = Cast<ALight>(Actor))
		{
			const ufbx_node* LightNode = FindAttributeNode(Node, UFBX_ELEMENT_LIGHT);
			if (LightNode && Light->LightComponent)
			{
				ImportMatineeLight(*LightNode->light, Node, *Light->LightComponent);
			}
		}
		if (Group) Group->Modify();
	}
	Sequence.InterpData->InterpLength = Length < 0.f ? 5.f : Length;
	Sequence.Modify();
	if (bInit) Sequence.TermInterp();
}
}

#endif
