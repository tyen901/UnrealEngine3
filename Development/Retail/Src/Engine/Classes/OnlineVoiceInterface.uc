interface OnlineVoiceInterface
	dependson(OnlineSubsystem);

function bool RegisterLocalTalker(byte LocalUserNum);

function bool UnregisterLocalTalker(byte LocalUserNum);

function bool RegisterRemoteTalker(OnlineSubsystem.UniqueNetId PlayerId);

function bool UnregisterRemoteTalker(OnlineSubsystem.UniqueNetId PlayerId);

function bool IsLocalPlayerTalking(byte LocalUserNum);

function bool IsRemotePlayerTalking(OnlineSubsystem.UniqueNetId PlayerId);

function bool IsHeadsetPresent(byte LocalUserNum);

function bool SetRemoteTalkerPriority(byte LocalUserNum, OnlineSubsystem.UniqueNetId PlayerId, int Priority);

function bool MuteRemoteTalker(byte LocalUserNum, OnlineSubsystem.UniqueNetId PlayerId);

function bool UnmuteRemoteTalker(byte LocalUserNum, OnlineSubsystem.UniqueNetId PlayerId);

delegate OnPlayerTalking(OnlineSubsystem.UniqueNetId Player);

function AddPlayerTalkingDelegate(delegate<OnPlayerTalking> TalkerDelegate);

function ClearPlayerTalkingDelegate(delegate<OnPlayerTalking> TalkerDelegate);

function StartNetworkedVoice(byte LocalUserNum);

function StopNetworkedVoice(byte LocalUserNum);

function bool StartSpeechRecognition(byte LocalUserNum);

function bool StopSpeechRecognition(byte LocalUserNum);

function bool GetRecognitionResults(byte LocalUserNum, out array<OnlineSubsystem.SpeechRecognizedWord> Words);

delegate OnRecognitionComplete();

function AddRecognitionCompleteDelegate(byte LocalUserNum, delegate<OnRecognitionComplete> RecognitionDelegate);

function ClearRecognitionCompleteDelegate(byte LocalUserNum, delegate<OnRecognitionComplete> RecognitionDelegate);

function bool SelectVocabulary(byte LocalUserNum, int VocabularyId);

function bool SetSpeechRecognitionObject(byte LocalUserNum, SpeechRecognition SpeechRecogObj);

function bool MuteAll(byte LocalUserNum, bool bAllowFriends);

function bool UnmuteAll(byte LocalUserNum);
