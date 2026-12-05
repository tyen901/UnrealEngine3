#pragma once

class WxDlgBuildProgress;
class WxDlgMapCheck;

namespace UE3::RetailUnrealEd
{
void AttachMapFeedback(WxDlgMapCheck& MapCheck, WxDlgBuildProgress& BuildProgress);
void DetachBuildProgress(WxDlgBuildProgress& BuildProgress);
}
