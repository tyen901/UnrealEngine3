BEGIN_EVENT_TABLE(WxDlgGenericStringEntry, wxDialog)
	EVT_BUTTON( wxID_OK, WxDlgGenericStringEntry::OnOK )
END_EVENT_TABLE()

/**
 * @param	LocalizeWindow	When TRUE, the window will be localized; Un-localized, otherwise. 
 */
WxDlgGenericStringEntry::WxDlgGenericStringEntry( UBOOL LocalizeWindow /*= TRUE*/ )
:	bLocalizeWindow(LocalizeWindow)
{
	const bool bSuccess = wxXmlResource::Get()->LoadDialog( this, GetEditorFrame(), TEXT("ID_GENERICSTRINGENTRY") );
	check( bSuccess );

	StringEntry = (wxTextCtrl*)FindWindow( XRCID( "IDEC_STRINGENTRY" ) );
	check( StringEntry != NULL );
	StringCaption = (wxStaticText*)FindWindow( XRCID( "IDEC_STRINGCAPTION" ) );
	check( StringCaption != NULL );

	ADDEVENTHANDLER( XRCID("IDEC_STRINGENTRY"), wxEVT_COMMAND_TEXT_ENTER, &WxDlgGenericStringEntry::OnOK );

	EnteredString = FString( TEXT("") );

	FWindowUtil::LoadPosSize( TEXT("DlgGenericStringEntry"), this );
}

WxDlgGenericStringEntry::~WxDlgGenericStringEntry()
{
	FWindowUtil::SavePosSize( TEXT("DlgGenericStringEntry"), this );
}

int WxDlgGenericStringEntry::ShowModal(const TCHAR* DialogTitle, const TCHAR* Caption, const TCHAR* DefaultString)
{
	SetTitle( DialogTitle );
	StringCaption->SetLabel( Caption );

	if( bLocalizeWindow )
	{
		FLocalizeWindow( this );
	}

	StringEntry->SetValue( DefaultString );

	return wxDialog::ShowModal();
}

void WxDlgGenericStringEntry::OnOK( wxCommandEvent& In )
{
	EnteredString = StringEntry->GetValue().c_str();

	wxDialog::AcceptAndClose();
}
