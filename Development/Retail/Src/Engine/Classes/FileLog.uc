class FileLog extends FileWriter
	native
	notplaceable
	hidecategories(Navigation, Movement, Collision);

function OpenLog(coerce string LogFilename, optional string extension, optional bool bUnique)
{
	OpenFile(LogFilename, 0, extension, bUnique);
}

function CloseLog()
{
	CloseFile();
}

defaultproperties
{
	begin object name="Sprite"
	end object
	Components(0)=Sprite
}
