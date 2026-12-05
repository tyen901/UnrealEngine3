#include "RetailEditorFrame.h"
#include "RetailMaterialEditorInstances.h"
#include "RetailGenericBrowserTypes.h"
#include "RetailAssetEditorLaunch.h"
#include "RetailUnrealEdEngine.h"
#include "RetailThumbnailManager.h"
#include "PreviewScene.h"
#include "EngineDecalClasses.h"
#include "Properties.h"
#include "DlgPackageGroupName.h"
#include "ScopedTransaction.h"
#include "UnLinkedObjEditor.h"
#include "UnLinkedObjDrawUtils.h"
#include "UnSkeletalMesh.h"
#include "FSerializableObject.h"
#include "wx/choicdlg.h"

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

class UMaterialEditorSkeletalMeshComponent : public USkeletalMeshComponent
{
	DECLARE_CLASS(UMaterialEditorSkeletalMeshComponent, USkeletalMeshComponent, 0, UnrealEd)
	FPointer MaterialEditor;
};

IMPLEMENT_CLASS(UMaterialEditorSkeletalMeshComponent);
static_assert(sizeof(UMaterialEditorSkeletalMeshComponent) == 0x460);
static_assert(offsetof(UMaterialEditorSkeletalMeshComponent, MaterialEditor) == 0x450);

class alignas(8) UMaterialEditorMeshComponent : public UStaticMeshComponent
{
	DECLARE_CLASS(UMaterialEditorMeshComponent, UStaticMeshComponent, 0, UnrealEd)
	FPointer MaterialEditor;

protected:
	void Attach() override;
	void Detach(UBOOL bWillReattach) override;
};

IMPLEMENT_CLASS(UMaterialEditorMeshComponent);
static_assert(sizeof(UMaterialEditorMeshComponent) == 0x210);
static_assert(offsetof(UMaterialEditorMeshComponent, MaterialEditor) == 0x208);

void UMaterialEditorMeshComponent::Attach()
{
	if (Materials.Num() && Materials(0))
	{
		UMaterial* Material = Materials(0)->GetMaterial();
		if (Material && Material->bUsedWithFogVolumes)
			Scene->AddFogVolume(this);
	}
	Super::Attach();
}

void UMaterialEditorMeshComponent::Detach(UBOOL bWillReattach)
{
	if (Materials.Num() && Materials(0))
	{
		UMaterial* Material = Materials(0)->GetMaterial();
		if (Material && Material->bUsedWithFogVolumes)
			Scene->RemoveFogVolume(this);
	}
	Super::Detach(bWillReattach);
}

namespace
{
enum EMaterialBrowserCommand
{
	MaterialCreateConstant = 0x392f,
	MaterialCreateTimeVarying = 0x3930,
	MaterialApply = wxID_HIGHEST + 715
};

class FMaterialPreviewClient : public FEditorLevelViewportClient
{
public:
	FMaterialPreviewClient(UMaterialInterface* Material, wxWindow* Owner)
		: Preview(FRotator(-8192, 8192, 0), 0.25f, 1.f)
		, Component(NULL)
	{
		if (Material->PreviewMesh.Len())
		{
			USkeletalMesh* Mesh = LoadObject<USkeletalMesh>(NULL, *Material->PreviewMesh, NULL, LOAD_NoWarn, NULL);
			if (Mesh)
			{
				auto* Skeletal = ConstructObject<UMaterialEditorSkeletalMeshComponent>(UMaterialEditorSkeletalMeshComponent::StaticClass());
				Skeletal->MaterialEditor = Owner;
				Skeletal->SetSkeletalMesh(Mesh);
				Component = Skeletal;
			}
		}
		if (!Component)
		{
			UStaticMesh* Mesh = Material->PreviewMesh.Len()
				? LoadObject<UStaticMesh>(NULL, *Material->PreviewMesh, NULL, LOAD_NoWarn, NULL) : NULL;
			if (!Mesh && GUnrealEd->GetThumbnailManager())
				Mesh = GUnrealEd->GetThumbnailManager()->TexPropSphere;
			auto* Static = ConstructObject<UMaterialEditorMeshComponent>(UMaterialEditorMeshComponent::StaticClass());
			Static->MaterialEditor = Owner;
			Static->SetStaticMesh(Mesh);
			Component = Static;
		}

		Component->SetMaterial(0, Material);
		Preview.AddComponent(Component, FMatrix::Identity);
		ShowFlags = (SHOW_DefaultEditor & ~SHOW_ViewMode_Mask) | SHOW_ViewMode_Lit;
		ViewLocation = FVector(-256.f, 0.f, 0.f);
		ViewRotation = FRotator(0, 0, 0);
		SetRealtime(TRUE);
	}

	~FMaterialPreviewClient() override
	{
		Preview.RemoveComponent(Component);
	}

	FSceneInterface* GetScene() override { return Preview.GetScene(); }
	FLinearColor GetBackgroundColor() override { return FLinearColor(FColor(64, 64, 64)); }

	void SerializePreview(FArchive& Ar) { Ar << Preview; }

private:
	FPreviewScene Preview;
	UMeshComponent* Component;
};

class WxRetailMaterialPreview : public WxViewportHolder
{
public:
	WxRetailMaterialPreview(wxWindow* Parent, UMaterialInterface* Material, wxWindow* Editor)
		: WxViewportHolder(Parent, wxID_ANY, false), Client(Material, Editor)
	{
		Client.Viewport = GEngine->Client->CreateWindowChildViewport(&Client, GetHandle());
		if (Client.Viewport)
		{
			SetViewport(Client.Viewport);
			Client.Viewport->CaptureJoystickInput(FALSE);
		}
	}

	~WxRetailMaterialPreview() override { CloseViewport(); }

	void CloseViewport()
	{
		if (Client.Viewport)
		{
			SetViewport(NULL);
			GEngine->Client->CloseViewport(Client.Viewport);
			Client.Viewport = NULL;
		}
	}

	void RefreshPreview()
	{
		if (Client.Viewport)
			Client.Viewport->Invalidate();
	}

	void SerializePreview(FArchive& Ar) { Client.SerializePreview(Ar); }

private:
	FMaterialPreviewClient Client;
};

class WxRetailMaterialInstanceEditor : public WxTrackableFrame, public FSerializableObject, public FNotifyHook
{
public:
	WxRetailMaterialInstanceEditor(wxWindow* Parent, UMaterialInstance* Source, UObject* InParameters, const TCHAR* InWindowKey)
		: WxTrackableFrame(Parent, wxID_ANY, *Source->GetPathName(), wxDefaultPosition, wxDefaultSize,
			wxDEFAULT_FRAME_STYLE | wxFRAME_FLOAT_ON_PARENT | wxFRAME_NO_TASKBAR)
		, Parameters(InParameters)
		, WindowKey(InWindowKey)
	{
		wxSplitterWindow* Layout = new wxSplitterWindow(this, wxID_ANY);
		Preview = new WxRetailMaterialPreview(Layout, Source, this);
		Properties = new WxPropertyWindow;
		Properties->Create(Layout, this);
		Properties->SetObject(Parameters, TRUE, FALSE, TRUE, FALSE);
		Layout->SetMinimumPaneSize(1);
		Layout->SplitVertically(Preview, Properties, 380);
		wxBoxSizer* Rows = new wxBoxSizer(wxVERTICAL);
		Rows->Add(Layout, 1, wxEXPAND);
		SetSizer(Rows);
		FWindowUtil::LoadPosSize(WindowKey, this, 256, 256, 900, 680);
	}

	~WxRetailMaterialInstanceEditor() override
	{
		Properties->NotifyHook = NULL;
		Preview->CloseViewport();
		FWindowUtil::SavePosSize(WindowKey, this);
	}

	void Serialize(FArchive& Ar) override
	{
		Ar << Parameters;
		Preview->SerializePreview(Ar);
	}
	void NotifyPostChange(void*, UProperty*) override { Preview->RefreshPreview(); }
	void NotifyExec(void* Src, const TCHAR* Cmd) override { GUnrealEd->NotifyExec(Src, Cmd); }

private:
	UObject* Parameters;
	const TCHAR* WindowKey;
	WxPropertyWindow* Properties;
	WxRetailMaterialPreview* Preview;
};

struct FMaterialGraphNode
{
	FIntPoint Position;
	INT Width;
	TArray<INT> InputY;
	TArray<INT> OutputY;
};

class WxRetailMaterialEditor : public WxTrackableFrame, public FLinkedObjEdNotifyInterface,
	public FNotifyHook, public FSerializableObject
{
public:
	WxRetailMaterialEditor(wxWindow* Parent, UMaterial* Source)
		: WxTrackableFrame(Parent, wxID_ANY, *Source->GetPathName(), wxDefaultPosition, wxDefaultSize,
			wxDEFAULT_FRAME_STYLE | wxFRAME_FLOAT_ON_PARENT | wxFRAME_NO_TASKBAR)
		, Original(Source)
		, Material(static_cast<UMaterial*>(UObject::StaticDuplicateObject(Source, Source,
			UObject::GetTransientPackage(), NULL, ~RF_Standalone)))
		, SelectedConnector(NULL, LOC_INPUT, INDEX_NONE)
		, Drag(NULL)
		, bDirty(FALSE)
	{
		Material->SetFlags(RF_Transactional);
		Material->bIsPreviewMaterial = TRUE;
		wxSplitterWindow* Layout = new wxSplitterWindow(this, wxID_ANY);
		wxSplitterWindow* Tools = new wxSplitterWindow(Layout, wxID_ANY);
		Preview = new WxRetailMaterialPreview(Tools, Material, this);
		Properties = new WxPropertyWindow;
		Properties->Create(Tools, this);
		Tools->SetMinimumPaneSize(1);
		Tools->SplitHorizontally(Preview, Properties, 310);
		WxLinkedObjVCHolder* Graph = new WxLinkedObjVCHolder(Layout, wxID_ANY, this);
		GraphClient = Graph->LinkedObjVC;
		Layout->SetMinimumPaneSize(1);
		Layout->SplitVertically(Tools, Graph, 360);
		wxBoxSizer* Rows = new wxBoxSizer(wxVERTICAL);
		wxButton* Apply = new wxButton(this, MaterialApply, *LocalizeUnrealEd(TEXT("Apply")));
		Rows->Add(Apply, 0, wxALL, 4);
		Rows->Add(Layout, 1, wxEXPAND);
		SetSizer(Rows);
		FWindowUtil::LoadPosSize(TEXT("MaterialEditor"), this, 128, 128, 1100, 750);
		UpdatePropertyWindow();
	}

	~WxRetailMaterialEditor() override
	{
		delete Drag;
		Properties->NotifyHook = NULL;
		Preview->CloseViewport();
		FWindowUtil::SavePosSize(TEXT("MaterialEditor"), this);
	}

	void Serialize(FArchive& Ar) override
	{
		Ar << Original << Material << Selection;
		SelectedConnector.Serialize(Ar);
		Preview->SerializePreview(Ar);
	}

	void DrawObjects(FViewport*, FCanvas* Canvas) override
	{
		Nodes.Empty();
		DrawNode(Canvas, Material);
		for (INT Index = 0; Index < Material->Expressions.Num(); ++Index)
			if (UMaterialExpression* Node = Material->Expressions(Index))
				DrawNode(Canvas, Node);
		DrawLinks(Canvas, Material);
		for (INT Index = 0; Index < Material->Expressions.Num(); ++Index)
			if (UMaterialExpression* Node = Material->Expressions(Index))
				DrawLinks(Canvas, Node);
	}

	void EmptySelection() override { Selection.Empty(); }
	void AddToSelection(UObject* Object) override { Selection.AddUniqueItem(Object); }
	void RemoveFromSelection(UObject* Object) override { Selection.RemoveItem(Object); }
	UBOOL IsInSelection(UObject* Object) const override { return Selection.ContainsItem(Object); }
	INT GetNumSelected() const override { return Selection.Num(); }

	void UpdatePropertyWindow() override
	{
		if (Selection.Num())
			Properties->SetObjectArray(Selection, TRUE, TRUE, TRUE, FALSE);
		else
			Properties->SetObject(Material, TRUE, TRUE, TRUE, FALSE);
	}

	void SetSelectedConnector(FLinkedObjectConnector& Connector) override { SelectedConnector = Connector; }
	INT GetSelectedConnectorType() override { return SelectedConnector.ConnType; }
	FColor GetMakingLinkColor() override { return FColor(0, 255, 0); }
	FIntPoint GetSelectedConnLocation(FCanvas*) override { return ConnectorPosition(SelectedConnector); }

	void MakeConnectionToConnector(FLinkedObjectConnector& Other) override
	{
		if (Other.ConnType == SelectedConnector.ConnType || !Other.ConnObj || !SelectedConnector.ConnObj ||
			Other.ConnObj == SelectedConnector.ConnObj)
			return;
		const FLinkedObjectConnector& Sink = Other.ConnType == LOC_INPUT ? Other : SelectedConnector;
		const FLinkedObjectConnector& Source = Other.ConnType == LOC_OUTPUT ? Other : SelectedConnector;
		FExpressionInput* Input = FindInput(Sink);
		UMaterialExpression* Expression = Cast<UMaterialExpression>(Source.ConnObj);
		if (!Input || !Expression)
			return;
		TArray<FExpressionOutput> Outputs;
		Expression->GetOutputs(Outputs);
		if (!Outputs.IsValidIndex(Source.ConnIndex))
			return;
		TArray<UMaterialExpression*> Seen;
		if (DependsOn(Expression, Sink.ConnObj, Seen))
			return;
		FScopedTransaction Transaction(*LocalizeUnrealEd(TEXT("MaterialEditorMakeConnection")));
		Sink.ConnObj->Modify();
		const FExpressionOutput& Output = Outputs(Source.ConnIndex);
		Input->Expression = Expression;
		Input->Mask = Output.Mask;
		Input->MaskR = Output.MaskR;
		Input->MaskG = Output.MaskG;
		Input->MaskB = Output.MaskB;
		Input->MaskA = Output.MaskA;
		RefreshGraph(TRUE);
	}

	void AltClickConnector(FLinkedObjectConnector& Connector) override
	{
		if (FExpressionInput* Input = FindInput(Connector))
		{
			FScopedTransaction Transaction(*LocalizeUnrealEd(TEXT("MaterialEditorBreakConnection")));
			Connector.ConnObj->Modify();
			Input->Expression = NULL;
			RefreshGraph(TRUE);
		}
	}

	void OpenNewObjectMenu() override
	{
		ExpressionClasses.Empty();
		wxArrayString Names;
		for (TObjectIterator<UClass> It; It; ++It)
		{
			if (It->IsChildOf(UMaterialExpression::StaticClass()) &&
				!It->HasAnyClassFlags(CLASS_Abstract | CLASS_Deprecated) &&
				!It->IsChildOf(UMaterialExpressionComment::StaticClass()) &&
				!It->IsChildOf(UMaterialExpressionCompound::StaticClass()))
			{
				ExpressionClasses.AddItem(*It);
				Names.Add(*It->GetDescription());
			}
		}
		const INT Choice = wxGetSingleChoiceIndex(*LocalizeUnrealEd(TEXT("MaterialEditorNewExpression")),
			GetTitle(), Names, this);
		if (!ExpressionClasses.IsValidIndex(Choice))
			return;
		FScopedTransaction Transaction(*LocalizeUnrealEd(TEXT("MaterialEditorNewExpression")));
		Material->Modify();
		UMaterialExpression* Node = ConstructObject<UMaterialExpression>(ExpressionClasses(Choice), Material,
			NAME_None, RF_Transactional);
		Node->EditorX = appRound((GraphClient->NewX - GraphClient->Origin2D.X) / GraphClient->Zoom2D);
		Node->EditorY = appRound((GraphClient->NewY - GraphClient->Origin2D.Y) / GraphClient->Zoom2D);
		Node->PostEditImport();
		Material->Expressions.AddItem(Node);
		Selection.Empty();
		Selection.AddItem(Node);
		UpdatePropertyWindow();
		RefreshGraph(TRUE);
	}

	void BeginTransactionOnSelected() override
	{
		if (!Drag)
			Drag = new FScopedTransaction(*LocalizeUnrealEd(TEXT("MaterialEditorMoveNode")));
		for (INT Index = 0; Index < Selection.Num(); ++Index)
			Selection(Index)->Modify();
	}

	void EndTransactionOnSelected() override
	{
		delete Drag;
		Drag = NULL;
	}

	void MoveSelectedObjects(INT X, INT Y) override
	{
		for (INT Index = 0; Index < Selection.Num(); ++Index)
		{
			if (UMaterialExpression* Expression = Cast<UMaterialExpression>(Selection(Index)))
			{
				Expression->EditorX += X;
				Expression->EditorY += Y;
			}
			else if (Selection(Index) == Material)
			{
				Material->EditorX += X;
				Material->EditorY += Y;
			}
		}
		RefreshGraph(FALSE);
	}

	void EdHandleKeyInput(FViewport*, FName Key, EInputEvent Event) override
	{
		if (Event != IE_Pressed || Key != KEY_Delete || !Selection.Num())
			return;
		FScopedTransaction Transaction(*LocalizeUnrealEd(TEXT("MaterialEditorDeleteNode")));
		Material->Modify();
		for (INT Index = 0; Index < Selection.Num(); ++Index)
		{
			UMaterialExpression* Node = Cast<UMaterialExpression>(Selection(Index));
			if (!Node)
				continue;
			TArray<FExpressionInput*> Inputs;
			GetInputs(Material, Inputs);
			BreakReferences(Inputs, Node);
			for (INT Expr = 0; Expr < Material->Expressions.Num(); ++Expr)
			{
				UMaterialExpression* Expression = Material->Expressions(Expr);
				if (Expression && Expression != Node)
				{
					Expression->Modify();
					Expression->SwapReferenceTo(Node, NULL);
				}
			}
			Material->Expressions.RemoveItem(Node);
		}
		Selection.Empty();
		UpdatePropertyWindow();
		RefreshGraph(TRUE);
	}

	void NotifyPreChange(void*, UProperty*) override { Material->PreEditChange(NULL); }
	void NotifyPostChange(void*, UProperty*) override { RefreshGraph(TRUE); }
	void NotifyExec(void* Src, const TCHAR* Cmd) override { GUnrealEd->NotifyExec(Src, Cmd); }

private:
	static void BreakReferences(const TArray<FExpressionInput*>& Inputs, const UMaterialExpression* Node)
	{
		for (INT Index = 0; Index < Inputs.Num(); ++Index)
			if (Inputs(Index) && Inputs(Index)->Expression == Node)
				Inputs(Index)->Expression = NULL;
	}

	static UBOOL DependsOn(UMaterialExpression* Expression, const UObject* Sink, TArray<UMaterialExpression*>& Seen)
	{
		if (!Expression || Seen.ContainsItem(Expression))
			return FALSE;
		if (Expression == Sink)
			return TRUE;
		Seen.AddItem(Expression);
		const TArray<FExpressionInput*> Inputs = Expression->GetInputs();
		for (INT Index = 0; Index < Inputs.Num(); ++Index)
			if (Inputs(Index) && DependsOn(Inputs(Index)->Expression, Sink, Seen))
				return TRUE;
		return FALSE;
	}

	template<class Array> void GetInputs(UObject* Object, Array& Inputs) const
	{
		if (Object == Material)
		{
			Inputs.AddItem(&Material->DiffuseColor);
			Inputs.AddItem(&Material->DiffusePower);
			Inputs.AddItem(&Material->SpecularColor);
			Inputs.AddItem(&Material->SpecularPower);
			Inputs.AddItem(&Material->Normal);
			Inputs.AddItem(&Material->EmissiveColor);
			Inputs.AddItem(&Material->Opacity);
			Inputs.AddItem(&Material->OpacityMask);
			Inputs.AddItem(&Material->Distortion);
			Inputs.AddItem(&Material->CustomLighting);
			Inputs.AddItem(&Material->TwoSidedLightingMask);
			Inputs.AddItem(&Material->TwoSidedLightingColor);
		}
		else if (UMaterialExpression* Expression = Cast<UMaterialExpression>(Object))
		{
			Inputs = Expression->GetInputs();
		}
	}

	FExpressionInput* FindInput(const FLinkedObjectConnector& Connector) const
	{
		TArray<FExpressionInput*> Inputs;
		if (Connector.ConnType == LOC_INPUT)
			GetInputs(Connector.ConnObj, Inputs);
		return Inputs.IsValidIndex(Connector.ConnIndex) ? Inputs(Connector.ConnIndex) : NULL;
	}

	FIntPoint ConnectorPosition(const FLinkedObjectConnector& Connector) const
	{
		if (const FMaterialGraphNode* Node = Nodes.Find(Connector.ConnObj))
		{
			const UBOOL bInput = Connector.ConnType == LOC_INPUT;
			const TArray<INT>& Ys = bInput ? Node->InputY : Node->OutputY;
			if (Ys.IsValidIndex(Connector.ConnIndex))
				return FIntPoint(Node->Position.X + (bInput ? -LO_CONNECTOR_LENGTH : Node->Width + LO_CONNECTOR_LENGTH), Ys(Connector.ConnIndex));
		}
		return FIntPoint(0, 0);
	}

	void DrawNode(FCanvas* Canvas, UObject* Object)
	{
		static const TCHAR* RootLabels[] = { TEXT("Diffuse Color"), TEXT("Diffuse Power"), TEXT("Specular Color"),
			TEXT("Specular Power"), TEXT("Normal"), TEXT("Emissive Color"), TEXT("Opacity"), TEXT("Opacity Mask"),
			TEXT("Distortion"), TEXT("Custom Lighting"), TEXT("Two Sided Lighting Mask"), TEXT("Two Sided Lighting Color") };
		const FColor Linked(0, 255, 0);
		const FColor Unlinked(255, 0, 0);
		UMaterialExpression* Expression = Cast<UMaterialExpression>(Object);
		FLinkedObjDrawInfo Draw;
		Draw.ObjObject = Object;
		TArray<FExpressionInput*> Inputs;
		GetInputs(Object, Inputs);
		for (INT Index = 0; Index < Inputs.Num(); ++Index)
		{
			const FString Label = Expression ? Expression->GetInputName(Index) : FString(RootLabels[Index]);
			Draw.Inputs.AddItem(FLinkedObjConnInfo(*Label, Inputs(Index) && Inputs(Index)->Expression ? Linked : Unlinked));
		}
		if (Expression)
		{
			TArray<FExpressionOutput> Outputs;
			Expression->GetOutputs(Outputs);
			for (INT Index = 0; Index < Outputs.Num(); ++Index)
				Draw.Outputs.AddItem(FLinkedObjConnInfo(*Outputs(Index).OutputName, Linked, FALSE, TRUE, 0, TRUE));
		}
		FMaterialGraphNode Layout;
		Layout.Position = Expression ? FIntPoint(Expression->EditorX, Expression->EditorY) : FIntPoint(Material->EditorX, Material->EditorY);
		const FString Title = Expression ? Expression->GetCaption() : Original->GetName();
		FLinkedObjDrawUtils::DrawLinkedObj(Canvas, Draw, *Title, Expression ? *Expression->Desc : NULL,
			FColor(255, 255, 255), IsInSelection(Object) ? FColor(255, 255, 0) : FColor(24, 24, 24),
			FColor(112, 112, 112), Layout.Position);
		Layout.Width = Draw.DrawWidth;
		Layout.InputY = Draw.InputY;
		Layout.OutputY = Draw.OutputY;
		Nodes.Set(Object, Layout);
	}

	void DrawLinks(FCanvas* Canvas, UObject* Object)
	{
		TArray<FExpressionInput*> Inputs;
		GetInputs(Object, Inputs);
		for (INT Index = 0; Index < Inputs.Num(); ++Index)
		{
			const FExpressionInput* Input = Inputs(Index);
			if (!Input || !Input->Expression || !Nodes.Find(Input->Expression))
				continue;
			TArray<FExpressionOutput> Outputs;
			Input->Expression->GetOutputs(Outputs);
			for (INT Out = 0; Out < Outputs.Num(); ++Out)
			{
				const FExpressionOutput& Output = Outputs(Out);
				if (Input->Mask != Output.Mask || Input->MaskR != Output.MaskR || Input->MaskG != Output.MaskG ||
					Input->MaskB != Output.MaskB || Input->MaskA != Output.MaskA)
					continue;
				const FIntPoint A = ConnectorPosition(FLinkedObjectConnector(Input->Expression, LOC_OUTPUT, Out));
				const FIntPoint B = ConnectorPosition(FLinkedObjectConnector(Object, LOC_INPUT, Index));
				const FVector2D Tangent(Abs(B.X - A.X), 0.f);
				if (Canvas->IsHitTesting())
					Canvas->SetHitProxy(new HLinkedObjLineProxy(Input->Expression, Out, Object, Index));
				FLinkedObjDrawUtils::DrawSpline(Canvas, A, Tangent, B, Tangent, FColor(0, 255, 0), TRUE);
				if (Canvas->IsHitTesting())
					Canvas->SetHitProxy(NULL);
				break;
			}
		}
	}

	void RefreshGraph(UBOOL bCompile)
	{
		bDirty = TRUE;
		if (bCompile)
			Material->PostEditChange();
		Preview->RefreshPreview();
		if (GraphClient->Viewport)
			GraphClient->Viewport->Invalidate();
	}

	void Apply()
	{
		if (!bDirty)
			return;
		FGlobalComponentReattachContext Reattach;
		Material->bIsPreviewMaterial = FALSE;
		UMaterial* Applied = static_cast<UMaterial*>(UObject::StaticDuplicateObject(Material, Material,
			Original->GetOuter(), *Original->GetName(), ~0, Original->GetClass()));
		Material->bIsPreviewMaterial = TRUE;
		if (Applied)
		{
			Original = Applied;
			Original->SetFlags(RF_Standalone);
			Original->PostEditChange();
			Original->MarkPackageDirty();
			for (TObjectIterator<UMaterialInstance> It; It; ++It)
				if (It->IsDependent(Original))
					It->InitStaticPermutation();
			bDirty = FALSE;
			GCallbackEvent->Send(CALLBACK_RedrawAllViewports);
		}
	}

	void OnApply(wxCommandEvent&) { Apply(); }
	void OnClose(wxCloseEvent& Event)
	{
		if (bDirty && Event.CanVeto())
		{
			const int Choice = wxMessageBox(*LocalizeUnrealEd(TEXT("MaterialEditorApplyChanges")), GetTitle(),
				wxYES_NO | wxCANCEL | wxICON_QUESTION, this);
			if (Choice == wxCANCEL)
			{
				Event.Veto();
				return;
			}
			if (Choice == wxYES)
				Apply();
		}
		Event.Skip();
	}

	UMaterial* Original;
	UMaterial* Material;
	WxRetailMaterialPreview* Preview;
	WxPropertyWindow* Properties;
	FLinkedObjViewportClient* GraphClient;
	TArray<UObject*> Selection;
	FLinkedObjectConnector SelectedConnector;
	TArray<UClass*> ExpressionClasses;
	TMap<UObject*, FMaterialGraphNode> Nodes;
	FScopedTransaction* Drag;
	UBOOL bDirty;
	DECLARE_EVENT_TABLE()
};

BEGIN_EVENT_TABLE(WxRetailMaterialEditor, WxTrackableFrame)
	EVT_BUTTON(MaterialApply, WxRetailMaterialEditor::OnApply)
	EVT_CLOSE(WxRetailMaterialEditor::OnClose)
END_EVENT_TABLE()

wxMenu* CreateMaterialMenu(const TCHAR* Label, UBOOL bAllowConstant)
{
	wxMenu* Menu = UE3::RetailUnrealEd::CreateAssetEditorMenu(*LocalizeUnrealEd(Label));
	Menu->AppendSeparator();
	if (bAllowConstant)
		Menu->Append(MaterialCreateConstant, *LocalizeUnrealEd(TEXT("ObjectContext_CreateNewMaterialInstanceConstant")));
	Menu->Append(MaterialCreateTimeVarying, *LocalizeUnrealEd(TEXT("ObjectContext_CreateNewMaterialInstanceTimeVarying")));
	return Menu;
}

void CreateMaterialInstance(UMaterialInterface* Parent, UBOOL bTimeVarying)
{
	if (Parent->GetOutermost()->PackageFlags & PKG_Cooked)
		return;
	UClass* InstanceClass = bTimeVarying ? UMaterialInstanceTimeVarying::StaticClass() : UMaterialInstanceConstant::StaticClass();
	WxDlgPackageGroupName Dialog;
	Dialog.SetTitle(*LocalizeUnrealEd(bTimeVarying ? TEXT("CreateNewMaterialInstanceTimeVarying") :
		TEXT("CreateNewMaterialInstanceConstant")));
	if (Dialog.ShowModal(Parent->GetOutermost()->GetName(), Parent->GetOuter()->GetOuter() ?
		Parent->GetFullGroupName(1) : FString(), FString::Printf(TEXT("%s_INST"), *Parent->GetName())) != wxID_OK)
		return;
	UPackage* Package;
	FString Name;
	if (Dialog.ProcessNewAssetDlg(&Package, &Name, FALSE, InstanceClass))
	{
		UMaterialInstance* Instance = ConstructObject<UMaterialInstance>(InstanceClass, Package,
			FName(*Name), RF_Public | RF_Standalone | RF_Transactional);
		Instance->SetParent(Parent);
		Instance->MarkPackageDirty();
		GCallbackEvent->Send(CALLBACK_RefreshEditor);
	}
}

void ApplyMaterialBrowserCommand(INT Command, TArray<UObject*>& Objects, UBOOL bAllowConstant)
{
	if (Command != MaterialCreateTimeVarying && (!bAllowConstant || Command != MaterialCreateConstant))
		return;
	for (INT Index = 0; Index < Objects.Num(); ++Index)
		if (UMaterialInterface* Parent = Cast<UMaterialInterface>(Objects(Index)))
			CreateMaterialInstance(Parent, Command == MaterialCreateTimeVarying);
}
}

class UGenericBrowserType_Material : public UGenericBrowserType
{
	DECLARE_CLASS(UGenericBrowserType_Material,UGenericBrowserType,0,UnrealEd)
	void Init() override
	{
		SupportInfo.AddItem(FGenericBrowserTypeInfo(UMaterial::StaticClass(), FColor(0,255,0), this, 0,
			CreateMaterialMenu(TEXT("ObjectContext_EditUsingMaterialEditor"), TRUE)));
	}
	UBOOL ShowObjectEditor(UObject* Object) override
	{
		UMaterial* Solid = Cast<UMaterial>(Object);
		if (!Solid)
			return FALSE;
		(new WxRetailMaterialEditor(GApp->EditorFrame, Solid))->Show(TRUE);
		return TRUE;
	}
	void InvokeCustomCommand(INT Command, TArray<UObject*>& Objects) override
	{
		ApplyMaterialBrowserCommand(Command, Objects, TRUE);
	}
};

class UGenericBrowserType_DecalMaterial : public UGenericBrowserType
{
	DECLARE_CLASS(UGenericBrowserType_DecalMaterial,UGenericBrowserType,0,UnrealEd)
	void Init() override
	{
		SupportInfo.AddItem(FGenericBrowserTypeInfo(UDecalMaterial::StaticClass(), FColor(192,255,192), this, 0,
			CreateMaterialMenu(TEXT("ObjectContext_EditUsingMaterialEditor"), TRUE)));
	}
	UBOOL ShowObjectEditor(UObject* Object) override
	{
		(new WxRetailMaterialEditor(GApp->EditorFrame, CastChecked<UDecalMaterial>(Object)))->Show(TRUE);
		return TRUE;
	}
	void InvokeCustomCommand(INT Command, TArray<UObject*>& Objects) override
	{
		if (Command == MaterialCreateConstant || Command == MaterialCreateTimeVarying)
			ApplyMaterialBrowserCommand(Command, Objects, TRUE);
		else
			Super::InvokeCustomCommand(Command, Objects);
	}
};

class UGenericBrowserType_MaterialInstanceConstant : public UGenericBrowserType
{
	DECLARE_CLASS(UGenericBrowserType_MaterialInstanceConstant,UGenericBrowserType,0,UnrealEd)
	void Init() override
	{
		SupportInfo.AddItem(FGenericBrowserTypeInfo(UMaterialInstanceConstant::StaticClass(), FColor(0,128,0), this, 0,
			CreateMaterialMenu(TEXT("ObjectContext_EditUsingMaterialInstanceEditor"), TRUE)));
	}
	UBOOL ShowObjectEditor(UObject* Object) override
	{
		UMaterialInstanceConstant* Source = Cast<UMaterialInstanceConstant>(Object);
		if (!Source)
			return FALSE;
		auto* Parameters = ConstructObject<UMaterialEditorInstanceConstant>(UMaterialEditorInstanceConstant::StaticClass());
		Parameters->SetSourceInstance(Source);
		(new WxRetailMaterialInstanceEditor(GApp->EditorFrame, Source, Parameters, TEXT("MaterialInstanceConstantEditor")))->Show(TRUE);
		return TRUE;
	}
	void InvokeCustomCommand(INT Command, TArray<UObject*>& Objects) override
	{
		ApplyMaterialBrowserCommand(Command, Objects, TRUE);
	}
};

class UGenericBrowserType_MaterialInstanceTimeVarying : public UGenericBrowserType
{
	DECLARE_CLASS(UGenericBrowserType_MaterialInstanceTimeVarying,UGenericBrowserType,0,UnrealEd)
	void Init() override
	{
		SupportInfo.AddItem(FGenericBrowserTypeInfo(UMaterialInstanceTimeVarying::StaticClass(), FColor(0,128,0), this, 0,
			CreateMaterialMenu(TEXT("ObjectContext_EditUsingMaterialInstanceEditor"), FALSE)));
	}
	UBOOL ShowObjectEditor(UObject* Object) override
	{
		UMaterialInstanceTimeVarying* Source = Cast<UMaterialInstanceTimeVarying>(Object);
		if (!Source)
			return FALSE;
		auto* Parameters = ConstructObject<UMaterialEditorInstanceTimeVarying>(UMaterialEditorInstanceTimeVarying::StaticClass());
		Parameters->SetSourceInstance(Source);
		(new WxRetailMaterialInstanceEditor(GApp->EditorFrame, Source, Parameters, TEXT("MaterialInstanceTimeVaryingEditor")))->Show(TRUE);
		return TRUE;
	}
	void InvokeCustomCommand(INT Command, TArray<UObject*>& Objects) override
	{
		ApplyMaterialBrowserCommand(Command, Objects, FALSE);
	}
};

IMPLEMENT_CLASS(UGenericBrowserType_Material);
IMPLEMENT_CLASS(UGenericBrowserType_DecalMaterial);
IMPLEMENT_CLASS(UGenericBrowserType_MaterialInstanceConstant);
IMPLEMENT_CLASS(UGenericBrowserType_MaterialInstanceTimeVarying);
static_assert(sizeof(UGenericBrowserType_Material) == 0x58);
static_assert(sizeof(UGenericBrowserType_DecalMaterial) == 0x58);
static_assert(sizeof(UGenericBrowserType_MaterialInstanceConstant) == 0x58);
static_assert(sizeof(UGenericBrowserType_MaterialInstanceTimeVarying) == 0x58);

namespace UE3::RetailUnrealEd
{
UClass* StaticClassMaterialEditorMeshComponent() { return UMaterialEditorMeshComponent::StaticClass(); }
UClass* StaticClassGenericBrowserType_DecalMaterial() { return UGenericBrowserType_DecalMaterial::StaticClass(); }
UClass* StaticClassMaterialEditorSkeletalMeshComponent() { return UMaterialEditorSkeletalMeshComponent::StaticClass(); }
UClass* StaticClassGenericBrowserType_Material() { return UGenericBrowserType_Material::StaticClass(); }
UClass* StaticClassGenericBrowserType_MaterialInstanceConstant() { return UGenericBrowserType_MaterialInstanceConstant::StaticClass(); }
UClass* StaticClassGenericBrowserType_MaterialInstanceTimeVarying() { return UGenericBrowserType_MaterialInstanceTimeVarying::StaticClass(); }
}
