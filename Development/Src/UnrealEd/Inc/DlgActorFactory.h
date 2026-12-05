/*=============================================================================
	DlgActorFactory.h: UnrealEd General Purpose Actor Factory Dialog
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#ifndef __DLGACTORFACTORY_H__
#define __DLGACTORFACTORY_H__

/**
  * UnrealEd General Purpose Actor Factory Dialog.
  */
class WxDlgActorFactory : public wxDialog
{
public:
	WxDlgActorFactory();
	~WxDlgActorFactory();

	/** 
	  * Displays the dialog using the passed in factory's properties.
	  *
	  * @param InFactory  Actor factory to use for displaying properties.
	  */
#if UE3_RETAIL_TD
	void ShowDialog(UActorFactory* InFactory);
#else
	void ShowDialog(UActorFactory* InFactory, UBOOL bInReplace = FALSE);
#endif

private:
	UActorFactory* Factory;
#if UE3_RETAIL_TD
	class WxPropertyWindow* PropertyWindow;
#else
	WxPropertyWindowHost* PropertyWindow;
#endif
	wxStaticText *NameText;
#if !UE3_RETAIL_TD
	/** whether this option is a "Replace Actor" (TRUE) or "Add Actor" (FALSE) */
	UBOOL bIsReplaceOp;
	void OnClose( wxCloseEvent& CloseEvent );
#endif

	void OnOK( wxCommandEvent& In );

	DECLARE_EVENT_TABLE()
};



#endif

