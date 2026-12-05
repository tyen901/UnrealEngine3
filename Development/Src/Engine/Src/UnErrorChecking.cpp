/*
UnErrorChecking.cpp
Actor Error checking functions
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "EnginePhysicsClasses.h"
#if WITH_EDITOR && !UE3_RETAIL_TD
#include "EngineSequenceClassesProfile.h"
#include "EngineAIClasses.h"
#include "UnEdTran.h"
#endif

#if WITH_EDITOR || UE3_RETAIL_TD
/**
 * Special archive for finding references from a map to objects contained within an editor-only package.
 */
class FEditorContentReferencersArchive : public FArchive
{
public:
	FEditorContentReferencersArchive( const TArray<UPackage*>& inEditorContentPackages )
	: EditorContentPackages(inEditorContentPackages)
	{
		ArIsObjectReferenceCollector = TRUE;
		ArIsPersistent = TRUE;
		ArIgnoreClassRef = TRUE;
	}

	/** 
	 * UObject serialize operator implementation
	 *
	 * @param Object	reference to Object reference
	 * @return reference to instance of this class
	 */
	FArchive& operator<<( UObject*& Object )
	{
		// Avoid duplicate entries.
		if ( Object != NULL && !SerializedObjects.HasKey(Object) )
		{
			SerializedObjects.AddItem(Object);
			if ( !Object->IsA(UField::StaticClass()) 
			&&	(Object->NeedsLoadForClient() || Object->NeedsLoadForServer()) )
			{
				if (EditorContentPackages.ContainsItem(Object->GetOutermost())
				&&	Object->GetOutermost() != Object )
				{
					ReferencedEditorOnlyObjects.AddItem(Object);
				}

				Object->Serialize(*this);
			}
		}
		
		return *this;
	}

	/** the list of objects within the editor-only packages that are referenced by this map */
	TLookupMap<UObject*> ReferencedEditorOnlyObjects;

protected:

	/** the list of packages that will not be loaded in-game */
	TArray<UPackage*> EditorContentPackages;

	/** prevents objects from being serialized more than once */
	TLookupMap<UObject*> SerializedObjects;
};

#endif

#if WITH_EDITOR && !UE3_RETAIL_TD
void AWorldInfo::CheckForErrors()
{
	Super::CheckForErrors();

	if ( GWorld->GetWorldInfo() != this )
	{
		GWarn->MapCheck_Add( MCTYPE_WARNING, this, *FString( LocalizeUnrealEd( "MapCheck_Message_DuplicateLevelInfo" ) ), TEXT( "DuplicateLevelInfo" ) );
	}
	else
	{
		if ( !bPathsRebuilt )
		{
			// Don't specify a pointer to this actor when simply warning about paths needing a rebuild.
			GWarn->MapCheck_Add( MCTYPE_ERROR, NULL, *FString( LocalizeUnrealEd( "MapCheck_Message_RebuildPaths" ) ), TEXT( "RebuildPaths" ) );
		}
	}

	if( bMapNeedsLightingFullyRebuilt == TRUE )
	{
		GWarn->MapCheck_Add( MCTYPE_ERROR, this, *FString( LocalizeUnrealEd( "MapCheck_Message_RebuildLighting" ) ), TEXT( "RebuildLighting" ) );
	}
	else if( LevelLightingQuality != Quality_Production )
	{
		GWarn->MapCheck_Add( MCTYPE_WARNING, this, *FString( LocalizeUnrealEd( "MapCheck_Message_ProductionLighting" ) ), TEXT( "ProductionLighting" ) );
	}

	if( bMapHasMultipleDominantLightsAffectingOnePrimitive == TRUE )
	{
		GWarn->MapCheck_Add( MCTYPE_ERROR, this, *FString( LocalizeUnrealEd( "MapCheck_Message_MultipleDominantLights" ) ), TEXT( "MultipleDominantLights" ) );
	}

	// pass to MapInfo
	if (MyMapInfo != NULL)
	{
		MyMapInfo->CheckForErrors();
	}

	// Warn about KillZ not being overridden for this map.
	if( KillZ == GetDefault<AWorldInfo>()->KillZ )
	{
		GWarn->MapCheck_Add( MCTYPE_WARNING, this, *FString( LocalizeUnrealEd( "MapCheck_Message_NoKillZ" ) ), TEXT( "NoKillZ" ) );
	}

	for ( INT LevelIndex = 0; LevelIndex < GWorld->Levels.Num(); LevelIndex++ )
	{
		USequence* LevelSequence = GWorld->Levels(LevelIndex)->GetGameSequence();
		if ( LevelSequence != NULL )
		{
			LevelSequence->CheckForErrors();
		}
	}

#if USE_MASSIVE_LOD
	// look for primitives that are LOD parents, but don't have MassiveLODDistance set (the LOD stuff hinges on MinDD)
	TArray<UPrimitiveComponent*> ParentsWithoutMassiveLODDistance;
	for (TObjectIterator<UPrimitiveComponent> It; It; ++It)
	{
		if (It->ReplacementPrimitive && It->ReplacementPrimitive->MassiveLODDistance == 0.0f)
		{
			ParentsWithoutMassiveLODDistance.AddUniqueItem(It->ReplacementPrimitive);
		}
	}

	// toss a map check warning for each unique one
	for (INT PrimIndex = 0; PrimIndex < ParentsWithoutMassiveLODDistance.Num(); PrimIndex++)
	{
		AActor* ParentActor = ParentsWithoutMassiveLODDistance(PrimIndex)->GetOwner();
		GWarn->MapCheck_Add( MCTYPE_WARNING, ParentActor, *FString( LocalizeUnrealEd( "MapCheck_Message_MassiveLODParenting" ) ), TEXT( "MassiveLODParenting" ) );
	}

#endif
}

#endif

#if WITH_EDITOR || UE3_RETAIL_TD
#if UE3_RETAIL_TD
#define ACTOR_MAP_CHECK_FORMAT(Key, RetailText, ...) FString::Printf(TEXT(RetailText), __VA_ARGS__)
#else
#define ACTOR_MAP_CHECK_FORMAT(Key, RetailText, ...) FString::Printf(LocalizeSecure(LocalizeUnrealEd(Key), __VA_ARGS__))
#endif

void AActor::CheckForDeprecated()
{
	if ( GetClass()->ClassFlags & CLASS_Deprecated )
	{
		GWarn->MapCheck_Add( MCTYPE_WARNING, this, *ACTOR_MAP_CHECK_FORMAT( "MapCheck_Message_ActorIsObselete_Deprecated", "%s is obsolete and must be removed! (Class is deprecated)", *GetName() ), TEXT( "ActorIsObselete" ) );
	}

	if ( GetClass()->ClassFlags & CLASS_Abstract )
	{
		GWarn->MapCheck_Add( MCTYPE_WARNING, this, *ACTOR_MAP_CHECK_FORMAT( "MapCheck_Message_ActorIsObselete_Abstract", "%s is obsolete and must be removed! (Class is abstract)", *GetName() ), TEXT( "ActorIsObselete" ) );
	}
}

void AActor::CheckForErrors()
{
	if ( GetClass()->ClassFlags & CLASS_Deprecated )
	{
		GWarn->MapCheck_Add( MCTYPE_WARNING, this, *ACTOR_MAP_CHECK_FORMAT( "MapCheck_Message_ActorIsObselete_Deprecated", "%s is obsolete and must be removed! (Class is deprecated)", *GetName() ), TEXT( "ActorIsObselete" ) );
		return;
	}
	if ( GetClass()->ClassFlags & CLASS_Abstract )
	{
		GWarn->MapCheck_Add( MCTYPE_WARNING, this, *ACTOR_MAP_CHECK_FORMAT( "MapCheck_Message_ActorIsObselete_Abstract", "%s is obsolete and must be removed! (Class is abstract)", *GetName() ), TEXT( "ActorIsObselete" ) );
		return;
	}
	if ( GetClass()->GetDefaultActor()->bStatic && !bStatic )
	{
		GWarn->MapCheck_Add( MCTYPE_WARNING, this, *ACTOR_MAP_CHECK_FORMAT( "MapCheck_Message_StaticFalse", "%s bStatic false, but is bStatic by default - map will fail in netplay", *GetName() ), TEXT( "StaticFalse" ) );
	}
	if ( GetClass()->GetDefaultActor()->bNoDelete && !bNoDelete )
	{	
		GWarn->MapCheck_Add( MCTYPE_WARNING, this, *ACTOR_MAP_CHECK_FORMAT( "MapCheck_Message_NoDeleteFalse", "%s bNoDelete false, but is bNoDelete by default - map will fail in netplay", *GetName() ), TEXT( "NoDeleteFalse" ) );
	}
	if( bStatic && Physics != PHYS_None)
	{
		GWarn->MapCheck_Add( MCTYPE_WARNING, this, *ACTOR_MAP_CHECK_FORMAT( "MapCheck_Message_StaticPhysNone", "%s bStatic true, but has Physics set to something other than PHYS_None!", *GetName() ), TEXT( "StaticPhysNone" ) );
	}
	if( appIsNearlyZero( DrawScale * DrawScale3D.X * DrawScale3D.Y * DrawScale3D.Z ) )
	{
#if UE3_RETAIL_TD
		const MapCheckType Severity = MCTYPE_WARNING;
#else
		const MapCheckType Severity = MCTYPE_ERROR;
#endif
		GWarn->MapCheck_Add( Severity, this, *ACTOR_MAP_CHECK_FORMAT( "MapCheck_Message_InvalidDrawscale", "%s has invalid DrawScale/ DrawScale3D", *GetName() ), TEXT( "InvalidDrawscale" ) );
	}

	// Route error checking to components.
	for ( INT ComponentIndex = 0 ; ComponentIndex < Components.Num() ; ++ComponentIndex )
	{
		UActorComponent* ActorComponent = Components( ComponentIndex );
		if (ActorComponent != NULL)
		{
			ActorComponent->CheckForErrors();
		}
	}

	if( Physics == PHYS_RigidBody && !CollisionComponent && !IsA(ARB_ConstraintActor::StaticClass()) )
	{
		GWarn->MapCheck_Add( MCTYPE_WARNING, this, *ACTOR_MAP_CHECK_FORMAT( "MapCheck_Message_PhysRigidBodyNoCollisionComp", "%s is set to PHYS_RigidBody but has no CollisionComponent", *GetName() ), TEXT( "PhysRigidBodyNoCollisionComp" ) );
	}
#if UE3_RETAIL_TD && WITH_NOVODEX
	if (Physics == PHYS_RigidBody)
	{
		if (UStaticMeshComponent* Mesh = Cast<UStaticMeshComponent>(CollisionComponent))
		{
			if (!Mesh->BodyInstance || !Mesh->BodyInstance->GetNxActor())
			{
				const FString MeshName = Mesh->StaticMesh
					? Mesh->StaticMesh->GetFullName()
					: FString(TEXT("None"));
				GWarn->MapCheck_Add(MCTYPE_WARNING, this, *FString::Printf(
					TEXT("Invalid or Missing BodyInstance in CollisionComponent. (check to make certain your object actually has a collision volume) for: %s  CollisionComp: %s"),
					*GetName(), *MeshName), TEXT(""));
			}
		}
	}
#endif
}

void APhysicsVolume::CheckForErrors()
{
	Super::CheckForErrors();

	// @FIXME - temporary check for old placeable water volumes
	if ( bWaterVolume && ((GetClass()->ClassFlags & CLASS_Placeable) == 0) )
	{
		GWarn->MapCheck_Add( MCTYPE_WARNING, this, *ACTOR_MAP_CHECK_FORMAT( "MapCheck_Message_NotPlaceable", "%s is not placeable and should be removed!!!", *GetName() ), TEXT( "NotPlaceable" ) );
	}
	if ( bPainCausing && !DamageType )
	{
		GWarn->MapCheck_Add( MCTYPE_WARNING, this, *ACTOR_MAP_CHECK_FORMAT( "MapCheck_Message_NoDamageType", "%s causes damage, but has no damagetype defined.", *GetName() ), TEXT( "NoDamageType" ) );
	}
}

void ANote::CheckForErrors()
{
	Super::CheckForErrors();

#if !UE3_RETAIL_TD
	if (!Text.Len())
	{
		return;
	}
#endif
	GWarn->MapCheck_Add(MCTYPE_NOTE, this, *Text, TEXT(""));
}

#undef ACTOR_MAP_CHECK_FORMAT
#endif

#if UE3_RETAIL_TD
void AWorldInfo::CheckForErrors()
{
	Super::CheckForErrors();

	if (GWorld->GetWorldInfo() != this)
	{
		GWarn->MapCheck_Add(MCTYPE_WARNING, this, TEXT("Duplicate level info!"), TEXT("DuplicateLevelInfo"));
	}
	else if (!bPathsRebuilt)
	{
		GWarn->MapCheck_Add(MCTYPE_ERROR, NULL, TEXT("Paths need to be rebuilt!"), TEXT("RebuildPaths"));
	}

	if (bMapNeedsLightingFullyRebuilt)
	{
		GWarn->MapCheck_Add(MCTYPE_ERROR, this, TEXT("Maps need lighting rebuilt"), TEXT("RebuildLighting"));
	}

	if (MyMapInfo)
	{
		MyMapInfo->CheckForErrors();
	}

	TArray<FString> PackageNames;
	if (GConfig->GetArray(TEXT("Editor.EditorEngine"), TEXT("EditorOnlyContentPackages"), PackageNames, GEngineIni))
	{
		TArray<UPackage*> EditorContentPackages;
		for (INT Index = 0; Index < PackageNames.Num(); ++Index)
		{
			if (UPackage* Package = FindObject<UPackage>(NULL, *PackageNames(Index), TRUE))
			{
				EditorContentPackages.AddItem(Package);
			}
		}

		FEditorContentReferencersArchive Referencers(EditorContentPackages);
		Serialize(Referencers);
		const TArray<UObject*>& Objects = Referencers.ReferencedEditorOnlyObjects.GetUniqueElements();
		for (INT Index = 0; Index < Objects.Num(); ++Index)
		{
			UObject* Object = Objects(Index);
			const ULinkerLoad* Linker = Object->GetLinker();
			GWarn->MapCheck_Add(MCTYPE_ERROR, NULL, *FString::Printf(
				TEXT("References object contained in editor-only package '%s' (%s)"),
				*Object->GetFullName(), Linker ? *Linker->Filename : TEXT("Unknown")), TEXT(""));
		}
	}
}

void ANavigationPoint::CheckForErrors()
{
	Super::CheckForErrors();

	for (FActorIterator It; It; ++It)
	{
		ANavigationPoint* Other = Cast<ANavigationPoint>(*It);
		if (Other && Other != this && Other->NavGuid == NavGuid)
		{
			GWarn->MapCheck_Add(MCTYPE_ERROR, this, *FString::Printf(
				TEXT("Nav %s shares GUID with %s"), *GetName(), *Other->GetName()), TEXT("SamePathNodeGUID"));
		}
	}

	AWorldInfo* WorldInfo = GWorld->GetWorldInfo();
	if (!WorldInfo->bHasPathNodes)
	{
		return;
	}

	if (!CylinderComponent)
	{
		GWarn->MapCheck_Add(MCTYPE_ERROR, this,
			TEXT("NavigationPoint has NULL CylinderComponent - please delete!"), TEXT("CylinderComponentNull"));
	}

	if (!bDestinationOnly && !WorldInfo->bNoPathWarnings)
	{
		if (PathList.Num() == 0 && !IsA(ACoverLink::StaticClass()))
		{
			GWarn->MapCheck_Add(MCTYPE_WARNING, this, *FString::Printf(
				TEXT("No paths from %s"), *GetName()), TEXT("NoPathsFromPoint"));
		}
		else if (PathList.Num() == 1)
		{
			UReachSpec* Spec = PathList(0);
			ANavigationPoint* End = Spec && Spec->bSkipPrune ? (ANavigationPoint*)~Spec->End : NULL;
			if (End && End->PathList.Num() == 1)
			{
				UReachSpec* Back = End->PathList(0);
				if (Back && Back->bSkipPrune && ~Back->End == this)
				{
					GWarn->MapCheck_Add(MCTYPE_WARNING, this, *FString::Printf(
						TEXT("Only special action path to world: %s"), *End->GetName()), TEXT("OnlySpecialPathsFromPoint"));
				}
			}
		}
	}

	if (ExtraCost < 0)
	{
		GWarn->MapCheck_Add(MCTYPE_ERROR, this, TEXT("Extra Cost cannot be less than zero!"), TEXT("ExtraCostZero"));
	}
	if (Location.Z > WorldInfo->StallZ)
	{
		GWarn->MapCheck_Add(MCTYPE_WARNING, this, TEXT("NavigationPoint above level's StallZ!"), TEXT("NavPointAboveStallZ"));
	}
}

void AStaticMeshActor::CheckForErrors()
{
	Super::CheckForErrors();

	if (!StaticMeshComponent)
	{
		GWarn->MapCheck_Add(MCTYPE_WARNING, this, *FString::Printf(
			TEXT("%s : Static mesh actor has NULL StaticMeshComponent property - please delete!"), *GetName()),
			TEXT("StaticMeshComponent"));
		return;
	}

	UStaticMesh* Mesh = StaticMeshComponent->StaticMesh;
	if (!Mesh)
	{
		GWarn->MapCheck_Add(MCTYPE_WARNING, this, *FString::Printf(
			TEXT("%s : Static mesh actor has NULL StaticMesh property"), *GetName()), TEXT("StaticMeshNull"));
		return;
	}

	const FString ActorName = GetName();
	if (bForceSlowGIForAlpha)
	{
		GWarn->MapCheck_Add(MCTYPE_WARNING, this, *FString::Printf(
			TEXT("%s has bForceSlowGIForAlpha - is this intentional?"), *ActorName), TEXT(""));
	}
	if (!Mesh->UseSimpleRigidBodyCollision)
	{
		GWarn->MapCheck_Add(MCTYPE_WARNING, this, *FString::Printf(
			TEXT("Mesh of %s does not UseSimpleRigidBodyCollision"), *ActorName), TEXT(""));
	}
	if (!Mesh->UseSimpleBoxCollision)
	{
		GWarn->MapCheck_Add(MCTYPE_WARNING, this, *FString::Printf(
			TEXT("Mesh of %s does not UseSimpleBoxCollision"), *ActorName), TEXT(""));
	}
	if (!Mesh->UseSimpleLineCollision)
	{
		GWarn->MapCheck_Add(MCTYPE_WARNING, this, *FString::Printf(
			TEXT("Mesh of %s does not UseSimpleLineCollision"), *ActorName), TEXT(""));
	}

	if (Mesh->UseSimpleRigidBodyCollision && Mesh->BodySetup)
	{
		FKAggregateGeom& Geometry = Mesh->BodySetup->AggGeom;
		const INT ShapeCount = Geometry.GetElementCount();
		FMatrix Transform;
		FVector Scale;
		StaticMeshComponent->GetTransformAndScale(Transform, Scale);
		Scale *= U2PScale;

		if (ShapeCount == 0)
		{
			GWarn->MapCheck_Add(MCTYPE_WARNING, this, *FString::Printf(
				TEXT("%s has no geom (SMAC)"), *ActorName), TEXT(""));
		}
		if (StaticMeshComponent->BlockRigidBody && !Scale.IsUniform() && Geometry.ConvexElems.Num() == 0)
		{
			GWarn->MapCheck_Add(MCTYPE_WARNING, this, *FString::Printf(
				TEXT("%s has non-uniform scale (SMAC)"), *ActorName), TEXT(""));
		}

		INT DisabledShapeCount = 0;
		for (INT Index = 0; Index < Geometry.BoxElems.Num(); ++Index)
		{
			DisabledShapeCount += Geometry.BoxElems(Index).bNoRBCollision;
		}
		for (INT Index = 0; Index < Geometry.SphereElems.Num(); ++Index)
		{
			DisabledShapeCount += Geometry.SphereElems(Index).bNoRBCollision;
		}
		for (INT Index = 0; Index < Geometry.SphylElems.Num(); ++Index)
		{
			DisabledShapeCount += Geometry.SphylElems(Index).bNoRBCollision;
		}
		if (DisabledShapeCount == ShapeCount)
		{
			GWarn->MapCheck_Add(MCTYPE_WARNING, this, *FString::Printf(
				TEXT("%s has no shape (SMAC)"), *ActorName), TEXT(""));
		}
	}

	for (FActorIterator It; It; ++It)
	{
		AStaticMeshActor* Other = Cast<AStaticMeshActor>(*It);
		if (Other && Other != this && (Other->Location - Location).IsNearlyZero() &&
			Other->StaticMeshComponent && Other->StaticMeshComponent->StaticMesh == Mesh &&
			Other->Rotation == Rotation && Other->DrawScale3D == DrawScale3D)
		{
			GWarn->MapCheck_Add(MCTYPE_WARNING, this, *FString::Printf(
				TEXT("%s in same location as %s"), *ActorName, *Other->GetName()), TEXT(""));
		}
	}
}

void ABrush::CheckForErrors()
{
	Super::CheckForErrors();
	if (!BrushComponent)
	{
		GWarn->MapCheck_Add(MCTYPE_WARNING, this, *FString::Printf(
			TEXT("%s : Brush has NULL BrushComponent property - please delete!"), *GetName()),
			TEXT("BrushComponentNull"));
	}
	else if (Brush && !IsABuilderBrush() && !IsBrushShape())
	{
		for (INT Index = 0; Index < Brush->Polys->Element.Num(); ++Index)
		{
			if (!Brush->Polys->Element(Index).Material)
			{
				GWarn->MapCheck_Add(MCTYPE_WARNING, this, *FString::Printf(
					TEXT("%s : Brush has NULL material reference(s)"), *GetName()),
					TEXT("BrushNullMaterial"));
				break;
			}
		}

		for (INT Index = 0; Index < Brush->Polys->Element.Num(); ++Index)
		{
			const FPoly& Poly = Brush->Polys->Element(Index);
			for (INT Vertex = 0; Vertex < Poly.Vertices.Num(); ++Vertex)
			{
				if (Abs(FPlane(Poly.Vertices(0), Poly.Normal).PlaneDot(Poly.Vertices(Vertex))) > THRESH_POINT_ON_PLANE)
				{
					GWarn->MapCheck_Add(MCTYPE_WARNING, this, *FString::Printf(
						TEXT("%s : Brush has non-coplanar polygons"), *GetName()),
						TEXT("NonCoPlanarPolys"));
					return;
				}
			}
		}
	}
}

void ADynamicSMActor::CheckForErrors()
{
	Super::CheckForErrors();
	if (!StaticMeshComponent)
	{
		GWarn->MapCheck_Add(MCTYPE_WARNING, this, *FString::Printf(
			TEXT("%s : DynamicSMActor has NULL StaticMeshComponent property - please delete!"), *GetName()),
			TEXT("DynamicStaticMeshComponent"));
	}
	else if (!StaticMeshComponent->StaticMesh)
	{
		GWarn->MapCheck_Add(MCTYPE_WARNING, this, *FString::Printf(
			TEXT("%s : DynamicSMActor has a StaticMeshComponent with NULL StaticMesh property"), *GetName()),
			TEXT("DynamicStaticMeshNull"));
	}
}

void ALevelStreamingVolume::CheckForErrors()
{
	Super::CheckForErrors();
	if (GetLevel() != GWorld->PersistentLevel)
	{
		GWarn->MapCheck_Add(MCTYPE_WARNING, this,
			TEXT("LevelStreamingVolume is not in the persistent level - please delete"),
			TEXT("LevelStreamingVolume"));
	}
}

void ALight::CheckForErrors()
{
	Super::CheckForErrors();
	if (!LightComponent)
	{
		GWarn->MapCheck_Add(MCTYPE_WARNING, this, *FString::Printf(
			TEXT("%s : Light actor has NULL LightComponent property - please delete!"), *GetName()),
			TEXT("LightComponentNull"));
		return;
	}

	const TCHAR* LightKind = bMovable ? TEXT("Movable") : (IsToggleable() ? TEXT("Togglable") : NULL);
	const TCHAR* ShadowFlag = LightComponent->CastDynamicShadows ? TEXT("CastDynamicShadows") :
		(LightComponent->CastShadows ? TEXT("CastShadows") :
			(LightComponent->CastStaticShadows ? TEXT("CastStaticShadows") : NULL));
	if (LightKind && ShadowFlag)
	{
		GWarn->MapCheck_Add(MCTYPE_WARNING, this, *FString::Printf(
			TEXT("%s : Light actor is %s but LightComponent has %s - this generates shadow maps!"),
			*GetName(), LightKind, ShadowFlag), TEXT("MovableToggleableLightCauseShadowMaps"));
	}
}

void APortalTeleporter::CheckForErrors()
{
	Super::CheckForErrors();
	if (!Cast<USceneCapturePortalComponent>(SceneCapture))
	{
		GWarn->MapCheck_Add(MCTYPE_WARNING, this, TEXT("No or invalid scene capture component - please delete"),
			TEXT("InvalidSceneCaptureComponent"));
	}
	if (!SisterPortal)
	{
		GWarn->MapCheck_Add(MCTYPE_WARNING, this, TEXT("No SisterPortal"), TEXT(""));
	}
}

void ADynamicBlockingVolume::CheckForErrors()
{
	Super::CheckForErrors();
	if (CollisionComponent && CollisionComponent->BlockRigidBody &&
		!(bCollideActors && bBlockActors && CollisionComponent->CollideActors &&
			CollisionComponent->BlockActors && CollisionComponent->BlockNonZeroExtent))
	{
		GWarn->MapCheck_Add(MCTYPE_WARNING, this,
			TEXT("DynamicBlockingVolume does not block players but does block ragdolls (BlockRigidBody is TRUE)."),
			TEXT("DynamicBVNotPlayerButRB"));
	}
}

#elif WITH_EDITOR
void ABrush::CheckForErrors()
{
	Super::CheckForErrors();

	if( !BrushComponent )
	{
		GWarn->MapCheck_Add( MCTYPE_WARNING, this, *FString::Printf( LocalizeSecure( LocalizeUnrealEd( "MapCheck_Message_BrushComponentNull" ), *GetName() ) ), TEXT( "BrushComponentNull" ) );
	}
	else
	{
		// NOTE : don't report NULL texture references on the builder brush - it doesn't matter there
		if( Brush && !this->IsABuilderBrush() && !IsBrushShape() )
		{
			// A brush without any polygons in it isn't useful.  Should be deleted.
			if( Brush->Polys->Element.Num() == 0 )
			{
				GWarn->MapCheck_Add( MCTYPE_WARNING, this, *FString::Printf( LocalizeSecure( LocalizeUnrealEd( "MapCheck_Message_BrushZeroPolygons" ), *GetName() ) ), TEXT( "BrushZeroPolygons" ) );
			}

			// Check for non-coplanar polygons.
			for( INT x = 0 ; x < Brush->Polys->Element.Num() ; ++x )
			{
				FPoly* Poly = &(Brush->Polys->Element(x));
				UBOOL	Coplanar = 1;

				for(INT VertexIndex = 0;VertexIndex < Poly->Vertices.Num();VertexIndex++)
				{
					if(Abs(FPlane(Poly->Vertices(0),Poly->Normal).PlaneDot(Poly->Vertices(VertexIndex))) > THRESH_POINT_ON_PLANE)
					{
						GWarn->MapCheck_Add( MCTYPE_WARNING, this, *FString::Printf( LocalizeSecure( LocalizeUnrealEd( "MapCheck_Message_NonCoPlanarPolys" ), *GetName() ) ), TEXT( "NonCoPlanarPolys" ) );
						Coplanar = 0;
						break;
					}
				}

				if(!Coplanar)
				{
					break;
				}
			}

			// check for planar brushes which might mess up collision
			if(Brush->Bounds.BoxExtent.Z < SMALL_NUMBER || Brush->Bounds.BoxExtent.Y < SMALL_NUMBER || Brush->Bounds.BoxExtent.X < SMALL_NUMBER)
			{
				GWarn->MapCheck_Add( MCTYPE_WARNING, this, *FString::Printf( LocalizeSecure( LocalizeUnrealEd( "MapCheck_Message_PlanarBrush" ), *GetName() ) ), TEXT( "PlanarBrush" ) );
			}
		}
	}
}

/**
 * Function that gets called from within Map_Check to allow this actor to check itself
 * for any potential errors and register them with map check dialog.
 */
void AVolume::CheckForErrors()
{
	Super::CheckForErrors();

	// The default physics volume can have zero area; it's extents aren't used, only the physics properties
	if (IsA(ADefaultPhysicsVolume::StaticClass()))
	{
		return;
	}

	if (CollisionComponent == NULL)
	{
		GWarn->MapCheck_Add( MCTYPE_WARNING, this, *FString::Printf( LocalizeSecure( LocalizeUnrealEd( "MapCheck_Message_VolumeActorCollisionComponentNULL" ), *GetName() ) ), TEXT( "VolumeActorCollisionComponentNULL" ) );
	}
	else
	{
		if (CollisionComponent->Bounds.SphereRadius <= SMALL_NUMBER)
		{
			GWarn->MapCheck_Add( MCTYPE_WARNING, this, *FString::Printf( LocalizeSecure( LocalizeUnrealEd( "MapCheck_Message_VolumeActorZeroRadius" ), *GetName() ) ), TEXT( "VolumeActorZeroRadius" ) );
		}
	}
}

/**
 * Function that gets called from within Map_Check to allow this actor to check itself
 * for any potential errors and register them with map check dialog.
 */
void AStaticMeshActor::CheckForErrors()
{
	Super::CheckForErrors();

	if( StaticMeshComponent == NULL )
	{
		GWarn->MapCheck_Add( MCTYPE_WARNING, this, *FString::Printf( LocalizeSecure( LocalizeUnrealEd( "MapCheck_Message_StaticMeshComponent" ), *GetName() ) ), TEXT( "StaticMeshComponent" ) );
	}
	else if( StaticMeshComponent->StaticMesh == NULL )
	{
		GWarn->MapCheck_Add( MCTYPE_WARNING, this, *FString::Printf( LocalizeSecure( LocalizeUnrealEd( "MapCheck_Message_StaticMeshNull" ), *GetName() ) ), TEXT( "StaticMeshNull" ) );
	}
	else
	{
		FMemMark Mark( GMainThreadMemStack );
		FCheckResult* ActorResult =
			GWorld->Hash->ActorRadiusCheck(
				GMainThreadMemStack,	// Memory stack
				Location,				// Location to test
				1.0f,					// Radius
				TRACE_Actors );			// Flags

		for( FCheckResult* HitResult = ActorResult ; HitResult ; HitResult = HitResult->GetNext() )
		{
			AActor* CurTouchingActor = HitResult->Actor;
			if( CurTouchingActor != NULL )
			{
				AStaticMeshActor *A = Cast<AStaticMeshActor>( CurTouchingActor );
				if ( A && (A != this) && (A->Location - Location).IsNearlyZero() && A->StaticMeshComponent 
					&& (A->StaticMeshComponent->StaticMesh == StaticMeshComponent->StaticMesh) && (A->Rotation == Rotation) 
					&&  ((A->DrawScale3D * A->DrawScale) == (DrawScale3D * DrawScale)) )
				{
					GWarn->MapCheck_Add( MCTYPE_WARNING, this, *FString::Printf( LocalizeSecure( LocalizeUnrealEd( "MapCheck_Message_SameLocation" ), *GetName(), *A->GetName() ) ), TEXT( "SameLocation" ) );
				}
			}
		}

		Mark.Pop();


		// If this mesh has overridden vertex colors, make sure that it matches up with the original mesh
		{
			for( INT CurLODIndex = 0; CurLODIndex < StaticMeshComponent->StaticMesh->LODModels.Num(); ++CurLODIndex )
			{
				// Make sure the color vertex buffer's vertex count matches the rest of the mesh!
				const FStaticMeshRenderData& LODRenderData = StaticMeshComponent->StaticMesh->LODModels( CurLODIndex );

				// We may not have cached any LODData for this particular LODModel yet, so make sure that
				// we're in bounds before accessing the current model's LOD info
				if( StaticMeshComponent->LODData.Num() > CurLODIndex )
				{
					const FStaticMeshComponentLODInfo& ComponentLODInfo = StaticMeshComponent->LODData( CurLODIndex );

					if( ComponentLODInfo.OverrideVertexColors &&
						ComponentLODInfo.OverrideVertexColors->GetNumVertices() != LODRenderData.NumVertices )
					{
						// Uh oh, looks like the original mesh was changed since this instance's vertex
						// colors were painted down
						GWarn->MapCheck_Add( MCTYPE_WARNING, this, *FString::Printf( LocalizeSecure( LocalizeUnrealEd( "MapCheck_Message_VertexColorsNotMatchOriginalMesh" ), *GetName(), CurLODIndex, *StaticMeshComponent->StaticMesh->GetName() ) ), TEXT( "VertexColorsNotMatchOriginalMesh" ) );
					}
				}
			}
		}
	}
}

/**
 * Function that gets called from within Map_Check to allow this actor to check itself
 * for any potential errors and register them with map check dialog.
 */
void ADynamicSMActor::CheckForErrors()
{
	Super::CheckForErrors();
	if( StaticMeshComponent == NULL )
	{
		GWarn->MapCheck_Add( MCTYPE_WARNING, this, *FString::Printf( LocalizeSecure( LocalizeUnrealEd( "MapCheck_Message_DynamicStaticMeshComponent" ), *GetName() ) ), TEXT( "DynamicStaticMeshComponent" ) );
	}
	else if( StaticMeshComponent->StaticMesh == NULL )
	{
		GWarn->MapCheck_Add( MCTYPE_WARNING, this, *FString::Printf( LocalizeSecure( LocalizeUnrealEd( "MapCheck_Message_DynamicStaticMeshNull" ), *GetName() ) ), TEXT( "DynamicStaticMeshNull" ) );
	}
}


void APawn::CheckForErrors()
{
	Super::CheckForErrors();
}

void ANavigationPoint::CheckForErrors()
{
	Super::CheckForErrors();

	// NOTE: Map_Check will test for navigation point GUID collisions itself, so we don't need to worry
	//   about that here.

	if( !GWorld->GetWorldInfo()->bHasPathNodes )
	{
		return;
	}

	if (CylinderComponent == NULL)
	{
		GWarn->MapCheck_Add( MCTYPE_WARNING, this, *FString::Printf( LocalizeSecure( LocalizeUnrealEd( "MapCheck_Message_CylinderComponentNull" ), *GetName() ) ), TEXT( "CylinderComponentNull" ) );
	}
	if ( !bDestinationOnly && !GWorld->GetWorldInfo()->bNoPathWarnings )
	{
		APylon* Py=NULL;
		FNavMeshPolyBase* Pol=NULL;
		if( PathList.Num() == 0 && !UNavigationHandle::GetPylonAndPolyFromActorPos(this,Py,Pol))
		{
			GWarn->MapCheck_Add( MCTYPE_WARNING, this, *FString::Printf( LocalizeSecure( LocalizeUnrealEd( "MapCheck_Message_NoPathsFromPoint" ), *GetName() ) ), TEXT( "NoPathsFromPoint" ) );
		}
		else 
		if( PathList.Num() == 1 )
		{
			UReachSpec* Spec = PathList(0);
			if( Spec && Spec->bSkipPrune )
			{
				ANavigationPoint* End = (ANavigationPoint*)~Spec->End;
				if( End && End->PathList.Num() == 1 )
				{
					UReachSpec* Back = End->PathList(0);
					if( Back && Back->bSkipPrune )
					{
						ANavigationPoint* Start = (ANavigationPoint*)~Back->End;
						if( Start && Start == this )
						{
							GWarn->MapCheck_Add( MCTYPE_WARNING, this, *FString::Printf( LocalizeSecure( LocalizeUnrealEd( "MapCheck_Message_OnlySpecialPathsFromPoint" ), *End->GetName() ) ), TEXT( "OnlySpecialPathsFromPoint" ) );
						}
					}
				}
			}
		}
	}
	if ( ExtraCost < 0 )
	{
		GWarn->MapCheck_Add( MCTYPE_ERROR, this, *FString( LocalizeUnrealEd( "MapCheck_Message_ExtraCostZero" ) ), TEXT( "ExtraCostZero" ) );
	}
	if ( Location.Z > GWorld->GetWorldInfo()->StallZ )
	{
		GWarn->MapCheck_Add( MCTYPE_WARNING, this, *FString( LocalizeUnrealEd( "MapCheck_Message_NavPointAboveStallZ" ) ), TEXT( "NavPointAboveStallZ" ) );
	}
}

void ALight::CheckForErrors()
{
	Super::CheckForErrors();
	if( LightComponent == NULL )
	{
		GWarn->MapCheck_Add( MCTYPE_WARNING, this, *FString::Printf( LocalizeSecure( LocalizeUnrealEd( "MapCheck_Message_LightComponentNull" ), *GetName() ) ), TEXT( "LightComponentNull" ) );
	}
}

void ADominantDirectionalLight::CheckForErrors()
{
	Super::CheckForErrors();

	if (LightComponent && LightComponent->bEnabled)
	{
		for( TObjectIterator<ADominantDirectionalLight> It; It; ++It )
		{
			ADominantDirectionalLight* CurrentLight = *It;
			if (CurrentLight != this 
				&& !CurrentLight->IsPendingKill()
				&& CurrentLight->LightComponent
				&& CurrentLight->LightComponent->bEnabled)
			{
				GWarn->MapCheck_Add( MCTYPE_ERROR, this, *FString( LocalizeUnrealEd( "MapCheck_Message_MultipleDominantDirectionalLights" ) ), TEXT( "MultipleDominantDirectionalLights" ) );
				break;
			}
		}
	}
}

void APortalTeleporter::CheckForErrors()
{
	Super::CheckForErrors();
	
	if (Cast<USceneCapturePortalComponent>(SceneCapture) == NULL)
	{
		GWarn->MapCheck_Add( MCTYPE_WARNING, this, *FString::Printf( LocalizeSecure( LocalizeUnrealEd( "MapCheck_Message_InvalidSceneCaptureComponent" ), *GetName() ) ), TEXT( "InvalidSceneCaptureComponent" ) );
	}

	if (SisterPortal == NULL)
	{
		GWarn->MapCheck_Add( MCTYPE_WARNING, this, *FString::Printf( LocalizeSecure( LocalizeUnrealEd( "MapCheck_Message_NoSisterPortal" ), *GetName() ) ), TEXT( "NoSisterPortal" ) );
	}
}

#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
void ALevelStreamingVolume::CheckForErrors()
{
	Super::CheckForErrors();

	// Streaming level volumes are not permitted outside the persistent level.
	if ( GetLevel() != GWorld->PersistentLevel )
	{
		GWarn->MapCheck_Add( MCTYPE_WARNING, this, *FString::Printf( LocalizeSecure( LocalizeUnrealEd( "MapCheck_Message_LevelStreamingVolume" ), *GetName() ) ), TEXT( "LevelStreamingVolume" ) );
	}

	// Warn if the volume has no streaming levels associated with it
	if ( StreamingLevels.Num() == 0 )
	{
		GWarn->MapCheck_Add( MCTYPE_WARNING, this, *FString::Printf( LocalizeSecure( LocalizeUnrealEd( "MapCheck_Message_NoLevelsAssociatedWithStreamingVolume" ), *GetName() ) ), TEXT( "NoLevelsAssociatedWithStreamingVolume" ) );
	}
}
#endif

/** Utility function that indicates whether this DynamicBlockingVolume is currently blocking the player. */
static UBOOL BlocksPlayer(ADynamicBlockingVolume* BV)
{
	if(BV->bCollideActors && BV->bBlockActors && BV->CollisionComponent && BV->CollisionComponent->CollideActors && BV->CollisionComponent->BlockActors && BV->CollisionComponent->BlockNonZeroExtent)
	{
		return TRUE;
	}

	return FALSE;
}

void ADynamicBlockingVolume::CheckForErrors()
{
	Super::CheckForErrors();

	// See if this volume is not blocking the player, but is blocking its physics (eg ragdoll).
	if(!BlocksPlayer(this) && CollisionComponent && CollisionComponent->BlockRigidBody)
	{
		GWarn->MapCheck_Add( MCTYPE_WARNING, this, *FString::Printf( LocalizeSecure( LocalizeUnrealEd( "MapCheck_Message_DynamicBVNotPlayerButRB" ), *GetName() ) ), TEXT( "DynamicBVNotPlayerButRB" ) );
	}
}

/*
 * Helper function to keep code clean
 * Returns true if an actor is referenced by anything not an Object Serializer, Level, Selection or Transaction buffer.
 */
UBOOL ActorIsReferenced( AActor* Actor )
{
	UBOOL bReferenced = FALSE;
	UObject* Referencer = NULL;
	TArray<FReferencerInformation> InternalReferencers;
	TArray<FReferencerInformation> ExternalReferencers;
	Actor->RetrieveReferencers(&InternalReferencers, &ExternalReferencers, TRUE);
	for(INT Idx = 0; Idx < ExternalReferencers.Num(); Idx++)
	{
		Referencer = ExternalReferencers(Idx).Referencer;
		bReferenced = !(Referencer->IsA(UObjectSerializer::StaticClass()) || Referencer->IsA(ULevel::StaticClass()) || Referencer->IsA( USelection::StaticClass() ) || Referencer->IsA( UTransBuffer::StaticClass() ) );
		if(bReferenced)
		{
			break;
		}
	}
	return bReferenced;
}

void ATrigger::CheckForErrors()
{
	Super::CheckForErrors();

	FCallbackQueryParameters Parms(NULL, CALLBACK_DoReferenceChecks);
	if( GCallbackQuery->Query(Parms) && !ActorIsReferenced(this) )
	{
		GWarn->MapCheck_Add(MCTYPE_WARNING, this, TEXT("Trigger is not referenced by anything, should be deleted."), TEXT( "UsingExternalObject" ) );
	}
}

#if !UE3_RETAIL_NATIVE_LOOKUP
void ATriggerVolume::CheckForErrors()
{
	Super::CheckForErrors();

	FCallbackQueryParameters Parms(NULL, CALLBACK_DoReferenceChecks);
	if( GCallbackQuery->Query(Parms) && !ActorIsReferenced(this) )
	{
		GWarn->MapCheck_Add(MCTYPE_WARNING, this, TEXT("TriggerVolume is not referenced by anything, should be deleted."), TEXT( "UsingExternalObject" ) );
	}
}
#endif
#endif

