#include "RetailEditorFrame.h"
#include "RetailGenericBrowserTypes.h"
#include "RetailAssetEditorLaunch.h"
#include "RetailFaceFXStudioComponent.h"
#include "EngineAudioDeviceClassesProfile.h"
#include "EngineSoundClasses.h"
#include "PreviewScene.h"
#include "FileDialog.h"
#include "MouseDeltaTracker.h"
#include "UnRetailFaceFX.h"
#include "FSerializableObject.h"
#include "wx/slider.h"
#include "wx/timer.h"

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

namespace
{
using namespace UE3::FaceFX;

class FFaceFXStudioViewportClient : public FEditorLevelViewportClient
{
public:
	FFaceFXStudioViewportClient()
		: Preview(FRotator(-8192, 8192, 0), 0.25f, 1.f, TRUE)
	{
		ShowFlags = (SHOW_DefaultEditor & ~SHOW_ViewMode_Mask) | SHOW_ViewMode_Lit;
		NearPlane = 1.f;
		bAllowMayaCam = TRUE;
		SetRealtime(TRUE);
	}

	~FFaceFXStudioViewportClient() override
	{
		Clear();
	}

	void Clear()
	{
		StopAudio();
		if (Component)
		{
			Component->StopFaceFXAnim();
			Component->RenderWidgetUE3Ptr = NULL;
			Preview.RemoveComponent(Component);
			Component = NULL;
		}
	}

	void SetMesh(USkeletalMesh& Mesh, wxWindow* Owner)
	{
		check(!Component);
		Component = ConstructObject<UFaceFXStudioSkelComponent>(
			UFaceFXStudioSkelComponent::StaticClass(), UObject::GetTransientPackage());
		Component->RenderWidgetUE3Ptr = Owner;
		Component->FaceFXBlendMode = FXBM_Overwrite;
		Component->SetSkeletalMesh(&Mesh);
		Preview.AddComponent(Component, FMatrix::Identity);

		const FVector Origin = Mesh.Bounds.Origin;
		const FLOAT Distance = Max(Mesh.Bounds.SphereRadius, 1.f) * 2.5f;
		ViewLocation = Origin + FVector(Distance, 0.f, 0.f);
		ViewRotation = FRotator(0, 32768, 0);
		MayaLookAt = Origin;
		if (Viewport)
		{
			Viewport->Invalidate();
		}
	}

	UBOOL Sample(const FString& Group, const FString& Name, FLOAT Position)
	{
		if (!Component->SeekFaceFXPreview(Group, Name, Position))
		{
			return FALSE;
		}
		Component->UpdateSkelPose(0.f, FALSE);
		Component->ConditionalUpdateTransform();
		if (Viewport)
		{
			Viewport->Invalidate();
		}
		return TRUE;
	}

	void PlayAudio(USoundCue* Cue)
	{
		StopAudio();
		if (Cue)
		{
			Audio = UAudioDevice::CreateComponent(Cue, Preview.GetScene(), NULL, FALSE);
			if (Audio)
			{
				Audio->bUseOwnerLocation = FALSE;
				Audio->bAutoDestroy = FALSE;
				Audio->bIsUISound = TRUE;
				Audio->bAllowSpatialization = FALSE;
				Audio->bNoReverb = TRUE;
				Audio->Play();
			}
		}
	}

	void StopAudio()
	{
		if (Audio)
		{
			Audio->Stop();
			Audio->SoundCue = NULL;
			Audio = NULL;
		}
	}

	UBOOL InputKey(FViewport* InViewport, INT, FName Key, EInputEvent Event, FLOAT, UBOOL) override
	{
		if (Key == KEY_LeftMouseButton || Key == KEY_RightMouseButton || Key == KEY_MiddleMouseButton)
		{
			if (Event == IE_Pressed)
			{
				MouseDeltaTracker->StartTracking(this, InViewport->GetMouseX(), InViewport->GetMouseY());
			}
			else if (Event == IE_Released)
			{
				MouseDeltaTracker->EndTracking(this);
			}
		}
		InputTakeScreenshot(InViewport, Key, Event);
		return TRUE;
	}

	UBOOL InputAxis(FViewport* InViewport, INT, FName Key, FLOAT Delta, FLOAT, UBOOL) override
	{
		if (Key == KEY_MouseX || Key == KEY_MouseY)
		{
			if (InViewport->KeyState(KEY_L))
			{
				const FLOAT LightRotationSpeed = 40.f;
				FRotator LightDirection = Preview.GetLightDirection();
				if (Key == KEY_MouseX)
				{
					LightDirection.Yaw -= appRound(Delta * LightRotationSpeed);
				}
				else
				{
					LightDirection.Pitch -= appRound(Delta * LightRotationSpeed);
				}
				Preview.SetLightDirection(LightDirection);
			}
			else if (InViewport->KeyState(KEY_LeftMouseButton) || InViewport->KeyState(KEY_RightMouseButton) ||
				InViewport->KeyState(KEY_MiddleMouseButton))
			{
				MouseDeltaTracker->AddDelta(this, Key, appRound(Delta), FALSE);
				const FVector DragDelta = MouseDeltaTracker->GetDelta();
				if (!DragDelta.IsZero())
				{
					FVector Drag;
					FRotator Rotation;
					if (bAllowMayaCam && GEditor->bUseMayaCameraControls)
					{
						InputAxisMayaCam(InViewport, DragDelta, Drag, Rotation);
					}
					else
					{
						FVector Scale;
						MouseDeltaTracker->ConvertMovementDeltaToDragRot(this, DragDelta, Drag, Rotation, Scale);
						MoveViewportCamera(Drag, Rotation);
					}
					MouseDeltaTracker->ReduceBy(DragDelta);
				}
			}
			InViewport->Invalidate();
		}
		return TRUE;
	}

	FSceneInterface* GetScene() override { return Preview.GetScene(); }
	FLinearColor GetBackgroundColor() override { return FLinearColor(FColor(64, 64, 64)); }
	void SerializeStudio(FArchive& Ar) { Ar << Preview << Component << Audio; }

private:
	FPreviewScene Preview;
	UFaceFXStudioSkelComponent* Component = NULL;
	UAudioComponent* Audio = NULL;
};

class WxFaceFXStudioRenderWidget : public WxViewportHolder
{
public:
	WxFaceFXStudioRenderWidget(wxWindow* Parent)
		: WxViewportHolder(Parent, wxID_ANY, false)
	{
		Client.Viewport = GEngine->Client->CreateWindowChildViewport(&Client, GetHandle());
		if (Client.Viewport)
		{
			SetViewport(Client.Viewport);
			Client.Viewport->CaptureJoystickInput(FALSE);
		}
	}

	~WxFaceFXStudioRenderWidget() override { CloseViewport(); }

	void CloseViewport()
	{
		if (Client.Viewport)
		{
			SetViewport(NULL);
			GEngine->Client->CloseViewport(Client.Viewport);
			Client.Viewport = NULL;
		}
	}

	FFaceFXStudioViewportClient Client;
};

class WxFaceFXStudio;
WxFaceFXStudio* GFaceFXStudio = NULL;

const TCHAR* const StudioTitle = TEXT("FaceFX Studio");
const TCHAR* const MissingFaceFXMesh = TEXT("The FaceFX Asset does not reference a Skeletal Mesh.  Use the AnimSet Viewer to set a Skeletal Mesh's FaceFXAsset property.");
const TCHAR* const MissingFaceFXAsset = TEXT("The FaceFX AnimSet does not reference a FaceFX Asset.  Right click the FaceFX AnimSet and use the property editor to set the FaceFXAsset property.");
const TCHAR* const AlreadyOpen = TEXT("FaceFX Studio is already open and only one window may be open at once.  Do you want to use the existing window?");
constexpr FLOAT MillisecondsPerSecond = 1000.f;
constexpr INT FrameTimerMilliseconds = 16;

class WxFaceFXStudio : public WxTrackableFrame, public FSerializableObject
{
public:
	WxFaceFXStudio(wxWindow* Parent)
		: WxTrackableFrame(Parent, wxID_ANY, StudioTitle, wxDefaultPosition, wxDefaultSize,
			wxDEFAULT_FRAME_STYLE | wxFRAME_FLOAT_ON_PARENT | wxFRAME_NO_TASKBAR)
		, Timer(this)
	{
		wxBoxSizer* Columns = new wxBoxSizer(wxVERTICAL);
		Preview = new WxFaceFXStudioRenderWidget(this);
		Columns->Add(Preview, 1, wxEXPAND);

		wxBoxSizer* Controls = new wxBoxSizer(wxHORIZONTAL);
		Animations = new wxChoice(this, wxID_ANY);
		Position = new wxSlider(this, wxID_ANY, 0, 0, 1);
		wxButton* Play = new wxButton(this, wxID_ANY, *LocalizeUnrealEd(TEXT("Play")));
		wxButton* Stop = new wxButton(this, wxID_ANY, *LocalizeUnrealEd(TEXT("Stop")));
		Controls->Add(Animations, 1, wxALIGN_CENTER_VERTICAL | wxALL, 4);
		Controls->Add(Position, 2, wxALIGN_CENTER_VERTICAL | wxALL, 4);
		Controls->Add(Play, 0, wxALIGN_CENTER_VERTICAL | wxALL, 4);
		Controls->Add(Stop, 0, wxALIGN_CENTER_VERTICAL | wxALL, 4);
		Columns->Add(Controls, 0, wxEXPAND);
		SetSizer(Columns);
		FWindowUtil::LoadPosSize(TEXT("FaceFXStudio"), this, 128, 128, 850, 620);

		Connect(Animations->GetId(), wxEVT_COMMAND_CHOICE_SELECTED, wxCommandEventHandler(WxFaceFXStudio::OnSelect));
		Connect(Position->GetId(), wxEVT_COMMAND_SLIDER_UPDATED, wxCommandEventHandler(WxFaceFXStudio::OnSeek));
		Connect(Play->GetId(), wxEVT_COMMAND_BUTTON_CLICKED, wxCommandEventHandler(WxFaceFXStudio::OnPlay));
		Connect(Stop->GetId(), wxEVT_COMMAND_BUTTON_CLICKED, wxCommandEventHandler(WxFaceFXStudio::OnStop));
		Connect(Timer.GetId(), wxEVT_TIMER, wxTimerEventHandler(WxFaceFXStudio::OnTick));
	}

	~WxFaceFXStudio() override
	{
		ReleaseSession();
		Preview->CloseViewport();
		FWindowUtil::SavePosSize(TEXT("FaceFXStudio"), this);
		if (GFaceFXStudio == this)
		{
			GFaceFXStudio = NULL;
		}
	}

	void Serialize(FArchive& Ar) override
	{
		Ar << Asset << AnimSet;
		Preview->Client.SerializeStudio(Ar);
	}

	UBOOL HasViewport() const { return Preview->Client.Viewport != NULL; }
	UBOOL OwnsAsset(const UFaceFXAsset* Candidate) const { return Asset == Candidate; }

	UBOOL SetSession(UFaceFXAsset& InAsset, UFaceFXAnimSet* InAnimSet)
	{
		ReleaseSession();
		Asset = &InAsset;
		AnimSet = InAnimSet;

		const FActor& Actor = *GetRetailActor(InAsset);
		const FAnimSet* Set = AnimSet ? GetRetailAnimSet(*AnimSet) : NULL;
		if (Set && Asset->MountedFaceFXAnimSets.FindItemIndex(AnimSet) == INDEX_NONE)
		{
			Asset->MountFaceFXAnimSet(AnimSet);
			bMounted = Asset->MountedFaceFXAnimSets.FindItemIndex(AnimSet) != INDEX_NONE;
			if (!bMounted)
			{
				ReleaseSession();
				appMsgf(AMT_OK, TEXT("A FaceFX animation group named '%s' is already mounted."), ANSI_TO_TCHAR(Set->Group.Name.c_str()));
				return FALSE;
			}
		}

		SetTitle(*FString::Printf(TEXT("%s - %s"), StudioTitle, *(AnimSet
			? AnimSet->GetPathName() : Asset->GetPathName())));
		Preview->Client.SetMesh(*Asset->DefaultSkelMesh, Preview);
		const FAnimGroup& Group = Set ? Set->Group : Actor.Group;
		Animations->Clear();
		for (const FAnim& Anim : Group.Anims)
		{
			Animations->Append(ANSI_TO_TCHAR(Anim.Name.c_str()));
		}
		if (!Group.Anims.empty())
		{
			Animations->SetSelection(0);
		}
		SelectAnimation();
		return TRUE;
	}

private:
	const FAnimGroup& GetGroup() const
	{
		return AnimSet ? GetRetailAnimSet(*AnimSet)->Group : GetRetailActor(*Asset)->Group;
	}

	const FAnim* GetAnimation() const
	{
		const INT Selection = Animations->GetSelection();
		return Asset && Selection != wxNOT_FOUND ? &GetGroup().Anims[Selection] : NULL;
	}

	void ReleaseSession()
	{
		StopPlayback();
		Preview->Client.Clear();
		if (bMounted)
		{
			Asset->UnmountFaceFXAnimSet(AnimSet);
		}
		bMounted = FALSE;
		AnimSet = NULL;
		Asset = NULL;
	}

	void StopPlayback()
	{
		Timer.Stop();
		Preview->Client.StopAudio();
	}

	void SelectAnimation()
	{
		StopPlayback();
		Duration = 0.f;
		Start = 0.f;
		if (const FAnim* Anim = GetAnimation())
		{
			FLOAT End;
			Anim->GetTimeRange(Start, End);
			Duration = Max(End - Start, 0.f);
			Sample(0.f);
		}
		Position->SetRange(0, Max(1, appCeil(Duration * MillisecondsPerSecond)));
		Position->SetValue(0);
		Position->Enable(Duration > 0.f);
	}

	UBOOL Sample(FLOAT Time)
	{
		if (const FAnim* Anim = GetAnimation())
		{
			return Preview->Client.Sample(ANSI_TO_TCHAR(GetGroup().Name.c_str()),
				ANSI_TO_TCHAR(Anim->Name.c_str()), Time);
		}
		return FALSE;
	}

	void OnSelect(wxCommandEvent&) { SelectAnimation(); }

	void OnSeek(wxCommandEvent&)
	{
		StopPlayback();
		Sample(Min(Position->GetValue() / MillisecondsPerSecond, Duration));
	}

	void OnPlay(wxCommandEvent&)
	{
		StopPlayback();
		if (!Sample(0.f) || Duration <= 0.f)
		{
			return;
		}
		Position->SetValue(0);
		PlaybackStart = appSeconds();
		bStartedAudio = FALSE;
		Timer.Start(FrameTimerMilliseconds);
	}

	void OnStop(wxCommandEvent&)
	{
		StopPlayback();
		Position->SetValue(0);
		Sample(0.f);
	}

	void OnTick(wxTimerEvent&)
	{
		const FLOAT Elapsed = static_cast<FLOAT>(appSeconds() - PlaybackStart);
		const FLOAT Time = Min(Elapsed, Duration);
		if (!Sample(Time))
		{
			StopPlayback();
			return;
		}
		Position->SetValue(appRound(Time * MillisecondsPerSecond));
		if (Elapsed >= Duration)
		{
			StopPlayback();
		}
		else if (!bStartedAudio && Start + Elapsed >= 0.f)
		{
			bStartedAudio = TRUE;
			const FAnim& Anim = *GetAnimation();
			const TArray<USoundCue*>& Cues = AnimSet ? AnimSet->ReferencedSoundCues : Asset->ReferencedSoundCues;
			if (Cues.IsValidIndex(Anim.CueIndex))
			{
				Preview->Client.PlayAudio(Cues(Anim.CueIndex));
			}
		}
	}

	WxFaceFXStudioRenderWidget* Preview;
	wxChoice* Animations;
	wxSlider* Position;
	wxTimer Timer;
	UFaceFXAsset* Asset = NULL;
	UFaceFXAnimSet* AnimSet = NULL;
	FLOAT Start = 0.f;
	FLOAT Duration = 0.f;
	DOUBLE PlaybackStart = 0.0;
	UBOOL bMounted = FALSE;
	UBOOL bStartedAudio = FALSE;
};

UBOOL OpenFaceFXStudio(UFaceFXAsset* Asset, UFaceFXAnimSet* AnimSet)
{
	if (!Asset)
	{
		wxMessageBox(MissingFaceFXAsset, StudioTitle);
		return FALSE;
	}
	USkeletalMesh* Mesh = Asset->DefaultSkelMesh;
	if (!Mesh || !GetRetailActor(*Asset))
	{
		wxMessageBox(MissingFaceFXMesh, StudioTitle);
		return FALSE;
	}
	if (Mesh->FaceFXAsset != Asset)
	{
		wxMessageBox(TEXT("Set the skeletal mesh's FaceFXAsset to this asset before previewing it."), StudioTitle);
		return FALSE;
	}
	if (AnimSet && !GetRetailAnimSet(*AnimSet))
	{
		wxMessageBox(TEXT("This FaceFX AnimSet has no decoded animation group."), StudioTitle);
		return FALSE;
	}

	if (GFaceFXStudio && wxMessageBox(AlreadyOpen, StudioTitle, wxYES_NO) != wxYES)
	{
		return FALSE;
	}
	const UBOOL bNewWindow = !GFaceFXStudio;
	if (bNewWindow)
	{
		GFaceFXStudio = new WxFaceFXStudio(GApp->EditorFrame);
	}
	if (!GFaceFXStudio->HasViewport() || !GFaceFXStudio->SetSession(*Asset, AnimSet))
	{
		if (bNewWindow)
		{
			WxFaceFXStudio* Failed = GFaceFXStudio;
			GFaceFXStudio = NULL;
			Failed->Destroy();
		}
		return FALSE;
	}
	GFaceFXStudio->Show();
	GFaceFXStudio->Raise();
	GFaceFXStudio->SetFocus();
	return TRUE;
}

enum EFaceFXBrowserCommand
{
	FaceFXProperties = 0x205c,
	FaceFXExportActor = 0x3934,
};

wxMenu* CreateFaceFXMenu()
{
	wxMenu* Menu = UE3::RetailUnrealEd::CreateAssetEditorMenu(*LocalizeUnrealEd(TEXT("EditUsingFaceFXStudio")));
	Menu->Insert(1, FaceFXProperties, *LocalizeUnrealEd(TEXT("PropertiesE")));
	return Menu;
}
}

class UGenericBrowserType_FaceFXAsset : public UGenericBrowserType
{
	DECLARE_CLASS(UGenericBrowserType_FaceFXAsset, UGenericBrowserType, 0, UnrealEd)

	void Init() override
	{
		wxMenu* Menu = CreateFaceFXMenu();
		Menu->Insert(2, FaceFXExportActor, *LocalizeUnrealEd(TEXT("ExportToFXA")));
		SupportInfo.AddItem(FGenericBrowserTypeInfo(UFaceFXAsset::StaticClass(), FColor(200, 128, 128),
			this, 0, Menu));
	}

	UBOOL ShowObjectEditor(UObject* Object) override
	{
		UFaceFXAsset* Asset = Cast<UFaceFXAsset>(Object);
		return Asset ? OpenFaceFXStudio(Asset, NULL) : FALSE;
	}

	void InvokeCustomCommand(INT Command, TArray<UObject*>& Objects) override
	{
		if (Command != FaceFXExportActor)
		{
			return;
		}
		for (INT Index = 0; Index < Objects.Num(); ++Index)
		{
			UFaceFXAsset* Asset = Cast<UFaceFXAsset>(Objects(Index));
			if (!Asset || (Asset->GetOutermost()->PackageFlags & PKG_Cooked) ||
				!GetRetailActor(*Asset) || !Asset->RawFaceFXActorBytes.Num())
			{
				continue;
			}
			if (GFaceFXStudio && GFaceFXStudio->OwnsAsset(Asset))
			{
				wxMessageBox(TEXT("The FaceFX Asset is currently open in FaceFX Studio.  Please close FaceFX Studio and try again."), TEXT("FaceFX"));
				continue;
			}
			WxFileDialog Save(GApp->EditorFrame, *LocalizeUnrealEd(TEXT("ExportToFXA")),
				wxEmptyString, *Asset->GetName(), TEXT("FaceFX Actor (*.fxa)|*.fxa"), wxSAVE | wxOVERWRITE_PROMPT);
			if (Save.ShowModal() == wxID_OK && !appSaveArrayToFile(Asset->RawFaceFXActorBytes, Save.GetPath().c_str()))
			{
				warnf(TEXT("FaceFX: Failed to export %s to %s"), *Asset->GetPathName(), Save.GetPath().c_str());
			}
		}
	}
};

class UGenericBrowserType_FaceFXAnimSet : public UGenericBrowserType
{
	DECLARE_CLASS(UGenericBrowserType_FaceFXAnimSet, UGenericBrowserType, 0, UnrealEd)

	void Init() override
	{
		SupportInfo.AddItem(FGenericBrowserTypeInfo(UFaceFXAnimSet::StaticClass(), FColor(200, 128, 128),
			this, 0, CreateFaceFXMenu()));
	}

	UBOOL ShowObjectEditor(UObject* Object) override
	{
		UFaceFXAnimSet* AnimSet = Cast<UFaceFXAnimSet>(Object);
		return AnimSet ? OpenFaceFXStudio(AnimSet->DefaultFaceFXAsset, AnimSet) : FALSE;
	}
};

IMPLEMENT_CLASS(UGenericBrowserType_FaceFXAsset)
IMPLEMENT_CLASS(UGenericBrowserType_FaceFXAnimSet)
static_assert(sizeof(UGenericBrowserType_FaceFXAsset) == 0x58);
static_assert(sizeof(UGenericBrowserType_FaceFXAnimSet) == 0x58);

namespace UE3::RetailUnrealEd
{
UClass* StaticClassGenericBrowserType_FaceFXAsset()
{
	return UGenericBrowserType_FaceFXAsset::StaticClass();
}

UClass* StaticClassGenericBrowserType_FaceFXAnimSet()
{
	return UGenericBrowserType_FaceFXAnimSet::StaticClass();
}
}
