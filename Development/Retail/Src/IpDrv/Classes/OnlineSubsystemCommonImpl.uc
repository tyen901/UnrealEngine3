class OnlineSubsystemCommonImpl extends OnlineSubsystem
	native
	config(Engine);

var native const transient Pointer VoiceEngine;
var config int MaxLocalTalkers;
var config int MaxRemoteTalkers;
var config bool bIsUsingSpeechRecognition;
var OnlineGameInterfaceImpl GameInterfaceImpl;

event string GetPlayerNicknameFromIndex(int UserIndex);

event UniqueNetId GetPlayerUniqueNetIdFromIndex(int UserIndex);

defaultproperties
{
	MaxLocalTalkers=1
	MaxRemoteTalkers=16
}
