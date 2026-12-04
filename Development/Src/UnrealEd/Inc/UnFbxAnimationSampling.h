#pragma once

#include "UnFbxSourceData.h"

namespace UnFbx
{
struct FSourceTimeSpan
{
	double Start = 0.0, Stop = 0.0;
	bool HasKeys = false;
	void Include(const ufbx_anim_curve& Curve);
	void Intersect(const FSourceTimeSpan& Other);
};

struct FSourceFrameClock
{
	bool Set(const FSourceTimeSpan& Span, int Rate);
	double At(int Frame) const;
	int Frames = 0;
	double Length = 0.0;

private:
	double Start = 0.0;
	int64_t Step = 0;
};

struct FSourceAnimationKey
{
	ufbx_vec3 Position;
	ufbx_quat Rotation;
	bool Scaled;
};

FSourceAnimationKey GetAnimationKey(const ufbx_node& Node, bool bApplyParentScale, bool bSourceRoot);
int GetAnimationSampleRate(const ufbx_scene& Scene, const ufbx_node* const* Bones, size_t Count, bool Resample);
FSourceTimeSpan GetSkeletonTimeSpan(const ufbx_anim_stack& Stack, const ufbx_node& Root);
FSourceTimeSpan GetBlendTimeSpan(const ufbx_anim_stack& Stack, const ufbx_blend_channel& Channel);
}
