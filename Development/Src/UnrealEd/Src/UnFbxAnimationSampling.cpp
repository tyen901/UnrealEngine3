#include "UnFbxAnimationSampling.h"
#include "UnFbxSourceTransform.h"
#include <cmath>
#include <limits.h>

namespace UnFbx
{
namespace
{
const int64_t AnimationTicksPerSecond = 46186158000LL;
const int DefaultAnimationRate = 30;

void IncludeValue(FSourceTimeSpan& Span, const ufbx_anim_value& Value)
{
	for (size_t Axis = 0; Axis < 3; ++Axis)
		if (Value.curves[Axis]) Span.Include(*Value.curves[Axis]);
}

bool IsBelow(const ufbx_node* Node, const ufbx_node& Root)
{
	while (Node && Node != &Root) Node = Node->parent;
	return Node != nullptr;
}
}

void FSourceTimeSpan::Include(const ufbx_anim_curve& Curve)
{
	if (!Curve.keyframes.count) return;
	if (!HasKeys || Curve.min_time < Start) Start = Curve.min_time;
	if (!HasKeys || Curve.max_time > Stop) Stop = Curve.max_time;
	HasKeys = true;
}

void FSourceTimeSpan::Intersect(const FSourceTimeSpan& Other)
{
	if (!Other.HasKeys) return;
	if (!HasKeys) { *this = Other; return; }
	if (Other.Start > Start) Start = Other.Start;
	if (Other.Stop < Stop) Stop = Other.Stop;
}

bool FSourceFrameClock::Set(const FSourceTimeSpan& Span, int Rate)
{
	if (Rate <= 0 || Span.Stop < Span.Start) return false;
	Step = AnimationTicksPerSecond / Rate;
	Start = Span.Start;
	Length = Span.Stop - Start;
	const double LastFrame = std::floor(std::round(Length * AnimationTicksPerSecond) / Step);
	if (!(LastFrame >= 0.0 && LastFrame < INT_MAX)) return false;
	Frames = static_cast<int>(LastFrame) + 1;
	return true;
}

double FSourceFrameClock::At(int Frame) const
{
	return Start + (static_cast<double>(Frame) * Step) / AnimationTicksPerSecond;
}

FSourceAnimationKey GetAnimationKey(const ufbx_node& Node, bool bApplyParentScale, bool bSourceRoot)
{
	const ufbx_matrix& Parent = Node.parent && !Node.parent->is_root ? Node.parent->node_to_world : ufbx_identity_matrix;
	const ufbx_matrix Inverse = ufbx_matrix_invert(&Parent);
	const ufbx_matrix Relative = ufbx_matrix_mul(&Inverse, &Node.node_to_world);
	ufbx_transform Local = ufbx_matrix_to_transform(&Relative);
	FSourceAnimationKey Key;
	Key.Scaled = ApplySourceParentScale(Local, Node.node_to_world, Parent, bApplyParentScale);
	Key.Position = Local.translation;
	Key.Position.y = -Key.Position.y;
	Key.Rotation = Local.rotation;
	Key.Rotation.y = -Key.Rotation.y;
	if (bSourceRoot) Key.Rotation.w = -Key.Rotation.w;
	return Key;
}

int GetAnimationSampleRate(const ufbx_scene& Scene, const ufbx_node* const* Bones, size_t Count, bool Resample)
{
	if (Resample) return DefaultAnimationRate;
	int Maximum = 0;
	for (size_t StackIndex = 0; StackIndex < Scene.anim_stacks.count; ++StackIndex)
	{
		const ufbx_anim_stack& Stack = *Scene.anim_stacks.data[StackIndex];
		if (!Stack.layers.count) continue;
		const ufbx_anim_layer* Layer = Stack.layers.data[0];
		const char* const Channels[] = { UFBX_Lcl_Translation, UFBX_Lcl_Rotation };
		for (size_t Index = 0; Index < Count; ++Index)
		{
			for (const char* Channel : Channels)
			{
				const ufbx_anim_prop* Prop = ufbx_find_anim_prop(Layer, &Bones[Index]->element, Channel);
				if (!Prop) continue;
				for (const ufbx_anim_curve* Curve : Prop->anim_value->curves)
				{
					if (!Curve || Curve->keyframes.count < 2 || Curve->max_time <= Curve->min_time) continue;
					const double Rate = (Curve->keyframes.count - 1) / (Curve->max_time - Curve->min_time);
					if (Rate > INT_MAX) return 0;
					if (Rate > Maximum) Maximum = static_cast<int>(Rate);
				}
			}
		}
	}
	return Maximum ? Maximum : DefaultAnimationRate;
}

FSourceTimeSpan GetSkeletonTimeSpan(const ufbx_anim_stack& Stack, const ufbx_node& Root)
{
	FSourceTimeSpan Span;
	for (size_t Layer = 0; Layer < Stack.layers.count; ++Layer)
	{
		const ufbx_anim_prop_list& Props = Stack.layers.data[Layer]->anim_props;
		for (size_t Index = 0; Index < Props.count; ++Index)
		{
			const ufbx_anim_prop& Prop = Props.data[Index];
			if (IsBelow(ufbx_as_node(Prop.element), Root))
				IncludeValue(Span, *Prop.anim_value);
		}
	}
	return Span;
}

FSourceTimeSpan GetBlendTimeSpan(const ufbx_anim_stack& Stack, const ufbx_blend_channel& Channel)
{
	FSourceTimeSpan Span;
	for (size_t Layer = 0; Layer < Stack.layers.count; ++Layer)
	{
		const ufbx_anim_prop* Prop = ufbx_find_anim_prop(Stack.layers.data[Layer], &Channel.element, UFBX_DeformPercent);
		if (Prop) IncludeValue(Span, *Prop->anim_value);
	}
	return Span;
}
}
