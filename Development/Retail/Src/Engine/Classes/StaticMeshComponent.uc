/**
 * Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
 */
class StaticMeshComponent extends MeshComponent
	native(Mesh)
	noexport
	hidecategories(Object)
	editinlinenew;

var int ForcedLodModel;
var int PreviousLODLevel;
var() const StaticMesh StaticMesh;
var() Color WireframeColor;
var() bool bIgnoreInstanceForTextureStreaming;
var() const bool bOverrideLightMapResolution;
var() const int OverriddenLightMapResolution;
var(AdvancedLighting) const int SubDivisionStepSize;
var(AdvancedLighting) const int MinSubDivisions;
var(AdvancedLighting) const int MaxSubDivisions;
var(AdvancedLighting) const bool bUseSubDivisions;
var const array<Guid> IrrelevantLights;

struct StaticMeshComponentLODInfo
{
	var const array<ShadowMap2D> ShadowMaps;
	var const array<Object> ShadowVertexBuffers;
	var native const pointer LightMap{FLightMap};
};

var native const array<StaticMeshComponentLODInfo> LODData;

simulated native final function bool SetStaticMesh(StaticMesh NewMesh);
simulated native final function DisableRBCollisionWithSMC(StaticMeshComponent OtherSMC, bool bDisabled);

defaultproperties
{
	WireframeColor=(R=0,G=255,B=255,A=255)
	bOverrideLightMapResolution=True
	SubDivisionStepSize=16
	MinSubDivisions=2
	MaxSubDivisions=8
	bUseSubDivisions=True
	bAcceptsDecals=True
	bUsePrecomputedShadows=True
	CollideActors=True
	BlockActors=True
	BlockZeroExtent=True
	BlockNonZeroExtent=True
	BlockRigidBody=True
	TickGroup=TG_PreAsyncWork
}
