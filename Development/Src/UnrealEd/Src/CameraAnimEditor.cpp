#include "RetailEditorFrame.h"
#include "RetailAssetEditorLaunch.h"
#include "RetailGenericBrowserTypes.h"
#include "RetailMatineeTrackSelection.h"
#include "EngineCameraClasses.h"
#include "EngineInterpolationClasses.h"
#include "EngineSequenceClassesProfile.h"
#include "UnSelection.h"

namespace
{
void ReleasePreviewSequence(USeqAct_Interp& Action)
{
	TArray<USequenceObject*> PreviewObjects;
	PreviewObjects.AddItem(&Action);
	for (INT Index = 0; Index < Action.VariableLinks.Num(); ++Index)
	{
		const FSeqVarLink& Link = Action.VariableLinks(Index);
		for (INT VariableIndex = 0; VariableIndex < Link.LinkedVariables.Num(); ++VariableIndex)
		{
			USequenceVariable* Variable = Link.LinkedVariables(VariableIndex);
			if (Variable && Variable->HasAnyFlags(RF_Transient))
				PreviewObjects.AddUniqueItem(Variable);
		}
	}
	if (USequence* Sequence = Action.ParentSequence)
		Sequence->RemoveObjects(PreviewObjects);
}

void FinishCameraAnimation(UCameraAnim& Animation, USeqAct_Interp& Action, ACameraActor& Camera)
{
	if (UInterpData* Data = Action.FindInterpDataFromVariable())
	{
		if (Animation.AnimLength != Data->InterpLength)
		{
			Animation.Modify();
			Animation.AnimLength = Data->InterpLength;
		}
	}

	if (Camera.IsSelected())
		GEditor->GetSelectedActors()->Deselect(&Camera);
	GWorld->DestroyActor(&Camera);
	ReleasePreviewSequence(Action);
}

UBOOL OpenCameraAnimation(WxEditorFrame& Frame, UCameraAnim& Animation)
{
	UInterpGroup* Group = Animation.CameraInterpGroup;
	if (!Group || !GWorld)
		return FALSE;
	USequence* Root = GWorld->GetGameSequence(GWorld->CurrentLevel);
	if (!Root)
		return FALSE;

	FVector Location(0.f);
	FRotator Rotation(0, 0, 0);
	if (Frame.ViewportConfigData)
	{
		for (INT Index = 0; Index < Frame.ViewportConfigData->GetViewportCount(); ++Index)
		{
			const WxLevelViewportWindow* View = Frame.ViewportConfigData->GetViewport(Index).ViewportWindow;
			if (View && View->ViewportType == LVT_Perspective)
			{
				Location = View->ViewLocation;
				Rotation = View->ViewRotation;
				break;
			}
		}
	}

	ACameraActor* Camera = Cast<ACameraActor>(GWorld->SpawnActor(ACameraActor::StaticClass(),
		NAME_None, Location, Rotation, NULL, TRUE));
	if (!Camera)
		return FALSE;

	Camera->SetFlags(RF_Transient);
	UObject* Transient = UObject::GetTransientPackage();
	const EObjectFlags PreviewFlags = RF_Transient | RF_Transactional;
	auto* Action = ConstructObject<USeqAct_Interp>(USeqAct_Interp::StaticClass(), Transient, NAME_None, PreviewFlags);
	auto* Data = ConstructObject<UInterpData>(UInterpData::StaticClass(), Transient, NAME_None, PreviewFlags);
	auto* CameraVariable = ConstructObject<USeqVar_Object>(USeqVar_Object::StaticClass(), Transient, NAME_None, PreviewFlags);

	Action->ObjComment = TEXT("TEMP FOR CAMERAANIM EDITING, DO NOT EDIT BY HAND");
	Data->InterpLength = Animation.AnimLength;
	Data->InterpGroups.AddItem(Group);
	CameraVariable->ObjValue = Camera;

	Root->AddSequenceObject(Action);
	Root->AddSequenceObject(Data);
	Root->AddSequenceObject(CameraVariable);
	Data->OnCreated();
	CameraVariable->OnCreated();

	check(Action->VariableLinks.Num() && Action->VariableLinks(0).ExpectedType == UInterpData::StaticClass());
	Action->VariableLinks(0).LinkedVariables.AddItem(Data);
	Action->InitSeqObjectForGroup(Group, CameraVariable);

	UE3::RetailUnrealEd::OpenMatinee(Frame, *Action, Group, { &Animation, Camera, &FinishCameraAnimation });
	return TRUE;
}
}

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

class UGenericBrowserType_CameraAnim : public UGenericBrowserType
{
	DECLARE_CLASS(UGenericBrowserType_CameraAnim,UGenericBrowserType,0,UnrealEd)

	void Init() override
	{
		SupportInfo.AddItem(FGenericBrowserTypeInfo(UCameraAnim::StaticClass(), FColor(200,128,128), this));
	}

	UBOOL ShowObjectEditor(UObject* Object) override
	{
		if (UCameraAnim* Animation = Cast<UCameraAnim>(Object))
			return OpenCameraAnimation(*GApp->EditorFrame, *Animation);
		return Super::ShowObjectEditor(Object);
	}
};

IMPLEMENT_CLASS(UGenericBrowserType_CameraAnim);
static_assert(sizeof(UGenericBrowserType_CameraAnim) == 0x58);

namespace UE3::RetailUnrealEd
{
UClass* StaticClassGenericBrowserType_CameraAnim() { return UGenericBrowserType_CameraAnim::StaticClass(); }
}
