/**
 * Localizes a window and all of its child windows.
 *
 * @param	InWin	The window to localize
 * @param	bOptional	TRUE to skip controls which do not have localized text (otherwise the <?int?bleh.bleh> string is assigned to the label)
 * @param	bFixUnderscores	TRUE to replace & characters with _ characters (workaround for .wxrc loading bug)
 */
void FLocalizeWindow( wxWindow* InWin, UBOOL bOptional, UBOOL bFixUnderscores )
{
	FLocalizeWindowLabel( InWin, bOptional, bFixUnderscores );
	FLocalizeChildren( InWin, bOptional, bFixUnderscores );
}

/**
 * Localizes a window Label.
 *
 * @param	InWin		The window to localize.  Must be valid.
 * @param	bOptional	TRUE to skip controls which do not have localized text (otherwise the <?int?bleh.bleh> string is assigned to the label)
 * @param	bFixUnderscores	TRUE to replace & characters with _ characters (workaround for .wxrc loading bug)
 */
void FLocalizeWindowLabel( wxWindow* InWin, UBOOL bOptional, UBOOL bFixUnderscores )
{
	check( InWin );
	FString label = InWin->GetLabel().c_str();
	if( label.Len() )
	{
		if( bFixUnderscores )
		{
			// Replace '&' characters with '_' characters, since they get mangled by
			// WxWidgets when loading from .xrc files
			label.ReplaceInline( TEXT( "&" ), TEXT( "_" ) );
		}
		FString WindowLabel = Localize( "UnrealEd", TCHAR_TO_ANSI( *label ), GPackage, NULL, bOptional );

		// if bOptional is TRUE, and this control's label isn't localized, WindowLabel should be empty
		if ( WindowLabel.Len() > 0 || !bOptional )
		{
			InWin->SetLabel( *WindowLabel );
		}
	}
}

/**
 * Localizes the child controls within a window, but not the window itself.
 *
 * @param	InWin		The window whose children to localize.  Must be valid.
 * @param	bOptional	TRUE to skip controls which do not have localized text (otherwise the <?int?bleh.bleh> string is assigned to the label)
 * @param	bFixUnderscores	TRUE to replace & characters with _ characters (workaround for .wxrc loading bug)
 */
void FLocalizeChildren( wxWindow* InWin, UBOOL bOptional, UBOOL bFixUnderscores )
{
	wxWindow* child;

    for( wxWindowList::compatibility_iterator node = InWin->GetChildren().GetFirst() ; node ; node = node->GetNext() )
    {
        child = node->GetData();
		FLocalizeWindowLabel( child, bOptional, bFixUnderscores );

		if( child->GetChildren().GetFirst() != NULL )
		{
			FLocalizeChildren( child, bOptional, bFixUnderscores );
		}
    }
}
