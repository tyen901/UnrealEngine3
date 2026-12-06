class UIGameInfoSummary extends UIResourceDataProvider
	transient
	config(Game)
	perobjectconfig
	hidecategories(Object, UIRoot);

var config string ClassName;
var config string GameAcronym;
var config string MapPrefix;
var config bool bIsTeamGame;
var config bool bIsDisabled;
var const config localized string GameName;
var const config localized string Description;

event bool IsProviderDisabled()
{
	return bIsDisabled;
}
