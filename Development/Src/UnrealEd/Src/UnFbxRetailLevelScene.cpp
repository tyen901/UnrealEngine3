#include "EnginePrivate.h"
#include "EngineMaterialClasses.h"
#include "UnFbxRetailLevelScene.h"
#include "UnFbxSceneDocument.h"
#include "../Inc/Editor.h"
#include "../Inc/UnEdViewport.h"

namespace UnFbx
{
namespace
{
class FModelElementSource
{
	struct FCorner
	{
		FVector Position;
		FVector Normal;
		FVector2D TextureUV;
		FVector2D LightMapUV;
	};

public:
	FModelElementSource(FAssetDocument& InDocument, const FModelElement& Element)
		: Document(InDocument), Material(Element.Material) {}

	void AddNode(const UModel& Model, const FBspNode& Node, const FBspSurf& Surface)
	{
		const FVector& Base = Model.Points(Surface.pBase);
		const FVector& TextureU = Model.Vectors(Surface.vTextureU);
		const FVector& TextureV = Model.Vectors(Surface.vTextureV);
		const FVector& Normal = Model.Vectors(Surface.vNormal);
		for (INT I = 1; I + 1 < Node.NumVertices; ++I)
		{
			const INT Winding[3] = { I + 1, I, 0 };
			for (INT Corner : Winding)
			{
				const FVert& Vert = Model.Verts(Node.iVertPool + Corner);
				const FVector& Position = Model.Points(Vert.pVertex);
				FCorner& Out = *new(Corners) FCorner;
				Out.Position = Position;
				Out.Normal = Normal;
				Out.TextureUV = FVector2D(((Position - Base) | TextureU) / 128.f,
					((Position - Base) | TextureV) / 128.f);
				Out.LightMapUV = Vert.ShadowTexCoord;
			}
		}
	}

	INT NumVertices() const { return Corners.Num(); }
	INT NumFaces() const { return Corners.Num() / 3; }
	INT NumUVs() const { return 2; }
	INT NumSmoothingMasks() const { return 0; }
	UBOOL HasColors() const { return FALSE; }
	ufbxw_vec3 Position(INT I) const { return ToWriteVector(Corners(I).Position); }
	ufbxw_vec3 Normal(INT I) const { return ToWriteVector(Corners(I).Normal); }
	ufbxw_vec2 UV(INT I, INT Channel) const
	{
		const FVector2D& In = Channel ? Corners(I).LightMapUV : Corners(I).TextureUV;
		const ufbxw_vec2 Out = { In.X, In.Y };
		return Out;
	}
	ufbxw_vec4 Color(INT) const
	{
		const ufbxw_vec4 White = { 1, 1, 1, 1 };
		return White;
	}
	void FillSmoothingMasks(int32_t*) {}
	bool FillTriangles(ufbxw_scene* Scene, ufbxw_node Node, int32_t* Indices, int32_t* FaceMaterials)
	{
		ufbxw_node_set_material(Scene, Node, 0, Document.Material(Material ? Material->GetMaterial() : NULL));
		for (INT I = 0; I < Corners.Num(); ++I)
			Indices[I] = I;
		for (INT I = 0; I < NumFaces(); ++I)
			FaceMaterials[I] = 0;
		return true;
	}

private:
	FAssetDocument& Document;
	UMaterialInterface* Material;
	TArray<FCorner> Corners;
};
}

void SetRetailLightmapTransform(ufbxw_scene* Scene, ufbxw_node Node, const FLightMapRef& LightMap)
{
	const FLightMap2D* Atlas = LightMap ? LightMap->GetLightMap2D() : NULL;
	const FVector2D Scale = Atlas ? Atlas->GetCoordinateScale() : FVector2D(1.f, 1.f);
	const FVector2D Bias = Atlas ? Atlas->GetCoordinateBias() : FVector2D(0.f, 0.f);
	const ufbxw_vec2 FbxScale = { Scale.X, Scale.Y };
	const ufbxw_vec2 FbxBias = { Bias.X, Bias.Y };
	ufbxw_add_vec2(Scene, Node.id, "instanceUVScale", UFBXW_PROP_TYPE_VECTOR2D, FbxScale);
	ufbxw_add_vec2(Scene, Node.id, "instanceUVTranslate", UFBXW_PROP_TYPE_VECTOR2D, FbxBias);
	ufbxw_override_prop_flags(Scene, Node.id, "instanceUVScale", UFBXW_PROP_FLAG_USER_DEFINED);
	ufbxw_override_prop_flags(Scene, Node.id, "instanceUVTranslate", UFBXW_PROP_FLAG_USER_DEFINED);
}

ufbxw_node AddRetailLevelNode(FAssetDocument& Document, AActor& Actor)
{
	ufbxw_scene* Scene = Document.Scene;
	const ufbxw_node Node = ufbxw_create_node(Scene);
	ufbxw_set_name(Scene, Node.id, TCHAR_TO_UTF8(*Actor.GetName()));
	const FVector Rotation = Actor.Rotation.Euler();
	ufbxw_node_set_translation(Scene, Node, ToWriteVector(FVector(Actor.Location.X, -Actor.Location.Y, Actor.Location.Z)));
	ufbxw_node_set_rotation(Scene, Node, ToWriteVector(FVector(Rotation.X, -Rotation.Y, -Rotation.Z)));
	ufbxw_node_set_scaling(Scene, Node, ToWriteVector(Actor.DrawScale * Actor.DrawScale3D));
	return Node;
}

UBOOL AddRetailLevelModel(FAssetDocument& Document, ULevel& Level, UBOOL bSelectedOnly,
	TArray<FRetailBakeSurface>* BakeSurfaces)
{
	for (INT ComponentIndex = 0; ComponentIndex < Level.ModelComponents.Num(); ++ComponentIndex)
	{
		const UModelComponent* Component = Level.ModelComponents(ComponentIndex);
		if (!Component || !Component->GetModel())
			continue;
		const UModel& Model = *Component->GetModel();
		const TIndirectArray<FModelElement>& Elements = Component->GetElements();
		for (INT ElementIndex = 0; ElementIndex < Elements.Num(); ++ElementIndex)
		{
			const FModelElement& Element = Elements(ElementIndex);
			FModelElementSource Geometry(Document, Element);
			for (INT Index = 0; Index < Element.Nodes.Num(); ++Index)
			{
				const FBspNode& Node = Model.Nodes(Element.Nodes(Index));
				const FBspSurf& Surface = Model.Surfs(Node.iSurf);
				if (!bSelectedOnly || (Surface.PolyFlags & PF_Selected) ||
					(Surface.Actor && Surface.Actor->IsSelected()))
				{
					Geometry.AddNode(Model, Node, Surface);
				}
			}
			if (!Geometry.NumFaces())
				continue;

			const FString Name = FString::Printf(TEXT("%s_TFTD_%s_ELEM%d"),
				*Level.GetOutermost()->GetName(), *Component->GetName(), ElementIndex);
			ufbxw_mesh Mesh;
			ufbxw_node Node;
			if (!Document.AddGeometry(TCHAR_TO_UTF8(*Name), Geometry, INDEX_NONE,
				ufbxw_null_node, &Mesh, &Node))
			{
				return FALSE;
			}
			ufbxw_mesh_set_attribute_name(Document.Scene, Mesh, UFBXW_MESH_ATTRIBUTE_UV, 0, "TextureUVs");
			ufbxw_mesh_set_attribute_name(Document.Scene, Mesh, UFBXW_MESH_ATTRIBUTE_UV, 1, "LightMapUVs");
			SetRetailLightmapTransform(Document.Scene, Node, Element.LightMap);
			if (BakeSurfaces)
				BakeSurfaces->AddItem(FRetailBakeSurface{Name, Level.GetOutermost()->GetName(), Element.LightMap});
		}
	}
	return TRUE;
}

void AddRetailBakerLight(FAssetDocument& Document, ALight& Actor)
{
	if (!Actor.IsStatic() || !Actor.LightComponent)
		return;

	const ULightComponent& Component = *Actor.LightComponent;
	if (!Component.bEnabled || !(Component.LightingChannels.BSP || Component.LightingChannels.Static))
		return;

	ufbxw_scene* Scene = Document.Scene;
	const ufbxw_node Node = AddRetailLevelNode(Document, Actor);
	const ufbxw_node Pivot = ufbxw_create_node(Scene);
	ufbxw_node_set_parent(Scene, Pivot, Node);
	ufbxw_node_set_rotation(Scene, Pivot, ToWriteVector(FVector(90.f, 0.f, -90.f)));
	ufbxw_node_set_post_rotation(Scene, Pivot, ToWriteVector(FVector(-90.f, 0.f, 0.f)));

	const ufbxw_light Light = ufbxw_create_light(Scene, Pivot);
	const FColor Color = Actor.bUseBakerColorAndBrightness ? Actor.BakerColor : Component.LightColor;
	const ufbxw_vec3 Value = { Color.R / 255.0, Color.G / 255.0, Color.B / 255.0 };
	ufbxw_set_name(Scene, Light.id, TCHAR_TO_UTF8(*Actor.GetName()));
	ufbxw_light_set_color(Scene, Light, Value);
	ufbxw_light_set_intensity(Scene, Light, 100.0 * (Actor.bUseBakerColorAndBrightness
		? Actor.BakerBrightness : Component.Brightness));

	if (const UPointLightComponent* Point = Cast<UPointLightComponent>(Actor.LightComponent))
	{
		if (const USpotLightComponent* Spot = Cast<USpotLightComponent>(Actor.LightComponent))
		{
			ufbxw_light_set_type(Scene, Light, UFBXW_LIGHT_SPOT);
			ufbxw_light_set_inner_angle(Scene, Light, Spot->InnerConeAngle);
			ufbxw_light_set_outer_angle(Scene, Light, Spot->OuterConeAngle);
		}
		AddUserNumber(Scene, Node, "customFalloffExponent", Point->FalloffExponent);
		AddUserNumber(Scene, Node, "cutoff", Point->bUseBakerCutOffRadius
			? Point->BakerCutOffRadius : Point->Radius);
	}
	else if (Component.IsA(UDirectionalLightComponent::StaticClass()))
	{
		ufbxw_light_set_type(Scene, Light, UFBXW_LIGHT_DIRECTIONAL);
	}
}

void AddRetailViewportCamera(FAssetDocument& Document)
{
	if (!GEditor || GEditor->ViewportClients.Num() < 4 || !GEditor->ViewportClients(3))
		return;

	const FEditorLevelViewportClient& View = *GEditor->ViewportClients(3);
	ufbxw_scene* Scene = Document.Scene;
	const ufbxw_node Node = ufbxw_create_node(Scene);
	const ufbxw_node Pivot = ufbxw_create_node(Scene);
	const FVector Location = View.ViewLocation;
	const FVector Rotation = View.ViewRotation.Euler();
	ufbxw_set_name(Scene, Node.id, "The Camera");
	ufbxw_node_set_parent(Scene, Pivot, Node);
	ufbxw_node_set_translation(Scene, Node, ToWriteVector(FVector(Location.X, -Location.Y, Location.Z)));
	ufbxw_node_set_rotation(Scene, Node, ToWriteVector(FVector(0.f, -Rotation.Y, -Rotation.Z)));
	ufbxw_node_set_rotation(Scene, Pivot, ToWriteVector(FVector(90.f, 0.f, -90.f)));
	ufbxw_node_set_post_rotation(Scene, Pivot, ToWriteVector(FVector(0.f, -90.f, 0.f)));
	const ufbxw_camera Camera = ufbxw_create_camera(Scene, Pivot);
	ufbxw_set_name(Scene, Camera.id, "The Camera");
	ufbxw_set_int(Scene, Camera.id, "CameraProjectionType", 0);
	ufbxw_set_int(Scene, Camera.id, "ApertureMode", 3);
	ufbxw_set_real(Scene, Camera.id, "FilmWidth", 1.41732);
	ufbxw_set_real(Scene, Camera.id, "FilmHeight", 0.94488);
	ufbxw_set_real(Scene, Camera.id, "FocalLength", 25.0);
	ufbxw_set_real(Scene, Camera.id, "NearPlane", 0.01);
	ufbxw_set_real(Scene, Camera.id, "FarPlane", 1000.0);
}
}
