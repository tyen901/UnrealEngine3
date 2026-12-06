class GameMessage extends LocalMessage;

var const localized string SwitchLevelMessage;
var const localized string LeftMessage;
var const localized string FailedTeamMessage;
var const localized string FailedPlaceMessage;
var const localized string FailedSpawnMessage;
var const localized string EnteredMessage;
var const localized string MaxedOutMessage;
var const localized string ArbitrationMessage;
var const localized string OvertimeMessage;
var const localized string GlobalNameChange;
var const localized string NewTeamMessage;
var const localized string NewTeamMessageTrailer;
var const localized string NoNameChange;
var const localized string VoteStarted;
var const localized string VotePassed;
var const localized string MustHaveStats;
var const localized string CantBeSpectator;
var const localized string CantBePlayer;
var const localized string BecameSpectator;
var const localized string NewPlayerMessage;
var const localized string KickWarning;
var const localized string NewSpecMessage;
var const localized string SpecEnteredMessage;

static function string GetString(optional int Switch, optional bool bPRI1HUD, optional PlayerReplicationInfo RelatedPRI_1, optional PlayerReplicationInfo RelatedPRI_2, optional Object OptionalObject)
{
	switch (Switch)
	{
	case 0:
		return default.OvertimeMessage;
	case 1:
		if (RelatedPRI_1 == None)
		{
			return default.NewPlayerMessage;
		}
		return RelatedPRI_1.GetPlayerAlias() $ default.EnteredMessage;
	case 2:
		if (RelatedPRI_1 == None)
		{
			return "";
		}
		return RelatedPRI_1.OldName @ default.GlobalNameChange @ RelatedPRI_1.GetPlayerAlias();
	case 3:
		if (RelatedPRI_1 == None || OptionalObject == None)
		{
			return "";
		}
		return (RelatedPRI_1.GetPlayerAlias() @ default.NewTeamMessage
			@ TeamInfo(OptionalObject).GetHumanReadableName()) $ default.NewTeamMessageTrailer;
	case 4:
		if (RelatedPRI_1 == None)
		{
			return "";
		}
		return RelatedPRI_1.GetPlayerAlias() $ default.LeftMessage;
	case 5:
		return default.SwitchLevelMessage;
	case 6:
		return default.FailedTeamMessage;
	case 7:
		return default.MaxedOutMessage;
	case 8:
		return default.NoNameChange;
	case 9:
		return RelatedPRI_1.GetPlayerAlias() @ default.VoteStarted;
	case 10:
		return default.VotePassed;
	case 11:
		return default.MustHaveStats;
	case 12:
		return default.CantBeSpectator;
	case 13:
		return default.CantBePlayer;
	case 14:
		return RelatedPRI_1.GetPlayerAlias() @ default.BecameSpectator;
	case 15:
		return default.KickWarning;
	case 16:
		if (RelatedPRI_1 == None)
		{
			return default.NewSpecMessage;
		}
		return RelatedPRI_1.GetPlayerAlias() $ default.SpecEnteredMessage;
	}
	return "";
}
