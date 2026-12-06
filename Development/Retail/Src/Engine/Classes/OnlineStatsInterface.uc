interface OnlineStatsInterface
	dependson(OnlineSubsystem);

function bool ReadOnlineStats(const out array<OnlineSubsystem.UniqueNetId> Players, OnlineStatsRead StatsRead);

function bool ReadOnlineStatsForFriends(byte LocalUserNum, OnlineStatsRead StatsRead);

function bool ReadOnlineStatsByRank(
	OnlineStatsRead StatsRead,
	optional int StartIndex = 1,
	optional int NumToRead = 100
);

function bool ReadOnlineStatsByRankAroundPlayer(
	byte LocalUserNum,
	OnlineStatsRead StatsRead,
	optional int NumRows = 10
);

function AddReadOnlineStatsCompleteDelegate(delegate<OnReadOnlineStatsComplete> ReadOnlineStatsCompleteDelegate);

function ClearReadOnlineStatsCompleteDelegate(delegate<OnReadOnlineStatsComplete> ReadOnlineStatsCompleteDelegate);

delegate OnReadOnlineStatsComplete(bool bWasSuccessful);

function FreeStats(OnlineStatsRead StatsRead);

function bool WriteOnlineStats(OnlineSubsystem.UniqueNetId Player, OnlineStatsWrite StatsWrite);

function bool FlushOnlineStats();

delegate OnFlushOnlineStatsComplete(bool bWasSuccessful);

function AddFlushOnlineStatsCompleteDelegate(delegate<OnFlushOnlineStatsComplete> FlushOnlineStatsCompleteDelegate);

function ClearFlushOnlineStatsCompleteDelegate(delegate<OnFlushOnlineStatsComplete> FlushOnlineStatsCompleteDelegate);

function bool WriteOnlinePlayerScores(const out array<OnlineSubsystem.OnlinePlayerScore> PlayerScores);

function string GetHostStatGuid();

function bool RegisterHostStatGuid(const out string HostStatGuid);

delegate OnRegisterHostStatGuidComplete(bool bWasSuccessful);

function AddRegisterHostStatGuidCompleteDelegate(delegate<OnFlushOnlineStatsComplete> RegisterHostStatGuidCompleteDelegate);

function ClearRegisterHostStatGuidCompleteDelegateDelegate(delegate<OnFlushOnlineStatsComplete> RegisterHostStatGuidCompleteDelegate);

function string GetClientStatGuid();

function bool RegisterStatGuid(OnlineSubsystem.UniqueNetId PlayerId, const out string ClientStatGuid);
