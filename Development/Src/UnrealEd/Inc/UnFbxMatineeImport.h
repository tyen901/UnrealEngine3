#pragma once

#if WITH_FBX

struct ufbx_scene;
struct ufbx_light;
struct ufbx_node;
class ULightComponent;
class USeqAct_Interp;

namespace UnFbx
{
UBOOL HasUnknownMatineeCameras(const ufbx_scene& Scene, USeqAct_Interp& Sequence);
void ImportMatineeSequence(const ufbx_scene& Scene, USeqAct_Interp& Sequence, UBOOL bCreateUnknownCameras);
void ImportMatineeLight(const ufbx_light& Light, const ufbx_node& Node, ULightComponent& Component);
}

#endif
