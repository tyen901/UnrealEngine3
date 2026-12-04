class FaceFXAsset extends Object
	native
	hidecategories(Object);

var const editoronly SkeletalMesh DefaultSkelMesh;
var const native pointer FaceFXActor;
var const native array<byte> RawFaceFXActorBytes;
var const native array<byte> RawFaceFXSessionBytes;
var() editoronly array<MorphTargetSet> PreviewMorphSets;
var transient array<FaceFXAnimSet> MountedFaceFXAnimSets;
var array<SoundCue> ReferencedSoundCues;
var int NumLoadErrors;

native final function MountFaceFXAnimSet(FaceFXAnimSet AnimSet);
native final function UnmountFaceFXAnimSet(FaceFXAnimSet AnimSet);
