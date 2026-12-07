#pragma once
#pragma pack(push, 8)
#include "ufbx_write.h"
#pragma pack(pop)

namespace UnFbx
{
// Cooked LOD reduction can leave a morph authored for more control points than
// the shipped base mesh. Only attach the applicable offsets to the live FBX
// channel. Keep the rest as an independent FBX shape, not fabricated geometry.
static const char UnboundShapeProperty[] = "UE3_UnboundShape";
static const char SourceBaseCountProperty[] = "UE3_SourceBaseVertexCount";

template<class TOffsets>
bool WriteMorphShape(ufbxw_scene* Scene, ufbxw_blend_deformer Deformer, const char* Name,
	unsigned MeshPoints, unsigned SourceBaseCount, const TOffsets& Src)
{
	const ufbxw_blend_channel Channel = ufbxw_create_blend_channel(Scene, Deformer);
	ufbxw_set_name(Scene, Channel.id, Name);
	ufbxw_add_int(Scene, Channel.id, SourceBaseCountProperty, UFBXW_PROP_TYPE_INT, SourceBaseCount);
	unsigned Bound = 0;
	for (unsigned I = 0; I < Src.Count(); ++I) Bound += Src.Index(I) < MeshPoints;
	for (unsigned Part = 0; Part < 2; ++Part)
	{
		const unsigned Count = Part ? Src.Count() - Bound : Bound;
		if (Part && !Count) break;
		const ufbxw_int_buffer Indices = ufbxw_create_int_buffer(Scene, Count);
		const ufbxw_vec3_buffer Positions = ufbxw_create_vec3_buffer(Scene, Count);
		const ufbxw_vec3_buffer Normals = ufbxw_create_vec3_buffer(Scene, Count);
		int32_t* Ids = ufbxw_edit_int_buffer(Scene, Indices).data;
		ufbxw_vec3* P = ufbxw_edit_vec3_buffer(Scene, Positions).data;
		ufbxw_vec3* N = ufbxw_edit_vec3_buffer(Scene, Normals).data;
		if (Count && (!Ids || !P || !N)) return false;
		unsigned J = 0;
		for (unsigned I = 0; I < Src.Count(); ++I)
		{
			const unsigned Index = Src.Index(I);
			if ((Index >= MeshPoints) != bool(Part)) continue;
			Ids[J] = Index;
			P[J] = Src.Position(I); P[J].y *= -1;
			N[J] = Src.Normal(I); N[J].y *= -1;
			++J;
		}
		const ufbxw_blend_shape Shape = ufbxw_create_blend_shape(Scene);
		ufbxw_set_name(Scene, Shape.id, Name);
		ufbxw_blend_shape_set_offsets(Scene, Shape, Indices, Positions);
		ufbxw_blend_shape_set_normals(Scene, Shape, Normals);
		if (Part)
		{
			ufbxw_add_string(Scene, Channel.id, UnboundShapeProperty, UFBXW_PROP_TYPE_STRING, "");
			ufbxw_connect_prop(Scene, UFBXW_CONNECTION_CUSTOM, Shape.id, NULL, Channel.id, UnboundShapeProperty);
		}
		else ufbxw_blend_channel_set_shape(Scene, Channel, Shape);
	}
	return !ufbxw_get_error(Scene, NULL);
}
}
