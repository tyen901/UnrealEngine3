#pragma once

// UBT compiles UnrealEd with /Zp4; the separately built C writer uses the platform ABI.
#pragma pack(push, 8)
#include "ufbx_write.h"
#pragma pack(pop)

namespace UnFbx
{
class FMeshDocument
{
public:
	FMeshDocument()
		: Scene(ufbxw_create_scene(NULL)), HasKeys(false), First(0), Last(0)
	{
		if (!Scene) return;
		const ufbxw_coordinate_axes Axes = { UFBXW_COORDINATE_AXIS_POSITIVE_X,
			UFBXW_COORDINATE_AXIS_POSITIVE_Z, UFBXW_COORDINATE_AXIS_NEGATIVE_Y };
		ufbxw_scene_set_coordinate_axes(Scene, Axes);
		ufbxw_set_int(Scene, ufbxw_get_global_settings_id(Scene), "OriginalUpAxis", 2);
		ufbxw_set_int(Scene, ufbxw_get_global_settings_id(Scene), "OriginalUpAxisSign", 1);
		ufbxw_scene_set_unit_scale_factor(Scene, 1.0);
		ufbxw_set_document_metadata(Scene, "Unreal Matinee Sequence", "Export Unreal Matinee", "no particular comments required.");
		ufbxw_set_name(Scene, ufbxw_get_default_anim_stack(Scene).id, "Unreal Matinee Take");
		ufbxw_set_string(Scene, ufbxw_get_default_anim_stack(Scene).id, "Description", "Animation Take for Unreal Matinee.");
		ufbxw_set_name(Scene, ufbxw_get_default_anim_layer(Scene).id, "Base Layer");
	}
	~FMeshDocument() { if (Scene) ufbxw_free_scene(Scene); }

	ufbxw_scene* const Scene;

	void IncludeKeyRange(ufbxw_ktime Begin, ufbxw_ktime End)
	{
		if (!HasKeys || Begin < First) First = Begin;
		if (!HasKeys || End > Last) Last = End;
		HasKeys = true;
	}

	bool Save(ufbxw_write_stream& Stream, ufbxw_error& Error)
	{
		if (HasKeys)
		{
			const ufbxw_anim_stack Stack = ufbxw_get_default_anim_stack(Scene);
			ufbxw_anim_stack_set_time_range(Scene, Stack, First, Last);
			ufbxw_anim_stack_set_reference_time_range(Scene, Stack, First, Last);
		}
		ufbxw_prepare_scene(Scene, &ufbxw_default_prepare_opts);
		if (ufbxw_get_error(Scene, &Error)) return false;
		ufbxw_save_opts Options = {};
		Options.format = UFBXW_SAVE_FORMAT_BINARY;
		Options.version = 7300; // FBX SDK 2013
		return ufbxw_save_stream(Scene, &Stream, &Options, &Error);
	}

	template <typename MeshSource>
	bool AddGeometry(const char* Name, MeshSource& Src, int UVChannel,
		ufbxw_node Parent = ufbxw_null_node, ufbxw_mesh* MeshOut = NULL, ufbxw_node* NodeOut = NULL, ufbxw_node ExistingNode = ufbxw_null_node, bool PreserveVertexOrdinals = false)
	{
		const int Vertices = Src.NumVertices();
		const int UVSets = Src.NumUVs();
		const int Faces = Src.NumFaces();
		if (!Scene || Vertices <= 0 || Faces <= 0 || Faces > INT32_MAX / 3 ||
			UVChannel < -1 || UVChannel >= UVSets) return false;

		const ufbxw_node Node = ExistingNode.id ? ExistingNode : ufbxw_create_node(Scene);
		const ufbxw_mesh Mesh = ufbxw_create_mesh(Scene);
		if (!ExistingNode.id) ufbxw_set_name(Scene, Node.id, Name);
		ufbxw_set_name(Scene, Mesh.id, Name);
		ufbxw_mesh_add_instance(Scene, Mesh, Node);
		if (Parent.id) ufbxw_node_set_parent(Scene, Node, Parent);
		if (MeshOut) *MeshOut = Mesh;
		if (NodeOut) *NodeOut = Node;
		const ufbxw_vec3_buffer Positions = ufbxw_create_vec3_buffer(Scene, Vertices);
		const ufbxw_vec3_buffer Normals = ufbxw_create_vec3_buffer(Scene, Vertices);
		ufbxw_vec3* P = ufbxw_edit_vec3_buffer(Scene, Positions).data;
		ufbxw_vec3* N = ufbxw_edit_vec3_buffer(Scene, Normals).data;
		if (!P || !N) return false;
		for (int I = 0; I < Vertices; ++I)
		{
			P[I] = Src.Position(I);
			N[I] = Src.Normal(I);
			P[I].y = -P[I].y;
			N[I].y = -N[I].y;
		}
		ufbxw_mesh_set_vertices(Scene, Mesh, Positions);
		ufbxw_mesh_set_normals(Scene, Mesh, Normals, UFBXW_ATTRIBUTE_MAPPING_VERTEX);

		const int FirstUV = UVChannel < 0 ? 0 : UVChannel;
		const int EndUV = UVChannel < 0 ? UVSets : UVChannel + 1;
		// Shared UV/color values need not share vertex identity. Direct layers
		// preserve even unreferenced control points in an editable static LOD.
		ufbxw_mesh_attribute_desc PerVertex = {};
		PerVertex.mapping = UFBXW_ATTRIBUTE_MAPPING_VERTEX;
		PerVertex.generate_indices = !PreserveVertexOrdinals;
		for (int Channel = FirstUV; Channel < EndUV; ++Channel)
		{
			const ufbxw_vec2_buffer Buffer = ufbxw_create_vec2_buffer(Scene, Vertices);
			ufbxw_vec2* Out = ufbxw_edit_vec2_buffer(Scene, Buffer).data;
			if (!Out) return false;
			for (int I = 0; I < Vertices; ++I)
			{
				Out[I] = Src.UV(I, Channel);
				Out[I].y = 1.0 - Out[I].y;
			}
			const int Layer = Channel - FirstUV;
			PerVertex.values = Buffer.id;
			ufbxw_mesh_set_attribute(Scene, Mesh, UFBXW_MESH_ATTRIBUTE_UV, Layer, &PerVertex);
			ufbxw_mesh_set_attribute_name(Scene, Mesh, UFBXW_MESH_ATTRIBUTE_UV, Layer,
				UVChannel >= 0 || Channel == 1 ? "LightMapUV" : "DiffuseUV");
		}
		if (Src.HasColors())
		{
			const ufbxw_vec4_buffer Buffer = ufbxw_create_vec4_buffer(Scene, Vertices);
			ufbxw_vec4* Out = ufbxw_edit_vec4_buffer(Scene, Buffer).data;
			if (!Out) return false;
			for (int I = 0; I < Vertices; ++I) Out[I] = Src.Color(I);
			PerVertex.values = Buffer.id;
			ufbxw_mesh_set_attribute(Scene, Mesh, UFBXW_MESH_ATTRIBUTE_COLOR, 0, &PerVertex);
		}
		const ufbxw_int_buffer Indices = ufbxw_create_int_buffer(Scene, Faces * 3);
		const ufbxw_int_buffer Materials = ufbxw_create_int_buffer(Scene, Faces);
		int32_t* I = ufbxw_edit_int_buffer(Scene, Indices).data;
		int32_t* M = ufbxw_edit_int_buffer(Scene, Materials).data;
		if (!I || !M || !Src.FillTriangles(Scene, Node, I, M)) return false;
		ufbxw_mesh_set_triangles(Scene, Mesh, Indices);
		ufbxw_mesh_set_face_material(Scene, Mesh, Materials);
		if (Src.NumSmoothingMasks() > 0)
		{
			const ufbxw_int_buffer Masks = ufbxw_create_int_buffer(Scene, Src.NumSmoothingMasks());
			int32_t* Out = ufbxw_edit_int_buffer(Scene, Masks).data;
			if (!Out) return false;
			Src.FillSmoothingMasks(Out);
			ufbxw_mesh_attribute_desc Attribute = {};
			Attribute.mapping = UFBXW_ATTRIBUTE_MAPPING_POLYGON;
			Attribute.values = Masks.id;
			ufbxw_mesh_set_attribute(Scene, Mesh, UFBXW_MESH_ATTRIBUTE_SMOOTHING, 0, &Attribute);
		}
		return !ufbxw_get_error(Scene, NULL);
	}
private:
	bool HasKeys;
	ufbxw_ktime First, Last;
	FMeshDocument(const FMeshDocument&);
	FMeshDocument& operator=(const FMeshDocument&);
};
}
