/*=============================================================================
	UnModelComponent.cpp: Model component implementation
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
static_assert(sizeof(UModelComponent) == 0x1f0);
static_assert(sizeof(FModelElement) == 0x60);
static_assert(offsetof(FModelElement, Nodes) == 0x08);
static_assert(offsetof(FModelElement, LightMap) == 0x20);
static_assert(offsetof(FModelElement, IndexBuffer) == 0x30);
static_assert(offsetof(FModelElement, BoundingBox) == 0x44);
#endif

IMPLEMENT_CLASS(UModelComponent);

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
namespace UE3::RetailEngine
{
UClass* StaticClassModelComponent()
{
	return UModelComponent::StaticClass();
}
}
#endif

FModelElement::FModelElement(UModelComponent* InComponent,UMaterialInterface* InMaterial):
	Component(InComponent),
	Material(InMaterial)
{}

/**
 * Serializer.
 */
FArchive& operator<<(FArchive& Ar,FModelElement& Element)
{
	Ar << Element.LightMap;
	Ar << *(UObject**)&Element.Component << *(UObject**)&Element.Material << Element.Nodes;
	Ar << Element.ShadowMaps;		
	Ar << Element.IrrelevantLights;
	return Ar;
}

UModelComponent::UModelComponent(UModel* InModel,INT InZoneIndex,WORD InComponentIndex,DWORD MaskedSurfaceFlags,DWORD InLightingChannels,const TArray<WORD>& InNodes):
	Model(InModel),
	ZoneIndex(InZoneIndex),
	ComponentIndex(InComponentIndex),
	Nodes(InNodes)
{
	// Model components are transacted.
	SetFlags( RF_Transactional );

	// Propagate model surface flags to component.
	bForceDirectLightMap	= (MaskedSurfaceFlags & PF_ForceLightMap)			? TRUE : FALSE;
	bAcceptsLights			= (MaskedSurfaceFlags & PF_AcceptsLights)			? TRUE : FALSE;
	bAcceptsDynamicLights	= (MaskedSurfaceFlags & PF_AcceptsDynamicLights)	? TRUE : FALSE;

	// Set the model component's lighting channels.
	LightingChannels.Bitfield = InLightingChannels;

	GenerateElements(TRUE);
}

/**
 * Callback used to allow object register its direct object references that are not already covered by
 * the token stream.
 *
 * @param ObjectArray	array to add referenced objects to via AddReferencedObject
 */
void UModelComponent::AddReferencedObjects( TArray<UObject*>& ObjectArray )
{
	Super::AddReferencedObjects( ObjectArray );
	for( INT ElementIndex=0; ElementIndex<Elements.Num(); ElementIndex++ )
	{
		const FModelElement& Element = Elements(ElementIndex);
		AddReferencedObject( ObjectArray, Element.Component );
		AddReferencedObject( ObjectArray, Element.Material );
		for( INT ShadowMapIndex=0; ShadowMapIndex<Element.ShadowMaps.Num(); ShadowMapIndex++ )
		{
			AddReferencedObject( ObjectArray, Element.ShadowMaps(ShadowMapIndex) );
		}
		if(IsValidRef(Element.LightMap))
		{
			Element.LightMap->AddReferencedObjects(ObjectArray);
		}
	}
}

void UModelComponent::CommitSurfaces()
{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	FComponentReattachContext ReattachContext(this);
#endif
	TArray<INT> InvalidElements;

    // Find nodes that are from surfaces which have been invalidated.
	TMap<WORD,FModelElement*> InvalidNodes;
	for(INT ElementIndex = 0;ElementIndex < Elements.Num();ElementIndex++)
	{
		FModelElement& Element = Elements(ElementIndex);
		TArray<WORD> NewNodes;
		for(INT NodeIndex = 0;NodeIndex < Element.Nodes.Num();NodeIndex++)
		{
			FBspNode& Node = Model->Nodes(Element.Nodes(NodeIndex));
			FBspSurf& Surf = Model->Surfs(Node.iSurf);
			if(Surf.Material != Element.Material)
			{
				// This node's material changed, remove it from the element and put it on the invalid node list.
				InvalidNodes.Set(Element.Nodes(NodeIndex),&Element);

				// Mark the node's original element as being invalid.
				InvalidElements.AddUniqueItem(ElementIndex);
			}
			else
			{
				NewNodes.AddItem(Element.Nodes(NodeIndex));
			}
		}
		Element.Nodes = NewNodes;
	}

	// Reassign the invalid nodes to appropriate mesh elements.
	for(TMap<WORD,FModelElement*>::TConstIterator It(InvalidNodes);It;++It)
	{
		FBspNode& Node = Model->Nodes(It.Key());
		FBspSurf& Surf = Model->Surfs(Node.iSurf);
		FModelElement* OldElement = It.Value();

		// Find an element which has the same material and lights as the invalid node.
		FModelElement* NewElement = NULL;
		for(INT ElementIndex = 0;ElementIndex < Elements.Num();ElementIndex++)
		{
			FModelElement& Element = Elements(ElementIndex);
			if(Element.Material != Surf.Material)
				continue;
			if(Element.ShadowMaps != OldElement->ShadowMaps)
				continue;
			if(Element.LightMap != OldElement->LightMap)
				continue;
			if(Element.IrrelevantLights != OldElement->IrrelevantLights)
				continue;
			// This element's material and lights match the node.
			NewElement = &Element;
		}

		// If no matching element was found, create a new element.
		if(!NewElement)
		{
			NewElement = new(Elements) FModelElement(this,Surf.Material);
			NewElement->ShadowMaps = OldElement->ShadowMaps;
			NewElement->LightMap = OldElement->LightMap;
			NewElement->IrrelevantLights = OldElement->IrrelevantLights;
		}

		NewElement->Nodes.AddItem(It.Key());
		InvalidElements.AddUniqueItem(Elements.Num() - 1);
	}

	// Rebuild the render data for the elements which have changed.
	BuildRenderData();

	ShrinkElements();
}

void UModelComponent::ShrinkElements()
{
	// Find elements which have no nodes remaining.
	for(INT ElementIndex = 0;ElementIndex < Elements.Num();ElementIndex++)
	{
		FModelElement& Element = Elements(ElementIndex);
		if(!Element.Nodes.Num())
		{
			// This element contains no nodes, remove it.
			Elements.Remove(ElementIndex--);
		}
	}
}

void UModelComponent::Serialize(FArchive& Ar)
{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	static_assert(offsetof(UModelComponent, Edges) == 0x1d4);
	static_assert(offsetof(UModelComponent, Elements) == 0x1e0);
#endif

	Super::Serialize(Ar);
	SerializeModelElements(Ar);
}

void UModelComponent::SerializeModelElements(FArchive& Ar)
{
	Ar << Model;
	Ar << ZoneIndex << Elements;
	Ar << ComponentIndex << Nodes;
}

void UModelComponent::PostLoad()
{
	Super::PostLoad();

	// Fix for old model components which weren't created with transactional flag.
	SetFlags( RF_Transactional );

	// BuildRenderData relies on the model having been post-loaded, so we ensure this by calling ConditionalPostLoad.
	check(Model);
	Model->ConditionalPostLoad();

	if (!GIsUCC)
	{
		BuildRenderData();
	}
}

void UModelComponent::PostEditUndo()
{
	// Rebuild the component's render data after applying a transaction to it.
	if(GWorld)
	{
		GWorld->InvalidateModelSurface(TRUE);
		GWorld->CommitModelSurfaces();
	}
	else
	{
		BuildRenderData();
	}
	Super::PostEditUndo();
}

/**
* @return		Sum of the size of textures referenced by this material.
*/
INT UModelComponent::GetResourceSize()
{
	if (GExclusiveResourceSizeMode)
	{
		return 0;
	}
	else
	{
		FArchiveCountMem CountBytesSize(this);
		INT ResourceSize = CountBytesSize.GetNum();
		return ResourceSize;
	}
}

/** 
 * Retrieves the materials used in this component 
 * 
 * @param OutMaterials	The list of used materials.
 */
void UModelComponent::GetUsedMaterials(TArray<UMaterialInterface*>& OutMaterials) const
{
	for( INT ElementIndex = 0; ElementIndex < Elements.Num(); ++ElementIndex )
	{
		const FModelElement& Element = Elements( ElementIndex );
		if( Element.Material )
		{
			OutMaterials.AddItem( Element.Material );
		}
	}
}

/**
 * Selects all surfaces that are part of this model component.
 */
void UModelComponent::SelectAllSurfaces()
{
	check(Model);
	for( INT NodeIndex=0; NodeIndex<Nodes.Num(); NodeIndex++ )
	{
		FBspNode& Node = Model->Nodes(Nodes(NodeIndex));
		FBspSurf& Surf = Model->Surfs(Node.iSurf);
		Model->ModifySurf( Node.iSurf, 0 );
		Surf.PolyFlags |= PF_Selected;
	}
}

void UModelComponent::InvalidateLightingCache()
{
#if UE3_RETAIL_TD
	Modify(FALSE);
#else
	UBOOL bHasStaticLightingData = FALSE;
	for(INT ElementIndex = 0; ElementIndex < Elements.Num() && !bHasStaticLightingData; ElementIndex++)
	{
		FModelElement& Element = Elements(ElementIndex);
		bHasStaticLightingData = bHasStaticLightingData || Element.ShadowMaps.Num() > 0;
		bHasStaticLightingData = bHasStaticLightingData || Element.IrrelevantLights.Num() > 0;
		bHasStaticLightingData = bHasStaticLightingData || IsValidRef(Element.LightMap);
	}
	if (!bHasStaticLightingData)
	{
		return;
	}
	Modify();
#endif
	// Mark lighting as requiring a rebuilt.
	MarkLightingRequiringRebuild();

	FComponentReattachContext ReattachContext(this);
	Super::InvalidateLightingCache();

	// Clear all statically cached shadowing data.
	for(INT ElementIndex = 0;ElementIndex < Elements.Num();ElementIndex++)
	{
		FModelElement& Element = Elements(ElementIndex);
		Element.ShadowMaps.Empty();
		Element.IrrelevantLights.Empty();
		Element.LightMap = NULL;
	}
}

/** Calculates the lightmap resolution to be used by the given surface. */
void UModelComponent::GetSurfaceLightMapResolution( INT SurfaceIndex, INT QualityScale, INT& Width, INT& Height, FMatrix& WorldToMap, TArray<INT>* GatheredNodes ) const
{
	FBspSurf& Surf = Model->Surfs(SurfaceIndex);

	// Find a plane parallel to the surface.
	FVector MapX;
	FVector MapY;
	Surf.Plane.FindBestAxisVectors(MapX,MapY);

	// Find the surface's nodes and the part of the plane they map to.
	UBOOL bFoundNode = FALSE;
	FVector2D MinUV(WORLD_MAX,WORLD_MAX);
	FVector2D MaxUV(-WORLD_MAX,-WORLD_MAX);

	// if the nodes weren't already gathered, then find the ones in this component
	for(INT NodeIndex = 0; NodeIndex < (GatheredNodes ? GatheredNodes->Num() : Nodes.Num()); NodeIndex++)
	{
		FBspNode& Node = Model->Nodes(GatheredNodes ? (*GatheredNodes)(NodeIndex) : Nodes(NodeIndex));

		// if they are already gathered, don't check the surface index
		if (GatheredNodes || Node.iSurf == SurfaceIndex)
		{
			// Compute the bounds of the node's vertices on the surface plane.
			for(UINT VertexIndex = 0;VertexIndex < Node.NumVertices;VertexIndex++)
			{
				bFoundNode = TRUE;

				FVector	Position = Model->Points(Model->Verts(Node.iVertPool + VertexIndex).pVertex);
				FLOAT	X = MapX | Position,
					Y = MapY | Position;
				MinUV.X = Min(X,MinUV.X);
				MinUV.Y = Min(Y,MinUV.Y);
				MaxUV.X = Max(X,MaxUV.X);
				MaxUV.Y = Max(Y,MaxUV.Y);
			}
		}
	}

	if (bFoundNode)
	{
		FLOAT Scale = Surf.ShadowMapScale * QualityScale;
#if UE3_RETAIL_TD
		const INT MinResolution = 2;
#else
		const INT MinResolution = 4;
		MinUV.X = (FLOAT)appFloor(MinUV.X / Scale) * Scale;
		MinUV.Y = (FLOAT)appFloor(MinUV.Y / Scale) * Scale;
		MaxUV.X = (FLOAT)appCeil(MaxUV.X / Scale) * Scale;
		MaxUV.Y = (FLOAT)appCeil(MaxUV.Y / Scale) * Scale;
#endif
		const INT MaxResolution = 1024;
		Width = Clamp(appCeil((MaxUV.X - MinUV.X) / Scale),MinResolution,MaxResolution);
		Height = Clamp(appCeil((MaxUV.Y - MinUV.Y) / Scale),MinResolution,MaxResolution);
		WorldToMap = FMatrix(
			FPlane(MapX.X / (MaxUV.X - MinUV.X),	MapY.X / (MaxUV.Y - MinUV.Y),	Surf.Plane.X,	0),
			FPlane(MapX.Y / (MaxUV.X - MinUV.X),	MapY.Y / (MaxUV.Y - MinUV.Y),	Surf.Plane.Y,	0),
			FPlane(MapX.Z / (MaxUV.X - MinUV.X),	MapY.Z / (MaxUV.Y - MinUV.Y),	Surf.Plane.Z,	0),
			FPlane(-MinUV.X / (MaxUV.X - MinUV.X),	-MinUV.Y / (MaxUV.Y - MinUV.Y),	-Surf.Plane.W,	1)
			);
#if UE3_RETAIL_TD
		WorldToMap = WorldToMap * FScaleMatrix(FVector(FLOAT(Width - 1) / Width, FLOAT(Height - 1) / Height, 1.f));
#endif
	}
	else
	{
		Width = 0;
		Height = 0;
		WorldToMap = FMatrix::Identity;
	}
}

/**
 * Returns the lightmap resolution used for this primivite instnace in the case of it supporting texture light/ shadow maps.
 * 0 if not supported or no static shadowing.
 *
 * @param	Width	[out]	Width of light/shadow map
 * @param	Height	[out]	Height of light/shadow map
 *
 * @return	UBOOL			TRUE if LightMap values are padded, FALSE if not
 */
UBOOL UModelComponent::GetLightMapResolution( INT& Width, INT& Height ) const
{
	INT LightMapArea = 0;
	for(INT SurfaceIndex = 0;SurfaceIndex < Model->Surfs.Num();SurfaceIndex++)
	{
		INT SizeX;
		INT SizeY;
		FMatrix WorldToMap;
		GetSurfaceLightMapResolution(SurfaceIndex, 1, SizeX, SizeY, WorldToMap);
		LightMapArea += SizeX * SizeY;
	}

	Width = appTrunc( appSqrt( LightMapArea ) );
	Height = Width;
	return FALSE;
}

/**
 *	Returns the static lightmap resolution used for this primitive.
 *	0 if not supported or no static shadowing.
 *
 * @return	INT		The StaticLightmapResolution for the component
 */
INT UModelComponent::GetStaticLightMapResolution() const
{
	INT Width;
	INT Height;
	GetLightMapResolution(Width, Height);

	return Max<INT>(Width, Height);
}

/**
 * Returns the light and shadow map memory for this primite in its out variables.
 *
 * Shadow map memory usage is per light whereof lightmap data is independent of number of lights, assuming at least one.
 *
 * @param [out] LightMapMemoryUsage		Memory usage in bytes for light map (either texel or vertex) data
 * @param [out]	ShadowMapMemoryUsage	Memory usage in bytes for shadow map (either texel or vertex) data
 */
void UModelComponent::GetLightAndShadowMapMemoryUsage( INT& LightMapMemoryUsage, INT& ShadowMapMemoryUsage ) const
{
	INT LightMapWidth	= 0;
	INT LightMapHeight	= 0;
	GetLightMapResolution( LightMapWidth, LightMapHeight );
	
#if UE3_RETAIL_TD
	const FLOAT Area = FLOAT(LightMapWidth) * LightMapHeight;
	const INT Coefficients = GSystemSettings.bAllowDirectionalLightMaps ? NUM_DIRECTIONAL_LIGHTMAP_COEF : NUM_SIMPLE_LIGHTMAP_COEF;
	ShadowMapMemoryUsage = appTrunc(Area * 1.33f);
	LightMapMemoryUsage = appTrunc(Coefficients * Area * 0.665f);
#else
	// Stored in texture.
	const FLOAT MIP_FACTOR = 1.33f;
	ShadowMapMemoryUsage	= appTrunc( MIP_FACTOR * LightMapWidth * LightMapHeight ); // G8
	const UINT NumLightMapCoefficients = GSystemSettings.bAllowDirectionalLightMaps ? NUM_DIRECTIONAL_LIGHTMAP_COEF : NUM_SIMPLE_LIGHTMAP_COEF;
	LightMapMemoryUsage		= appTrunc( NumLightMapCoefficients * MIP_FACTOR * LightMapWidth * LightMapHeight / 2 ); // DXT1
#endif
}

void UModelComponent::GetStaticTriangles(FPrimitiveTriangleDefinitionInterface* PTDI) const
{
	for(INT IndirectNodeIndex = 0;IndirectNodeIndex < Nodes.Num();IndirectNodeIndex++)
	{
		const INT NodeIndex = Nodes(IndirectNodeIndex);
		const FBspNode& Node = Model->Nodes(NodeIndex);
		const FBspSurf& Surf = Model->Surfs(Node.iSurf);

		// Set up the node's vertices.
		TArray<FPrimitiveTriangleVertex> Vertices;
		Vertices.Empty(Node.NumVertices);
		for(INT VertexIndex = 0;VertexIndex < Node.NumVertices;VertexIndex++)
		{
			const FVert& Vert = Model->Verts(Node.iVertPool + VertexIndex);
			FPrimitiveTriangleVertex* Vertex = new(Vertices) FPrimitiveTriangleVertex();

			Vertex->WorldPosition = Model->Points(Vert.pVertex);

			// Use the texture coordinates and normal to create an orthonormal tangent basis.
			Vertex->WorldTangentX = Model->Vectors(Surf.vTextureU);
			Vertex->WorldTangentY = Model->Vectors(Surf.vTextureV);
			Vertex->WorldTangentZ = Model->Vectors(Surf.vNormal);
			CreateOrthonormalBasis(Vertex->WorldTangentX,Vertex->WorldTangentY,Vertex->WorldTangentZ);
		}

		// Triangulate the BSP node.
		for(INT LeadingVertexIndex = 2;LeadingVertexIndex < Vertices.Num();LeadingVertexIndex++)
		{
			PTDI->DefineTriangle(
				Vertices(0),
				Vertices(LeadingVertexIndex - 1),
				Vertices(LeadingVertexIndex)
				);
		}
	}
}

void UModelComponent::GetStreamingTextureInfo(TArray<FStreamingTexturePrimitiveInfo>& OutStreamingTextures) const
{
	if( Model )
	{
		// Build a map from surface indices to node indices for nodes in this component.
		TMultiMap<INT,INT> SurfToNodeMap;
		for(INT NodeIndex = 0;NodeIndex < Nodes.Num();NodeIndex++)
		{
			const FBspNode& Node = Model->Nodes(Nodes(NodeIndex));
			SurfToNodeMap.Add(Node.iSurf,Nodes(NodeIndex));
		}

		TArray<INT> SurfaceNodes;
		TArray<FVector> SurfaceVertices;
		for(INT SurfaceIndex = 0;SurfaceIndex < Model->Surfs.Num();SurfaceIndex++)
		{
			// Check if the surface has nodes in this component.
			SurfaceNodes.Reset();
			SurfToNodeMap.MultiFind(SurfaceIndex,SurfaceNodes);
			if(SurfaceNodes.Num())
			{
				const FBspSurf& Surf = Model->Surfs(SurfaceIndex);

				// Compute a bounding sphere for the surface's nodes.
				SurfaceVertices.Reset();
				for(INT NodeIndex = 0;NodeIndex < SurfaceNodes.Num();NodeIndex++)
				{
					const FBspNode& Node = Model->Nodes(SurfaceNodes(NodeIndex));
					for(INT VertexIndex = 0;VertexIndex < Node.NumVertices;VertexIndex++)
					{
						const FVector WorldVertex = LocalToWorld.TransformFVector(Model->Points(Model->Verts(Node.iVertPool + VertexIndex).pVertex));
						SurfaceVertices.AddItem(WorldVertex);
					}
				}
				const FSphere SurfaceBoundingSphere(&SurfaceVertices(0),SurfaceVertices.Num());

				// Compute the surface's texture scaling factor.
				// WRH - 2007/08/31 - This 128 value should be made a global to be used by all BspTexel calculations
				const FLOAT BspTexelsPerNormalizedTexel = 128.0f; // Bsp texel coordinates are in 0..128 range
				const FLOAT WorldUnitsPerBspTexel = Max( Model->Vectors(Surf.vTextureU).Size(), Model->Vectors(Surf.vTextureV).Size() );
				const FLOAT TexelFactor = BspTexelsPerNormalizedTexel / WorldUnitsPerBspTexel;

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
				if (IsRetailLightMapStreamingEnabled())
				{
					for (INT NodeIndex = 0; NodeIndex < SurfaceNodes.Num(); ++NodeIndex)
					{
						const INT ModelNodeIndex = SurfaceNodes(NodeIndex);
						if (!Model->Nodes.IsValidIndex(ModelNodeIndex))
						{
							continue;
						}

						const INT ElementIndex = Model->Nodes(ModelNodeIndex).ComponentElementIndex;
						if (!Elements.IsValidIndex(ElementIndex) || !Elements(ElementIndex).LightMap)
						{
							continue;
						}
						FLightMap2D* LightMap = Elements(ElementIndex).LightMap->GetLightMap2D();
						if (!LightMap)
						{
							continue;
						}

						const FVector2D& UVScale = LightMap->GetCoordinateScale();
						const FLOAT MinUVScale = Min(UVScale.X, UVScale.Y);
						const FLOAT LightMapTexelFactor = (TexelFactor / (MinUVScale > 0.f ? MinUVScale : 1.f)) * 0.5f;
						for (UINT BasisIndex = 0; BasisIndex < NUM_DIRECTIONAL_LIGHTMAP_COEF; ++BasisIndex)
						{
							UTexture2D* Texture = LightMap->GetTexture(BasisIndex);
							if (Texture)
							{
								FStreamingTexturePrimitiveInfo& Info = *new(OutStreamingTextures) FStreamingTexturePrimitiveInfo;
								Info.Texture = Texture;
								Info.Bounds = SurfaceBoundingSphere;
								Info.TexelFactor = LightMapTexelFactor;
							}
						}
					}
				}
#endif

				// Determine the material applied to the surface.
				UMaterialInterface* Material = Surf.Material;
				if(!Material)
				{
					Material = GEngine->DefaultMaterial;
				}

				// Enumerate the textures used by the surface's material.
				TArray<UTexture*> Textures;
				
#if UE3_RETAIL_TD
				Material->GetUsedTextures(Textures, TRUE);
#else
				Material->GetUsedTextures(Textures, MSQ_UNSPECIFIED, TRUE);
#endif

				// Add each texture to the output with the appropriate parameters.
				for(INT TextureIndex = 0;TextureIndex < Textures.Num();TextureIndex++)
				{
					FStreamingTexturePrimitiveInfo& StreamingTexture = *new(OutStreamingTextures) FStreamingTexturePrimitiveInfo;
					StreamingTexture.Bounds = SurfaceBoundingSphere;
					StreamingTexture.TexelFactor = TexelFactor;
					StreamingTexture.Texture = Textures(TextureIndex);
				}
			}
		}
	}
}

/**
 *	Generate the Elements array.
 *
 *	@param	bBuildRenderData	If TRUE, build render data after generating the elements.
 *
 *	@return	UBOOL				TRUE if successful, FALSE if not.
 */
UBOOL UModelComponent::GenerateElements(UBOOL bBuildRenderData)
{
	Elements.Empty();
#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
	if (GIsEditor == FALSE)
#endif
	{
		TMap<UMaterialInterface*,FModelElement*> MaterialToElementMap;

		// Find the BSP nodes which are in this component's zone.
		for(INT NodeIndex = 0;NodeIndex < Nodes.Num();NodeIndex++)
		{
			FBspNode& Node = Model->Nodes(Nodes(NodeIndex));
			FBspSurf& Surf = Model->Surfs(Node.iSurf);

			// Find an element with the same material as this node.
			FModelElement* Element = MaterialToElementMap.FindRef(Surf.Material);
			if(!Element)
			{
				// If there's no matching element, create a new element.
				Element = MaterialToElementMap.Set(Surf.Material,new(Elements) FModelElement(this,Surf.Material));
			}

			// Add the node to the element.
			Element->Nodes.AddItem(Nodes(NodeIndex));
		}
	}
#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
	else
	{
		typedef TMap<UMaterialInterface*,FModelElement*> TMaterialElementMap;
		typedef TMap<DWORD,TMaterialElementMap*> TResolutionToMaterialElementMap;
		TMap<FNodeGroup*,TResolutionToMaterialElementMap*> NodeGroupToResolutionToMaterialElementMap;

		// Find the BSP nodes which are in this component's zone.
		for (INT NodeIndex = 0;NodeIndex < Nodes.Num();NodeIndex++)
		{
			FBspNode& Node = Model->Nodes(Nodes(NodeIndex));
			FBspSurf& Surf = Model->Surfs(Node.iSurf);

			// Find the node group it belong to
			FNodeGroup* FoundNodeGroup = NULL;
			// find the NodeGroup that this node went into, and get all of its node
			for (TMap<INT, FNodeGroup*>::TIterator It(Model->NodeGroups); It && (FoundNodeGroup == NULL); ++It)
			{
				FNodeGroup* NodeGroup = It.Value();
				for (INT InnerNodeIdx = 0; InnerNodeIdx < NodeGroup->Nodes.Num(); InnerNodeIdx++)
				{
					if (NodeGroup->Nodes(InnerNodeIdx) == Nodes(NodeIndex))
					{
						FoundNodeGroup = NodeGroup;
						break;
					}
				}
			}

			TResolutionToMaterialElementMap* ResToMaterialElementMap = NodeGroupToResolutionToMaterialElementMap.FindRef(FoundNodeGroup);
			if (!ResToMaterialElementMap)
			{
				TResolutionToMaterialElementMap* TempResToMaterialElementMap = new TResolutionToMaterialElementMap();
				NodeGroupToResolutionToMaterialElementMap.Set(FoundNodeGroup, TempResToMaterialElementMap);
				ResToMaterialElementMap = NodeGroupToResolutionToMaterialElementMap.FindRef(FoundNodeGroup);
				check(ResToMaterialElementMap);
			}

			// Find an element with the same material as this node.
			DWORD ResValue = appTrunc(Surf.ShadowMapScale);
			TMap<UMaterialInterface*,FModelElement*>* MaterialElementMap = ResToMaterialElementMap->FindRef(ResValue);
			if (!MaterialElementMap)
			{
				TMap<UMaterialInterface*,FModelElement*>* TempMap = new TMap<UMaterialInterface*,FModelElement*>();
				ResToMaterialElementMap->Set(ResValue, TempMap);
				MaterialElementMap = ResToMaterialElementMap->FindRef(ResValue);
				check(MaterialElementMap);
			}

			FModelElement* Element = MaterialElementMap->FindRef(Surf.Material);
			if (!Element)
			{
				// If there's no matching element, create a new element.
				Element = MaterialElementMap->Set(Surf.Material,new(Elements) FModelElement(this,Surf.Material));
			}
			check(Element);

			// Add the node to the element.
			Element->Nodes.AddItem(Nodes(NodeIndex));
		}
	}

#endif

	if (bBuildRenderData == TRUE)
	{
		BuildRenderData();
	}

	return TRUE;
}

/**
 *  Retrieve various actor metrics depending on the provided type.  All of
 *  these will total the values for this component.
 *
 *  @param MetricsType The type of metric to calculate.
 *
 *  METRICS_VERTS    - Get the number of vertices.
 *  METRICS_TRIS     - Get the number of triangles.
 *  METRICS_SECTIONS - Get the number of sections.
 *
 *  @return INT The total of the given type for this actor.
 */
INT UModelComponent::GetActorMetrics(EActorMetricsType MetricsType)
{
	if(GetModel() != NULL)
	{
		if(MetricsType == METRICS_VERTS)
		{
			return GetModel()->NumUniqueVertices;
		}
		else if(MetricsType == METRICS_TRIS)
		{
			UModel* Model(GetModel());
			INT TotalCount(0);

			for(INT PolyIndex(0); PolyIndex < Model->Polys->Element.Num(); ++PolyIndex)
			{
				TotalCount += Model->Polys->Element(PolyIndex).Vertices.Num()-2;
			}

			return TotalCount;
		}
	}

	return 0;
}
