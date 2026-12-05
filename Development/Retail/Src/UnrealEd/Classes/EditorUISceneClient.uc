class EditorUISceneClient extends UISceneClient
	native
	transient;

var transient UIScene Scene;
var transient UISceneManager SceneManager;
var native transient pointer SceneWindow;
var native transient pointer ClientCanvasScene;
var transient bool bIsUIPrimitiveSceneInitialized;

exec function ShowDockingStacks()
{
	if (Scene != None)
	{
		Scene.LogDockingStack();
	}
}
