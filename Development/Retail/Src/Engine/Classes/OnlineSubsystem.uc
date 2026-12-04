class OnlineSubsystem extends Object
	native
	abstract
	inherits(FTickableObject)
	dependson(Settings);

var OnlineAccountInterface AccountInterface;
var OnlinePlayerInterface PlayerInterface;
var OnlinePlayerInterfaceEx PlayerInterfaceEx;
var OnlineSystemInterface SystemInterface;
var OnlineGameInterface GameInterface;
var OnlineContentInterface ContentInterface;
var OnlineVoiceInterface VoiceInterface;
var OnlineStatsInterface StatsInterface;
var OnlineNewsInterface NewsInterface;
var OnlinePlayGroupInterface PlayGroupInterface;
var OnlineFileLockerInterface FileLockerInterface;

struct native UniqueNetId
{
	var byte Uid[8];
};

enum ELoginStatus
{
	LS_NotLoggedIn,
	LS_UsingLocalProfile,
	LS_LoggedIn
};

enum EFeaturePrivilegeLevel
{
	FPL_Disabled,
	FPL_EnabledFriendsOnly,
	FPL_Enabled
};

struct native FriendsQuery
{
	var UniqueNetId UniqueId;
	var bool bIsFriend;
};

enum ENetworkNotificationPosition
{
	NNP_TopLeft,
	NNP_TopCenter,
	NNP_TopRight,
	NNP_CenterLeft,
	NNP_Center,
	NNP_CenterRight,
	NNP_BottomLeft,
	NNP_BottomCenter,
	NNP_BottomRight
};

enum EOnlineGameState
{
	OGS_NoSession,
	OGS_Pending,
	OGS_InProgress,
	OGS_Ending,
	OGS_Ended
};

enum EOnlineEnumerationReadState
{
	OERS_NotStarted,
	OERS_InProgress,
	OERS_Done,
	OERS_Failed
};

struct native OnlineFriend
{
	var const UniqueNetId UniqueId;
	var const string NickName;
	var const string PresenceInfo;
	var const bool bIsOnline;
	var const bool bIsPlaying;
	var const bool bIsPlayingThisGame;
	var const bool bIsJoinable;
	var const bool bHasVoiceSupport;
};

struct native OnlinePlayer
{
	var const UniqueNetId UniqueId;
	var const string NickName;
	var const string PresenceInfo;
	var const bool bIsOnline;
	var const bool bIsPlaying;
	var const bool bIsPlayingThisGame;
	var const bool bIsJoinable;
	var const bool bHasVoiceSupport;
};

enum PlayGroupLeaveReason
{
	kPGLR_Disconnected,
	kPGLR_Kicked
};

struct native PlayGroupListEntry
{
	var UniqueNetId UserId;
	var bool IsLeader;
};

struct native PlayGroupCreateParams
{
	var int Size;
	var bool bInviteOnly;
	var bool bAutoJoinFriends;
	var bool bAutoJoinRecentPlayers;
	var bool bAutoJoinMembersFriends;
	var bool bAutoJoinMembersRecentPlayers;

	structdefaultproperties
	{
		Size=6
		bInviteOnly=true
	}
};

struct native OnlineFileLockerFileInfo
{
	var string Filename;
	var string Description;
	var int Meta;
};

struct native OnlineFileLockerFile
{
	var array<byte> Bytes;
	var OnlineFileLockerFileInfo Info;
};

struct native OnlineContent
{
	var int UserIndex;
	var string FriendlyName;
	var string ContentPath;
	var array<string> ContentPackages;
	var array<string> ContentFiles;
};

enum EOnlineServerConnectionStatus
{
	OSCS_NotConnected,
	OSCS_Connected,
	OSCS_ConnectionDropped,
	OSCS_NoNetworkConnection,
	OSCS_ServiceUnavailable,
	OSCS_UpdateRequired,
	OSCS_ServersTooBusy,
	OSCS_DuplicateLoginDetected,
	OSCS_InvalidUser
};

enum ENATType
{
	NAT_Unknown,
	NAT_Open,
	NAT_Moderate,
	NAT_Strict
};

struct native OnlineArbitrationRegistrant
{
	var const QWord MachineId;
	var const UniqueNetId PlayerId;
	var const int Trustworthiness;
};

struct SpeechRecognizedWord
{
	var int WordId;
	var string WordText;
	var float Confidence;
};

enum ELanBeaconState
{
	LANB_NotUsingLanBeacon,
	LANB_Hosting,
	LANB_Searching
};

struct native OnlinePlayerScore
{
	var UniqueNetId PlayerId;
	var int TeamId;
	var int Score;
};

enum EOnlineAccountCreateStatus
{
	OACS_CreateSuccessful,
	OACS_UnknownError,
	OACS_InvalidUserName,
	OACS_InvalidPassword,
	OACS_InvalidUniqueUserName,
	OACS_UniqueUserNameInUse,
	OACS_ServiceUnavailable
};

struct native LocalTalker
{
	var bool bHasVoice;
	var bool bHasNetworkedVoice;
	var bool bIsRecognizingSpeech;
	var bool bWasTalking;
};

struct native RemoteTalker
{
	var UniqueNetId TalkerId;
	var bool bWasTalking;
};

struct native OnlineFriendMessage
{
	var UniqueNetId SendingPlayerId;
	var string SendingPlayerNick;
	var bool bIsFriendInvite;
	var bool bIsGameInvite;
	var bool bWasAccepted;
	var bool bWasDenied;
	var string Message;
};

event bool Init();

event bool SetAccountInterface(Object NewInterface)
{
	AccountInterface = OnlineAccountInterface(NewInterface);
	return AccountInterface != None;
}

event bool SetPlayerInterface(Object NewInterface)
{
	PlayerInterface = OnlinePlayerInterface(NewInterface);
	return PlayerInterface != None;
}

event bool SetPlayerInterfaceEx(Object NewInterface)
{
	PlayerInterfaceEx = OnlinePlayerInterfaceEx(NewInterface);
	return PlayerInterfaceEx != None;
}

event bool SetSystemInterface(Object NewInterface)
{
	SystemInterface = OnlineSystemInterface(NewInterface);
	return SystemInterface != None;
}

event bool SetGameInterface(Object NewInterface)
{
	GameInterface = OnlineGameInterface(NewInterface);
	return GameInterface != None;
}

event bool SetContentInterface(Object NewInterface)
{
	ContentInterface = OnlineContentInterface(NewInterface);
	return ContentInterface != None;
}

event bool SetVoiceInterface(Object NewInterface)
{
	VoiceInterface = OnlineVoiceInterface(NewInterface);
	return VoiceInterface != None;
}

event bool SetStatsInterface(Object NewInterface)
{
	StatsInterface = OnlineStatsInterface(NewInterface);
	return StatsInterface != None;
}

event bool SetNewsInterface(Object NewInterface)
{
	NewsInterface = OnlineNewsInterface(NewInterface);
	return NewsInterface != None;
}

native static final function string UniqueNetIdToString(const out UniqueNetId IdToConvert);

native static final function bool StringToUniqueNetId(string UniqueNetIdString, out UniqueNetId out_UniqueId);
