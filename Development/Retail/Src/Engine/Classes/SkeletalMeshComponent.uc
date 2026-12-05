class SkeletalMeshComponent extends MeshComponent
	native(SkeletalMesh)
	noexport
	dependson(AnimNode)
	hidecategories(Object)
	config(Engine)
	editinlinenew;

enum ERootMotionMode
{
	RMM_Translate,
	RMM_Velocity,
	RMM_Ignore,
	RMM_Accel
};

enum ERootMotionRotationMode
{
	RMRM_Ignore,
	RMRM_RotateActor
};

enum EFaceFXBlendMode
{
	FXBM_Overwrite,
	FXBM_Additive
};

enum EFaceFXRegOp
{
	FXRO_Add,
	FXRO_Multiply,
	FXRO_Replace
};

struct ActiveMorph
{
	var MorphTarget Target;
	var float Weight;
};

struct Attachment
{
	var(Attachment) export editinline ActorComponent Component;
	var(Attachment) name BoneName;
	var(Attachment) Vector RelativeLocation;
	var(Attachment) Rotator RelativeRotation;
	var(Attachment) Vector RelativeScale;

	structdefaultproperties
	{
		RelativeScale=(X=1,Y=1,Z=1)
	}
};

var() SkeletalMesh SkeletalMesh;
var export editinline SkeletalMeshComponent AttachedToSkelComponent;
var Matrix LocalToLegRotatedWorld;
var bool bUseLegRotationHack1;
var() const AnimTree AnimTreeTemplate;
var() const export editinline AnimNode Animations;
var const transient array<AnimNode> AnimTickArray;
var() const PhysicsAsset PhysicsAsset;
var const export transient editinline PhysicsAssetInstance PhysicsAssetInstance;
var() float PhysicsWeight;
var() float GlobalAnimRateScale;
var const native transient pointer MeshObject{class FSkeletalMeshObject};
var() Color WireframeColor;
var const native transient array<Matrix> SpaceBases;
var const native transient array<AnimNode.BoneAtom> LocalAtoms;
var const native transient array<byte> RequiredBones;
var() const export editinline SkeletalMeshComponent ParentAnimComponent;
var const native transient array<int> ParentBoneMap;
var() array<AnimSet> AnimSets;
var const native transient array<AnimSet> TemporarySavedAnimSets;
var() array<MorphTargetSet> MorphSets;
var array<ActiveMorph> ActiveMorphs;
var const duplicatetransient array<Attachment> Attachments;
var const transient array<byte> SkelControlIndex;
var() int ForcedLodModel;
var int PredictedLODLevel;
var int OldPredictedLODLevel;
var const float MaxDistanceFactor;
var int bForceWireframe;
var int bForceRefpose;
var int bOldForceRefPose;
var int bNoSkeletonUpdate;
var int bDisplayBones;
var int bShowPrePhysBones;
var int bHideSkin;
var int bForceRawOffset;
var int bIgnoreControllers;
var int bTransformFromAnimParent;
var const transient int TickTag;
var const transient int CachedAtomsTag;
var const int bUseSingleBodyPhysics;
var transient int bRequiredBonesUpToDate;
var float MinDistFactorForKinematicUpdate;
var name PhysicsBlendZeroDriftBoneName;
var transient int FramesPhysicsAsleep;
var bool bSkipAllUpdateWhenPhysicsAsleep;
var bool bUpdateSkelWhenNotRendered;
var bool bIgnoreControllersWhenNotRendered;
var const bool bNotUpdatingKinematicDueToDistance;
var() bool bForceDiscardRootMotion;
var bool bRootMotionModeChangeNotify;
var bool bRootMotionExtractedNotify;
var() bool bDisableFaceFXMaterialInstanceCreation;
var const transient bool bAnimTreeInitialised;
var() const bool bHasPhysicsAssetInstance;
var() bool bUpdateKinematicBonesFromAnimation;
var() bool bUpdateJointsFromAnimation;
var const bool bSkelCompFixed;
var const bool bHasHadPhysicsBlendedIn;
var() bool bForceUpdateAttachmentsInTick;
var() bool bEnableFullAnimWeightBodies;
var() bool bPerBoneVolumeEffects;
var() bool bSyncActorLocationToRootRigidBody;
var const bool bUseRawData;
var bool bDisableWarningWhenAnimNotFound;
var bool bOverrideAttachmentOwnerVisibility;
var bool bPauseAnims;
var bool bChartDistanceFactor;
var bool bEnableLineCheckWithBounds;
var Vector LineCheckBoundsScale;
var(Cloth) const bool bEnableClothSimulation;
var(Cloth) const bool bDisableClothCollision;
var(Cloth) const bool bClothFrozen;
var(Cloth) bool bAutoFreezeClothWhenNotRendered;
var(Cloth) bool bClothBaseVelClamp;
var(Cloth) bool bAttachClothVertsToBaseBody;
var bool bCacheAnimSequenceNodes;
var bool bForceMeshObjectUpdates;
var(Cloth) const Vector ClothExternalForce;
var(Cloth) Vector ClothWind;
var(Cloth) Vector ClothBaseVelClampRange;
var(Cloth) float ClothBlendWeight;
var float ClothDynamicBlendWeight;
var(Cloth) float ClothMinBlendDistance;
var(Cloth) float ClothMaxBlendDistance;
var const native transient pointer ClothSim{class NxCloth};
var const native transient int SceneIndex;
var const array<Vector> ClothMeshPosData;
var const array<Vector> ClothMeshNormalData;
var const array<int> ClothMeshIndexData;
var int NumClothMeshVerts;
var int NumClothMeshIndices;
var const array<int> ClothMeshParentData;
var int NumClothMeshParentIndices;
var const native transient array<Vector> ClothMeshWeldedPosData;
var const native transient array<Vector> ClothMeshWeldedNormalData;
var const native transient array<int> ClothMeshWeldedIndexData;
var int ClothDirtyBufferFlag;
var(Cloth) const ERBCollisionChannel ClothRBChannel;
var(Cloth) const RBCollisionChannelContainer ClothRBCollideWithChannels;
var(Cloth) const float ClothForceScale;
var(Cloth) bool bEnableValidBounds;
var(Cloth) Vector ValidBoundsMin;
var(Cloth) Vector ValidBoundsMax;
var(Cloth) const float ClothAttachmentTearFactor;
var Material LimitMaterial;
var const transient AnimNode.BoneAtom RootMotionDelta;
var transient Vector RootMotionVelocity;
var const transient Vector RootBoneTranslation;
var Vector RootMotionAccelScale;
var() ERootMotionMode RootMotionMode;
var const ERootMotionMode PreviousRMM;
var ERootMotionMode PendingRMM;
var ERootMotionMode OldPendingRMM;
var const int bRMMOneFrameDelay;
var() ERootMotionRotationMode RootMotionRotationMode;
var() EFaceFXBlendMode FaceFXBlendMode;
var native transient pointer FaceFXActorInstance;
var export editinline AudioComponent CachedFaceFXAudioComp;

native final function AttachComponent(ActorComponent Component, name BoneName, optional Vector RelativeLocation, optional Rotator RelativeRotation, optional Vector RelativeScale);
native final function DetachComponent(ActorComponent Component);
native final function AttachComponentToSocket(ActorComponent Component, name SocketName);
native final function bool GetSocketWorldLocationAndRotation(name InSocketName, out Vector OutLocation, optional out Rotator OutRotation);
native final function SkeletalMeshSocket GetSocketByName(name InSocketName);
native final function ActorComponent FindComponentAttachedToBone(name InBoneName);
native final function bool IsComponentAttached(ActorComponent Component, optional name BoneName);
native final iterator function AttachedComponents(class<ActorComponent> BaseClass, out ActorComponent OutComponent);
simulated native final function SetSkeletalMesh(SkeletalMesh NewMesh, optional bool bKeepSpaceBases);
simulated native final function SetPhysicsAsset(PhysicsAsset NewPhysicsAsset, optional bool bForceReInit);
simulated native final function SetForceRefPose(bool bNewForceRefPose);
simulated native final function SetEnableClothSimulation(bool bInEnable);
simulated native final function SetClothFrozen(bool bNewFrozen);
simulated native final function UpdateClothParams();
simulated native final function SetClothExternalForce(Vector InForce);
simulated native final function SetAttachClothVertsToBaseBody(bool bAttachVerts);
simulated native final function ResetClothVertsToRefPose();
simulated native final function AddImpulseAtClothPos(Vector Position, Vector Impulse, float Radius);
simulated native final function float GetClothAttachmentResponseCoefficient();
simulated native final function float GetClothAttachmentTearFactor();
simulated native final function float GetClothBendingStiffness();
simulated native final function float GetClothCollisionResponseCoefficient();
simulated native final function float GetClothDampingCoefficient();
simulated native final function int GetClothFlags();
simulated native final function float GetClothFriction();
simulated native final function float GetClothPressure();
simulated native final function float GetClothSleepLinearVelocity();
simulated native final function int GetClothSolverIterations();
simulated native final function float GetClothStretchingStiffness();
simulated native final function float GetClothTearFactor();
simulated native final function float GetClothThickness();
simulated native final function SetClothAttachmentResponseCoefficient(float ClothAttachmentResponseCoefficient);
simulated native final function SetClothAttachmentTearFactor(float ClothAttachTearFactor);
simulated native final function SetClothBendingStiffness(float ClothBendingStiffness);
simulated native final function SetClothCollisionResponseCoefficient(float ClothCollisionResponseCoefficient);
simulated native final function SetClothDampingCoefficient(float ClothDampingCoefficient);
simulated native final function SetClothFlags(int ClothFlags);
simulated native final function SetClothFriction(float ClothFriction);
simulated native final function SetClothPressure(float ClothPressure);
simulated native final function SetClothSleepLinearVelocity(float ClothSleepLinearVelocity);
simulated native final function SetClothSolverIterations(int ClothSolverIterations);
simulated native final function SetClothStretchingStiffness(float ClothStretchingStiffness);
simulated native final function SetClothTearFactor(float ClothTearFactor);
simulated native final function SetClothThickness(float ClothThickness);
simulated native final function SetClothSleep(bool IfClothSleep);
simulated native final function SetClothPosition(Vector ClothOffSet);
simulated native final function SetClothVelocity(Vector VelocityOffSet);
simulated native final function AttachClothToCollidingShapes(bool AttatchTwoWay, bool AttachTearable);
simulated native final function EnableClothValidBounds(bool IfEnableClothValidBounds);
simulated native final function SetClothValidBounds(Vector ClothValidBoundsMin, Vector ClothValidBoundsMax);
native final function AnimSequence FindAnimSequence(name AnimSeqName);
native final function SaveAnimSets();
native final function RestoreSavedAnimSets();
final function float GetAnimRateByDuration(name AnimSeqName, float Duration)
{
	local AnimSequence AnimSeq;

	AnimSeq = FindAnimSequence(AnimSeqName);
	if (AnimSeq == None)
	{
		return 1.0;
	}
	return AnimSeq.SequenceLength / Duration;
}

final function float GetAnimLength(name AnimSeqName)
{
	local AnimSequence AnimSeq;

	AnimSeq = FindAnimSequence(AnimSeqName);
	if (AnimSeq == None)
	{
		return 0.0;
	}
	return AnimSeq.SequenceLength / AnimSeq.RateScale;
}

native final function MorphTarget FindMorphTarget(name MorphTargetName);
native final function AnimNode FindAnimNode(name InNodeName);
native final iterator function AllAnimNodes(class<AnimNode> BaseClass, out AnimNode Node);
native final function SkelControlBase FindSkelControl(name InControlName);
native final function MorphNodeBase FindMorphNode(name InNodeName);
native final function Quat GetBoneQuaternion(name BoneName, optional int Space);
native final function Vector GetBoneLocation(name BoneName, optional int Space);
native final function int MatchRefBone(name BoneName);
native final function Matrix GetBoneMatrix(int BoneIndex);
native final function name GetParentBone(name BoneName);
native final function GetBoneNames(out array<name> BoneNames);
native final function Vector GetBoneAxis(name BoneName, EAxis Axis);
native final function TransformToBoneSpace(name BoneName, Vector InPosition, Rotator InRotation, out Vector OutPosition, out Rotator OutRotation);
native final function TransformFromBoneSpace(name BoneName, Vector InPosition, Rotator InRotation, out Vector OutPosition, out Rotator OutRotation);
native final function name FindClosestBone(Vector TestLocation, optional out Vector BoneLocation, optional float IgnoreScale);
native final function SetAnimTreeTemplate(AnimTree NewTemplate);
native final function SetParentAnimComponent(SkeletalMeshComponent NewParentAnimComp);
native final function UpdateParentBoneMap();
native final function InitSkelControls();
native final function int FindConstraintIndex(name ConstraintName);
native final function name FindConstraintBoneName(int ConstraintIndex);
native final function RB_BodyInstance FindBodyInstanceNamed(name BoneName);
native final function SetHasPhysicsAssetInstance(bool bHasInstance);
native final function UpdateRBBonesFromSpaceBases(bool bMoveUnfixedBodies, bool bTeleport);
native final function ForceSkelUpdate();
native final function UpdateAnimations();
native final function bool GetBonesWithinRadius(Vector Origin, float Radius, int TraceFlags, out array<name> out_Bones);
native final function bool PlayFaceFXAnim(FaceFXAnimSet FaceFXAnimSetRef, string AnimName, string GroupName);
native final function StopFaceFXAnim();
native final function bool IsPlayingFaceFXAnim();
native final function DeclareFaceFXRegister(string RegName);
native final function float GetFaceFXRegister(string RegName);
native final function SetFaceFXRegister(string RegName, float RegVal, EFaceFXRegOp RegOp, optional float InterpDuration);
native final function SetFaceFXRegisterEx(string RegName, EFaceFXRegOp RegOp, float FirstValue, float FirstInterpDuration, float NextValue, float NextInterpDuration);
function PlayAnim(name AnimName, optional float Duration, optional bool bLoop, optional bool bRestartIfAlreadyPlaying = true)
{
	local AnimNodeSequence AnimNode;
	local float DesiredRate;

	AnimNode = AnimNodeSequence(Animations);
	if (AnimNode == None && Animations.IsA('AnimTree'))
	{
		AnimNode = AnimNodeSequence(AnimTree(Animations).Children[0].Anim);
	}
	if (AnimNode == None)
	{
		return;
	}

	if (AnimNode.AnimSeq != None && AnimNode.AnimSeq.SequenceName == AnimName)
	{
		DesiredRate = Duration > 0.0 ? AnimNode.AnimSeq.SequenceLength / Duration : 1.0;
		if (bRestartIfAlreadyPlaying || !AnimNode.bPlaying)
		{
			AnimNode.PlayAnim(bLoop, DesiredRate);
		}
		else
		{
			AnimNode.Rate = DesiredRate;
			AnimNode.bLooping = bLoop;
		}
	}
	else
	{
		AnimNode.SetAnim(AnimName);
		if (AnimNode.AnimSeq != None)
		{
			DesiredRate = Duration > 0.0 ? AnimNode.AnimSeq.SequenceLength / Duration : 1.0;
			AnimNode.PlayAnim(bLoop, DesiredRate);
		}
	}
}

function StopAnim()
{
	local AnimNodeSequence AnimNode;

	AnimNode = AnimNodeSequence(Animations);
	if (AnimNode == None && Animations.IsA('AnimTree'))
	{
		AnimNode = AnimNodeSequence(AnimTree(Animations).Children[0].Anim);
	}
	if (AnimNode != None)
	{
		AnimNode.StopAnim();
	}
}


defaultproperties
{
	GlobalAnimRateScale=1.0
	WireframeColor=(R=221,G=221,B=28,A=255)
	bTransformFromAnimParent=1
	bUpdateSkelWhenNotRendered=true
	bUpdateKinematicBonesFromAnimation=true
	bSyncActorLocationToRootRigidBody=true
	LineCheckBoundsScale=(X=1,Y=1,Z=1)
	bCacheAnimSequenceNodes=true
	ClothBlendWeight=1.0
	ClothMaxBlendDistance=-1.0
	ClothRBChannel=RBCC_Cloth
	ValidBoundsMin=(X=-500,Y=-500,Z=-500)
	ValidBoundsMax=(X=500,Y=500,Z=500)
	ClothAttachmentTearFactor=-1.0
	RootMotionAccelScale=(X=1,Y=1,Z=1)
	RootMotionMode=RMM_Ignore
	PreviousRMM=RMM_Ignore
	FaceFXBlendMode=FXBM_Additive
	TickGroup=TG_PreAsyncWork
}
