class Commandlet extends Object
	abstract
	transient
	native;

var const localized string HelpDescription, HelpUsage, HelpWebLink;
var const localized array<string> HelpParamNames, HelpParamDescriptions;
var bool IsServer, IsClient, IsEditor, LogToConsole, ShowErrorCount;

native event int Main(string Params);

cpptext
{

	static void ParseCommandLine( const TCHAR* CmdLine, TArray<FString>& Tokens, TArray<FString>& Switches )
	{
		FString NextToken;
		while ( ParseToken(CmdLine, NextToken, FALSE) )
		{
			if ( **NextToken == TCHAR('-') || **NextToken == TCHAR('/') )
			{
				new(Switches) FString(NextToken.Mid(1));
			}
			else
			{
				new(Tokens) FString(NextToken);
			}
		}
	}

	void StaticInitialize() {}

	virtual void CreateCustomEngine() {}
}

defaultproperties
{
	IsServer=true
	IsClient=true
	IsEditor=true
	ShowErrorCount=true
}
