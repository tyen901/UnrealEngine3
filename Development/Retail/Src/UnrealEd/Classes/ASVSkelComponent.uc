class ASVSkelComponent extends SkeletalMeshComponent
	native
	transient;

var native const pointer AnimSetViewerPtr;
var bool bRenderRawSkeleton;
var bool bDrawMesh;
var Color BoneColor;

cpptext
{
	virtual FPrimitiveSceneProxy* CreateSceneProxy();
}

defaultproperties
{
	bDrawMesh=true
	BoneColor=(R=230,G=230,B=255,A=0)
}
