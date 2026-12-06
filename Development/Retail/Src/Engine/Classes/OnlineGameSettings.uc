class OnlineGameSettings extends Settings
	native
	dependson(OnlineSubsystem);

var databinding int NumPublicConnections;
var databinding int NumPrivateConnections;
var databinding int NumOpenPublicConnections;
var databinding int NumOpenPrivateConnections;
var const byte ServerNonce[8];
var int MaxSearchResults;
var databinding bool bShouldAdvertise;
var databinding bool bIsLanMatch;
var databinding bool bUsesStats;
var databinding bool bAllowJoinInProgress;
var databinding bool bAllowInvites;
var databinding bool bUsesPresence;
var databinding bool bAllowJoinViaPresence;
var databinding bool bUsesArbitration;
var const bool bWasFromInvite;
var databinding bool bIsDedicated;
var databinding bool bIsListPlay;
var databinding bool bIsGoldOnlyListPlay;
var databinding string OwningPlayerName;
var OnlineSubsystem.UniqueNetId OwningPlayerId;
var databinding int PingInMs;
var databinding float AverageSkillRating;

defaultproperties
{
	bShouldAdvertise=True
	bUsesStats=True
	bAllowJoinInProgress=True
	bAllowInvites=True
	bUsesPresence=True
	bAllowJoinViaPresence=True
}
