UBOOL UEditorViewportInput::Exec(const TCHAR* Cmd, FOutputDevice& Ar)
{
	if (CurrentEvent == IE_Pressed || (CurrentEvent == IE_Released && ParseCommand(&Cmd,TEXT("OnRelease"))))
	{
		if (Editor->Exec(Cmd, Ar))
		{
			return TRUE;
		}
	}

	return Super::Exec(Cmd, Ar);
}
