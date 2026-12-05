/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#pragma once

class WxDlgGenericStringEntry : public wxDialog
{
public:
	/**
	 * @param	LocalizeWindow	When TRUE, the window will be localized; Un-localized, otherwise.
	 */
	WxDlgGenericStringEntry( UBOOL LocalizeWindow = TRUE );
	virtual ~WxDlgGenericStringEntry();

	const FString& GetEnteredString() const
	{
		return EnteredString;
	}
	wxTextCtrl& GetStringEntry() const
	{
		return *StringEntry;
	}
	wxStaticText& GetStringCaption() const
	{
		return *StringCaption;
	}

	int ShowModal( const TCHAR* DialogTitle, const TCHAR* Caption, const TCHAR* DefaultString );
private:
	using wxDialog::ShowModal;		// Hide parent implementation
public:

	void Init();

private:
	FString			EnteredString;
	wxTextCtrl		*StringEntry;
	wxStaticText	*StringCaption;

	/** When TRUE, the window will be localized; Un-localized, otherwise.  */
	UBOOL			bLocalizeWindow;

	void OnOK( wxCommandEvent& In );

	DECLARE_EVENT_TABLE()
};
