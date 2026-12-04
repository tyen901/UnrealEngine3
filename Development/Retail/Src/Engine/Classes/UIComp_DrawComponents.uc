class UIComp_DrawComponents extends UIComponent
	native(UIPrivate)
	within(UIObject);

enum EFadeType
{
	EFT_None,
	EFT_Fading,
	EFT_Pulsing
};

var(Fading) transient EFadeType FadeType;
var(Fading) transient float FadeAlpha, FadeTarget, FadeTime;
var transient float LastRenderTime, FadeRate;

delegate OnFadeComplete(UIComp_DrawComponents Sender);

native final function Fade(float FromAlpha, float ToAlpha, float TargetFadeTime);
native final function Pulse(float MaxAlpha, float MinAlpha, float PulseRate);
native final function ResetFade();
