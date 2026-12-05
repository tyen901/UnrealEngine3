class FaceFXStudioSkelComponent extends SkeletalMeshComponent
	native;

var transient native const pointer RenderWidgetUE3Ptr;

cpptext
{
	virtual FPrimitiveSceneProxy* CreateSceneProxy();
}
