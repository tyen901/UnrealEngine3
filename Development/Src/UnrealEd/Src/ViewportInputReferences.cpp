#if defined(UE3_RETAIL_TD)
#include "../Inc/Editor.h"
#include "../Inc/UnEdViewport.h"
#include "../../Editor/Inc/EditorViewportInput.h"

FEditorLevelViewportClient* GCurrentLevelEditingViewportClient = NULL;
FEditorLevelViewportClient* GLastKeyLevelEditingViewportClient = NULL;
#else
#include "UnrealEd.h"
#endif

FArchive& operator<<(FArchive& Ar, FEditorLevelViewportClient& Viewport)
{
	Ar << Viewport.Input;
#if !defined(UE3_RETAIL_TD)
	for( TSet<FEditorLevelViewportClient::FViewportHoverTarget>::TIterator It( FEditorLevelViewportClient::HoveredObjects ); It; ++It )
	{
		FEditorLevelViewportClient::FViewportHoverTarget& CurHoverTarget = *It;
		Ar << CurHoverTarget.HoveredActor;
		Ar << CurHoverTarget.HoveredModel;
	}
#endif
	return Ar;
}
