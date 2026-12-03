#include "UnFbxRotationCurves.h"
#include "UnFbxSourceData.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <vector>

namespace UnFbx
{
namespace
{
double ClosestAngle(double Value, double Previous)
{
	const double Delta = Value - Previous;
	if (Delta >= -180.0 && Delta <= 180.0) return Value;
	return Previous + std::remainder(Delta, 360.0);
}

struct FRotation
{
	const ufbx_anim_prop& Source;
	std::vector<ufbx_keyframe> Keys[3];

	explicit FRotation(const ufbx_anim_prop& InSource) : Source(InSource) {}

	bool Unroll(ufbx_rotation_order Order)
	{
		const ufbx_anim_value& Value = *Source.anim_value;
		size_t Next[3] = {};
		ufbx_vec3 Previous = {};
		bool First = true, Changed = false;
		for (;;)
		{
			double Time = HUGE_VAL;
			for (size_t Axis = 0; Axis < 3; ++Axis)
			{
				const ufbx_anim_curve* Curve = Value.curves[Axis];
				if (Curve && Next[Axis] < Curve->keyframes.count)
					Time = std::min(Time, Curve->keyframes.data[Next[Axis]].time);
			}
			if (Time == HUGE_VAL) break;
			const ufbx_vec3 Input = ufbx_evaluate_anim_value_vec3(&Value, Time);
			ufbx_vec3 Result = Input;
			bool AllKeyed = true;
			bool Keyed[3];
			for (size_t Axis = 0; Axis < 3; ++Axis)
			{
				const ufbx_anim_curve* Curve = Value.curves[Axis];
				Keyed[Axis] = Curve && Next[Axis] < Curve->keyframes.count && Curve->keyframes.data[Next[Axis]].time == Time;
				AllKeyed &= Keyed[Axis];
				if (!First) Result.v[Axis] = ClosestAngle(Input.v[Axis], Previous.v[Axis]);
			}
			// Tait-Bryan rotations have two equivalent Euler branches, as well as complete turns.
			if (!First && AllKeyed && Order < UFBX_ROTATION_ORDER_SPHERIC)
			{
				const unsigned MiddleAxis[] = { 1, 2, 2, 0, 0, 1 };
				ufbx_vec3 Other;
				double Distance = 0, OtherDistance = 0;
				for (size_t Axis = 0; Axis < 3; ++Axis)
				{
					const double Alternative = Axis == MiddleAxis[Order] ? 180.0 - Input.v[Axis] : Input.v[Axis] + 180.0;
					Other.v[Axis] = ClosestAngle(Alternative, Previous.v[Axis]);
					Distance += std::fabs(Result.v[Axis] - Previous.v[Axis]);
					OtherDistance += std::fabs(Other.v[Axis] - Previous.v[Axis]);
				}
				if (OtherDistance < Distance) Result = Other;
			}

			for (size_t Axis = 0; Axis < 3; ++Axis)
			{
				if (!Keyed[Axis]) continue;
				const ufbx_keyframe_list& Original = Value.curves[Axis]->keyframes;
				const size_t Index = Next[Axis]++;
				if (Result.v[Axis] == Original.data[Index].value) continue;
				if (Keys[Axis].empty()) Keys[Axis].assign(Original.data, Original.data + Original.count);
				Keys[Axis][Index].value = Result.v[Axis];
				Changed = true;
			}
			Previous = Result;
			First = false;
		}
		return Changed;
	}

	ufbx_vec3 Evaluate(double Time) const
	{
		const ufbx_anim_value& Value = *Source.anim_value;
		ufbx_vec3 Result = Value.default_value;
		for (size_t Axis = 0; Axis < 3; ++Axis)
		{
			const ufbx_anim_curve* Original = Value.curves[Axis];
			if (Keys[Axis].empty()) Result.v[Axis] = ufbx_evaluate_curve(Original, Time, Result.v[Axis]);
			else
			{
				ufbx_anim_curve Curve = *Original;
				Curve.keyframes.data = const_cast<ufbx_keyframe*>(Keys[Axis].data());
				Result.v[Axis] = ufbx_evaluate_curve(&Curve, Time, Result.v[Axis]);
			}
		}
		return Result;
	}
};
}

struct FSourceRotationCurves::FState
{
	const ufbx_scene& Scene;
	const ufbx_anim_stack& Stack;
	std::vector<FRotation> Rotations;
	std::vector<uint32_t> Layers;
	std::vector<ufbx_prop_override_desc> Overrides;

	FState(const ufbx_scene& InScene, const ufbx_anim_stack& InStack) : Scene(InScene), Stack(InStack)
	{
		if (!Stack.layers.count) return;
		for (size_t Layer = 0; Layer < Stack.layers.count; ++Layer)
			Layers.push_back(Stack.layers.data[Layer]->typed_id);

		const ufbx_anim_prop_list& Props = Stack.layers.data[0]->anim_props;
		for (size_t I = 0; I < Props.count; ++I)
		{
			const ufbx_anim_prop& Prop = Props.data[I];
			const ufbx_node* Node = ufbx_as_node(Prop.element);
			if (!Node || std::strcmp(Prop.prop_name.data, UFBX_Lcl_Rotation)) continue;
			// Layered properties are baked by evaluating their composite at the import sample rate.
			bool Layered = false;
			for (size_t Layer = 1; Layer < Stack.layers.count; ++Layer)
				Layered |= ufbx_find_anim_prop(Stack.layers.data[Layer], Prop.element, UFBX_Lcl_Rotation) != nullptr;
			if (Layered) continue;
			Rotations.emplace_back(Prop);
			if (!Rotations.back().Unroll(Node->rotation_order)) Rotations.pop_back();
		}
		Overrides.resize(Rotations.size());
		for (size_t I = 0; I < Overrides.size(); ++I)
		{
			Overrides[I].element_id = Rotations[I].Source.element->element_id;
			Overrides[I].prop_name = Rotations[I].Source.prop_name;
		}
	}
};

FSourceRotationCurves::FSourceRotationCurves(const ufbx_scene& Scene, const ufbx_anim_stack& Stack)
	: State(new FState(Scene, Stack))
{
}

FSourceRotationCurves::~FSourceRotationCurves() { delete State; }

ufbx_scene* FSourceRotationCurves::Evaluate(double Time, ufbx_error& Error)
{
	if (State->Overrides.empty())
		return ufbx_evaluate_scene(&State->Scene, State->Stack.anim, Time, nullptr, &Error);
	for (size_t I = 0; I < State->Rotations.size(); ++I)
	{
		const ufbx_vec3 R = State->Rotations[I].Evaluate(Time);
		State->Overrides[I].value = { R.x, R.y, R.z, 0.0 };
	}
	ufbx_anim_opts Options = {};
	Options.layer_ids.data = State->Layers.data();
	Options.layer_ids.count = State->Layers.size();
	Options.prop_overrides.data = State->Overrides.data();
	Options.prop_overrides.count = State->Overrides.size();
	ufbx_anim* Anim = ufbx_create_anim(&State->Scene, &Options, &Error);
	if (!Anim) return nullptr;
	ufbx_scene* Sample = ufbx_evaluate_scene(&State->Scene, Anim, Time, nullptr, &Error);
	ufbx_free_anim(Anim);
	return Sample;
}
}
