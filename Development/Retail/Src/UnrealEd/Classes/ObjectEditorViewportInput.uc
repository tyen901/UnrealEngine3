class ObjectEditorViewportInput extends EditorViewportInput
	transient
	config(Input)
	native;

cpptext
{
	virtual UBOOL Exec(const TCHAR* Cmd, FOutputDevice& Ar);
}

defaultproperties
{
	Bindings.Empty()
	Bindings.Add((Name=Y,Command="TRANSACTION REDO",Control=True))
	Bindings.Add((Name=Z,Command="TRANSACTION REDO",Control=True,Shift=True))
	Bindings.Add((Name=Z,Command="TRANSACTION UNDO",Control=True))
}
