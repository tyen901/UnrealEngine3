#pragma once

struct ufbx_scene;
struct ufbx_anim_stack;
struct ufbx_error;

namespace UnFbx
{
class FSourceRotationCurves
{
public:
	FSourceRotationCurves(const ufbx_scene& Scene, const ufbx_anim_stack& Stack);
	~FSourceRotationCurves();
	FSourceRotationCurves(const FSourceRotationCurves&) = delete;
	FSourceRotationCurves& operator=(const FSourceRotationCurves&) = delete;
	ufbx_scene* Evaluate(double Time, ufbx_error& Error);
private:
	struct FState;
	FState* State;
};
}
