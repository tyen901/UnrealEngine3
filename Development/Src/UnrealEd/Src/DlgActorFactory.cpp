/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#if UE3_RETAIL_TD
#include "RetailEditorFrame.h"
#include "RetailUnrealEdEngine.h"
#include "Properties.h"
#include "ScopedTransaction.h"
#else
#include "UnrealEd.h"
#endif
#include "DlgActorFactory.h"
#if !UE3_RETAIL_TD
#include "PropertyWindow.h"
#endif

BEGIN_EVENT_TABLE(WxDlgActorFactory, wxDialog)
	EVT_BUTTON( wxID_OK, WxDlgActorFactory::OnOK )
#if !UE3_RETAIL_TD
	EVT_CLOSE( WxDlgActorFactory::OnClose )
#endif
END_EVENT_TABLE()

WxDlgActorFactory::WxDlgActorFactory()
{
	const bool bSuccess = wxXmlResource::Get()->LoadDialog( this, GApp->EditorFrame, TEXT("ID_DLG_ACTOR_FACTORY") );
	check( bSuccess );

	NameText = (wxStaticText*)FindWindow( XRCID( "IDEC_NAME" ) );
	check( NameText != NULL );

	Factory = NULL;
#if !UE3_RETAIL_TD
	bIsReplaceOp = FALSE;
#endif

	FWindowUtil::LoadPosSize( TEXT("DlgActorFactory"), this );
	FLocalizeWindow( this );

	// Replace the placeholder window with a property window
#if UE3_RETAIL_TD
	PropertyWindow = new WxPropertyWindow;
#else
	PropertyWindow = new WxPropertyWindowHost;
#endif
	PropertyWindow->Create( this, GUnrealEd );
	wxWindow* win = (wxWindow*)FindWindow( XRCID( "ID_PROPERTY_WINDOW" ) );
	check( win != NULL );
	const wxRect rc = win->GetRect();
	PropertyWindow->SetSize( rc );
	win->Show(0);
}

WxDlgActorFactory::~WxDlgActorFactory()
{
	FWindowUtil::SavePosSize( TEXT("DlgActorFactory"), this );
}

#if UE3_RETAIL_TD
void WxDlgActorFactory::ShowDialog(UActorFactory* InFactory)
{
	Factory = InFactory;
	PropertyWindow->SetObject(Factory, TRUE, TRUE, FALSE, FALSE);
	NameText->SetLabel(*Factory->MenuName);
	wxDialog::Show(true);
}

namespace
{
void PlaceActorFromFactory(UUnrealEdEngine& Editor, UActorFactory& Factory)
{
	Factory.AutoFillFields(Editor.GetSelectedObjects());

	FString Error;
	if (!Factory.CanCreateActor(Error))
	{
		appMsgf(AMT_OK, *LocalizeUnrealEd(*Error));
		return;
	}

	const FVector GridOrigin(0, 0, 0);
	Editor.Constraints.Snap(Editor.ClickLocation, GridOrigin);
	AActor* DefaultActor = Factory.GetDefaultActor();
	FVector Extent = DefaultActor->GetCylinderExtent();

	UPrimitiveComponent* Collision = DefaultActor->CollisionComponent;
	if (Extent.IsZero() && DefaultActor->bCollideWhenPlacing && Collision)
	{
		FBox Box(0);
		if (Collision->CollideActors)
		{
			const FBoxSphereBounds Bounds = Collision->Bounds;
			Collision->UpdateBounds();
			Box = Collision->Bounds.GetBox();
			Collision->Bounds = Bounds;
		}
		const FVector BoxExtent = Box.GetExtent();
		const FLOAT Radius = appSqrt(Square(BoxExtent.X) + Square(BoxExtent.Y));
		Extent = FVector(Radius, Radius, BoxExtent.Z);
	}

	const FVector Normal(Editor.ClickPlane);
	FVector Placement = Editor.ClickLocation + Normal * (FBoxPushOut(Normal, Extent) + 0.1f);
	Editor.Constraints.Snap(Placement, GridOrigin);

	AActor* Actor;
	{
		const FScopedTransaction Transaction(TEXT("Create Actor"));
		Actor = Factory.CreateActor(&Placement, NULL, NULL);
		if (Actor)
		{
			Editor.SelectNone(FALSE, TRUE);
			Editor.SelectActor(Actor, TRUE, NULL, TRUE);
			Actor->InvalidateLightingCache();
			Actor->PostEditMove(TRUE);
		}
	}
	Editor.RedrawLevelEditingViewports();
	if (Actor)
	{
		Actor->MarkPackageDirty();
		GCallbackEvent->Send(CALLBACK_LevelDirtied);
		GCallbackEvent->Send(CALLBACK_RefreshEditor_LevelBrowser);
	}
}
}

void WxDlgActorFactory::OnOK(wxCommandEvent&)
{
	FString Error(TEXT("Error_CouldNotCreateActor"));
	if (Factory->CanCreateActor(Error))
	{
		PlaceActorFromFactory(*GUnrealEd, *Factory);
	}
	else
	{
		appMsgf(AMT_OK, *LocalizeUnrealEd(*Error));
	}
	AcceptAndClose();
}
#else
void WxDlgActorFactory::ShowDialog(UActorFactory* InFactory, UBOOL bInReplace)
{
	Factory = InFactory;
	bIsReplaceOp = bInReplace;
	PropertyWindow->SetObject( Factory, EPropertyWindowFlags::Sorted );
	NameText->SetLabel( *(Factory->MenuName) );

	wxDialog::Show( TRUE );
}

void WxDlgActorFactory::OnOK( wxCommandEvent& In )
{
	// Provide a default error value, in case the actor factor doesn't specify one.
	FString ActorErrorMsg( TEXT("Error_CouldNotCreateActor") );

	if( Factory->CanCreateActor( ActorErrorMsg ) )
	{
		if (bIsReplaceOp)
		{
			GEditor->ReplaceSelectedActors(Factory, NULL);
		}
		else
		{
			const UBOOL bIgnoreCanCreate = FALSE;
			const UBOOL bUseSurfaceOrientation = FALSE;

			// NOTE: We ignore the current selection as we presume that the factory dialog has been populated
			//		 with the desired object properties already.  Also, the current selection may not match
			//		 the desired object and we don't want it to overwrite the user's choice
			const UBOOL bUseCurrentSelection = FALSE;
			GEditor->UseActorFactory( Factory, bIgnoreCanCreate, bUseSurfaceOrientation, bUseCurrentSelection );
		}
	}
	else
	{
		appMsgf( AMT_OK, *LocalizeUnrealEd( *ActorErrorMsg ) );
	}

	wxDialog::AcceptAndClose();
}

void WxDlgActorFactory::OnClose( wxCloseEvent& CloseEvent )
{
	if ( Factory != NULL )
	{
		// clear any factory references to the selected objects
		Factory->ClearFields();
	}

	this->Destroy();
}
#endif
