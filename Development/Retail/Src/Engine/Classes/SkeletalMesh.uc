// Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.

class SkeletalMesh extends Object
	native(SkeletalMesh)
	noexport
	hidecategories(Object);

enum ClothBoneType
{
	CLOTHBONE_Fixed,
	CLOTHBONE_BreakableAttachment,
};

struct native ClothSpecialBoneInfo
{
	var() name BoneName;
	var() ClothBoneType BoneType;
	var const array<int> AttachedVertexIndices;
};

struct native SkeletalMeshLODInfo
{
	var() float DisplayFactor;
	var() float LODHysteresis;
	var() editfixedsize array<int> LODMaterialMap;
	var() editfixedsize array<bool> bEnableShadowCasting;
};

struct native BoneMirrorInfo
{
	var() int SourceIndex;
	var() EAxis BoneFlipAxis;
};

var const native BoxSphereBounds Bounds;
var() const native array<MaterialInterface> Materials;
var() const native vector Origin;
var() const native rotator RotOrigin;
// Serialized and owned by the native skeletal mesh archive.
var const native array<int> RefSkeleton;  // FMeshBone
var const native int SkeletalDepth;
var const native map{FName,INT} NameIndexMap;
var const native IndirectArray_Mirror LODModels;
var const native array<Matrix> RefBasesInvMatrix;

var() editfixedsize array<BoneMirrorInfo> SkelMirrorTable;
var() EAxis SkelMirrorAxis;
var() EAxis SkelMirrorFlipAxis;
var array<SkeletalMeshSocket> Sockets;
var() editfixedsize array<SkeletalMeshLODInfo> LODInfo;
var() array<name> PerPolyCollisionBones;
var() array<name> AddToParentPerPolyCollisionBone;
var const native array<int> PerPolyBoneKDOPs;  // FPerPolyBoneCollisionData
var() bool bPerPolyUseSoftWeighting;
var() bool bUseSimpleLineCollision;
var() bool bUseSimpleBoxCollision;
var() const bool bForceCPUSkinning;
var() const bool bUseFullPrecisionUVs;
var() FaceFXAsset FaceFXAsset;
var() editoronly PhysicsAsset BoundsPreviewAsset;
var() int LODBiasPC;
var() int LODBiasPS3;
var() int LODBiasXbox360;

var const native transient array<pointer> ClothMesh;
var const native transient array<float> ClothMeshScale;
var const array<int> ClothToGraphicsVertMap;
var const array<int> ClothWeldingMap;
var const int ClothWeldingDomain;
var const array<int> ClothWeldedIndices;
var(Cloth) const bool bForceNoWelding;
var const int NumFreeClothVerts;
var const array<int> ClothIndexBuffer;
var(Cloth) const array<name> ClothBones;
var(Cloth) const bool bEnableClothBendConstraints;
var(Cloth) const bool bEnableClothDamping;
var(Cloth) const bool bUseClothCOMDamping;
var(Cloth) const float ClothStretchStiffness;
var(Cloth) const float ClothBendStiffness;
var(Cloth) const float ClothDensity;
var(Cloth) const float ClothThickness;
var(Cloth) const float ClothDamping;
var(Cloth) const int ClothIterations;
var(Cloth) const float ClothFriction;
var(Cloth) const float ClothRelativeGridSpacing;
var(Cloth) const float ClothPressure;
var(Cloth) const float ClothCollisionResponseCoefficient;
var(Cloth) const float ClothAttachmentResponseCoefficient;
var(Cloth) const float ClothAttachmentTearFactor;
var(Cloth) const float ClothSleepLinearVelocity;
var(Cloth) const bool bEnableClothOrthoBendConstraints;
var(Cloth) const bool bEnableClothSelfCollision;
var(Cloth) const bool bEnableClothPressure;
var(Cloth) const bool bEnableClothTwoWayCollision;
var(Cloth) const array<ClothSpecialBoneInfo> ClothSpecialBones;
var(Cloth) const bool bEnableClothLineChecks;
var(Cloth) const bool bClothMetal;
var(Cloth) const float ClothMetalImpulseThreshold;
var(Cloth) const float ClothMetalPenetrationDepth;
var(Cloth) const float ClothMetalMaxDeformationDistance;
var(Cloth) const bool bEnableClothTearing;
var(Cloth) const float ClothTearFactor;
var(Cloth) const int ClothTearReserve;
var const native Map_Mirror ClothTornTriMap {TMap<QWORD,INT>};
var const native array<bool> GraphicsIndexIsCloth;
var const native transient int ReleaseResourcesFence;
var const Guid SkelMeshGUID;
var() editconst int NumUVSets;
var transient bool bDeferredProcessing;

defaultproperties
{
	SkelMirrorAxis=AXIS_X
	SkelMirrorFlipAxis=AXIS_Z
	bUseSimpleLineCollision=true
	bUseSimpleBoxCollision=true
	ClothStretchStiffness=1.0
	ClothBendStiffness=1.0
	ClothDensity=1.0
	ClothThickness=0.5
	ClothDamping=0.5
	ClothIterations=5
	ClothFriction=0.5
	ClothRelativeGridSpacing=1.0
	ClothPressure=1.0
	ClothCollisionResponseCoefficient=0.2
	ClothAttachmentResponseCoefficient=0.2
	ClothAttachmentTearFactor=1.5
	ClothSleepLinearVelocity=-1.0
	ClothMetalImpulseThreshold=10.0
	ClothTearFactor=3.5
	ClothTearReserve=128
}
