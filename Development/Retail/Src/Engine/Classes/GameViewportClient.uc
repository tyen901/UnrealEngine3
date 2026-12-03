class GameViewportClient extends Object
	within Engine
	native
	transient
	config(Engine)
	Inherits(FViewportClient,FExec);

var const pointer Viewport{FViewport};
var const pointer ViewportFrame{FViewportFrame};
var init protected array<Interaction> GlobalInteractions;
var class<UIInteraction> UIControllerClass;
var UIInteraction UIController;
var Console ViewportConsole;
var const QWord ShowFlags;
var localized const string LoadingMessage;
var localized const string SavingMessage;
var localized const string ConnectingMessage;
var localized const string PausedMessage;
var localized const string PrecachingMessage;

var bool bShowTitleSafeZone;
var transient bool bDisplayingUIMouseCursor;
var transient bool bUIMouseCaptureOverride;
var bool bDisableWorldRendering;

struct native TitleSafeZoneArea
{
	var float MaxPercentX;
	var float MaxPercentY;
	var float RecommendedPercentX;
	var float RecommendedPercentY;
};
var TitleSafeZoneArea TitleSafeZone;

enum ESplitScreenType
{
	eSST_NONE,
	eSST_2P_HORIZONTAL,
	eSST_2P_VERTICAL,
	eSST_3P_FAVOR_TOP,
	eSST_3P_FAVOR_BOTTOM,
	eSST_4P,
	eSST_NOVALUE
};

enum ESafeZoneType
{
	eSZ_TOP,
	eSZ_BOTTOM,
	eSZ_LEFT,
	eSZ_RIGHT
};

struct native PerPlayerSplitscreenData
{
	var float SizeX;
	var float SizeY;
	var float OriginX;
	var float OriginY;
};

struct native SplitscreenData
{
	var array<PerPlayerSplitscreenData> PlayerData;
};

var array<SplitscreenData> SplitscreenInfo;
var ESplitScreenType SplitscreenType;
var const ESplitScreenType Default2PSplitType;
var const ESplitScreenType Default3PSplitType;
var config Vector2D SubtitleMinRegion;
var config Vector2D SubtitleMaxRegion;

delegate bool HandleInputKey(int ControllerId, name Key, EInputEvent EventType, float AmountDepressed, optional bool bGamepad);
delegate bool HandleInputAxis(int ControllerId, name Key, float Delta, float DeltaTime, bool bGamepad);
delegate bool HandleInputChar(int ControllerId, string Unicode);

native function string ConsoleCommand(string Command);
native final function GetViewportSize(out Vector2D out_ViewportSize);
native final function bool IsFullScreenViewport();

event LocalPlayer CreatePlayer(int ControllerId, out string OutError, bool bSpawnActor)
{
	local LocalPlayer NewPlayer;

	assert(Outer.LocalPlayerClass != None);

	NewPlayer = new(Outer) Outer.LocalPlayerClass;
	NewPlayer.ViewportClient = Self;
	NewPlayer.ControllerId = ControllerId;
	AddLocalPlayer(NewPlayer);

	if (bSpawnActor)
	{
		if (Outer.GetCurrentWorldInfo().NetMode != NM_Client)
		{
			if (!NewPlayer.SpawnPlayActor("", OutError))
			{
				RemoveLocalPlayer(NewPlayer);
				NewPlayer = None;
			}
		}
		else
		{
			NewPlayer.SendSplitJoin();
		}
	}

	return NewPlayer;
}

event bool RemovePlayer(LocalPlayer ExPlayer)
{
	if (ExPlayer.Actor.Role != ROLE_Authority)
	{
		return false;
	}

	ExPlayer.ViewportClient = None;
	if (ExPlayer.Actor != None)
	{
		if (ExPlayer.Actor.Pawn != None)
		{
			ExPlayer.Actor.Pawn.Destroy();
		}
		ExPlayer.Actor.Destroy();
	}
	RemoveLocalPlayer(ExPlayer);
	return true;
}

event final LocalPlayer FindPlayerByControllerId(int ControllerId)
{
	local int PlayerIndex;

	for (PlayerIndex = 0; PlayerIndex < Outer.GamePlayers.Length; PlayerIndex++)
	{
		if (Outer.GamePlayers[PlayerIndex].ControllerId == ControllerId)
		{
			return Outer.GamePlayers[PlayerIndex];
		}
	}
	return None;
}

exec function DebugCreatePlayer(int ControllerId)
{
	local string Error;
	CreatePlayer(ControllerId, Error, true);
}

exec function SSSwapControllers()
{
	local int Idx, TmpControllerID;

	TmpControllerID = Outer.GamePlayers[0].ControllerId;
	for (Idx = 0; Idx < Outer.GamePlayers.Length - 1; ++Idx)
	{
		Outer.GamePlayers[Idx].ControllerId = Outer.GamePlayers[Idx + 1].ControllerId;
	}
	Outer.GamePlayers[Outer.GamePlayers.Length - 1].ControllerId = TmpControllerID;
}

exec function DebugRemovePlayer(int ControllerId)
{
	local LocalPlayer ExPlayer;

	ExPlayer = FindPlayerByControllerId(ControllerId);
	if (ExPlayer != None)
	{
		RemovePlayer(ExPlayer);
	}
}

exec function SetSplit(int Mode)
{
	SetSplitscreenConfiguration(ESplitScreenType(Mode));
}

exec function ShowTitleSafeArea()
{
	bShowTitleSafeZone = !bShowTitleSafeZone;
}

exec function SetConsoleTarget(int PlayerIndex)
{
	if (PlayerIndex >= 0 && PlayerIndex < Outer.GamePlayers.Length)
	{
		ViewportConsole.ConsoleTargetPlayer = Outer.GamePlayers[PlayerIndex];
	}
	else
	{
		ViewportConsole.ConsoleTargetPlayer = None;
	}
}

event bool Init(out string OutError)
{
	local PlayerManagerInteraction PlayerInteraction;

	assert(Outer.ConsoleClass != None);
	ViewportConsole = new(Self) Outer.ConsoleClass;
	if (InsertInteraction(ViewportConsole) == -1)
	{
		OutError = "Failed to add interaction to GlobalInteractions array:" @ ViewportConsole;
		return false;
	}

	assert(UIControllerClass != None);
	UIController = new(Self) UIControllerClass;
	if (InsertInteraction(UIController) == -1)
	{
		OutError = "Failed to add interaction to GlobalInteractions array:" @ UIController;
		return false;
	}

	PlayerInteraction = new(Self) class'PlayerManagerInteraction';
	if (InsertInteraction(PlayerInteraction) == -1)
	{
		OutError = "Failed to add interaction to GlobalInteractions array:" @ PlayerInteraction;
		return false;
	}

	return CreatePlayer(0, OutError, false) != None;
}

event int InsertInteraction(Interaction NewInteraction, optional int InIndex = -1)
{
	local int Result;

	Result = -1;
	if (NewInteraction != None)
	{
		if (InIndex == -1)
		{
			InIndex = GlobalInteractions.Length;
		}
		if (InIndex >= 0)
		{
			Result = Clamp(InIndex, 0, GlobalInteractions.Length);
			GlobalInteractions.Insert(Result, 1);
			GlobalInteractions[Result] = NewInteraction;
			NewInteraction.Init();
		}
	}
	return Result;
}

event GameSessionEnded()
{
	local int I;

	for (I = 0; I < GlobalInteractions.Length; I++)
	{
		GlobalInteractions[I].NotifyGameSessionEnded();
	}
}

function SetSplitscreenConfiguration(ESplitScreenType SplitType)
{
	local int Idx;

	SplitscreenType = SplitType;
	switch (Outer.GamePlayers.Length)
	{
	case 0:
	case 1:
		SplitscreenType = eSST_NONE;
		break;
	case 2:
		if (SplitscreenType != eSST_2P_HORIZONTAL && SplitscreenType != eSST_2P_VERTICAL)
		{
			SplitscreenType = Default2PSplitType;
		}
		break;
	case 3:
		if (SplitscreenType != eSST_3P_FAVOR_TOP && SplitscreenType != eSST_3P_FAVOR_BOTTOM)
		{
			SplitscreenType = Default3PSplitType;
		}
		break;
	default:
		SplitscreenType = eSST_4P;
		break;
	}

	for (Idx = 0; Idx < SplitscreenInfo[SplitscreenType].PlayerData.Length; Idx++)
	{
		Outer.GamePlayers[Idx].Size.X = SplitscreenInfo[SplitscreenType].PlayerData[Idx].SizeX;
		Outer.GamePlayers[Idx].Size.Y = SplitscreenInfo[SplitscreenType].PlayerData[Idx].SizeY;
		Outer.GamePlayers[Idx].Origin.X = SplitscreenInfo[SplitscreenType].PlayerData[Idx].OriginX;
		Outer.GamePlayers[Idx].Origin.Y = SplitscreenInfo[SplitscreenType].PlayerData[Idx].OriginY;
	}
}

event LayoutPlayers()
{
	SetSplitscreenConfiguration(SplitscreenType);
}

event bool GetSubtitleRegion(out Vector2D MinPos, out Vector2D MaxPos)
{
	MinPos = SubtitleMinRegion;
	MaxPos = SubtitleMaxRegion;
	MaxPos.Y = Outer.GamePlayers.Length == 1 ? MaxPos.Y : MaxPos.Y * 0.5f;
	return false;
}

final function int ConvertLocalPlayerToGamePlayerIndex(LocalPlayer LPlayer)
{
	return Outer.GamePlayers.Find(LPlayer);
}

final function bool HasTopSafeZone(int LocalPlayerIndex)
{
	switch (SplitscreenType)
	{
	case eSST_NONE:
	case eSST_2P_VERTICAL:
		return true;
	case eSST_2P_HORIZONTAL:
	case eSST_3P_FAVOR_TOP:
		return LocalPlayerIndex == 0;
	case eSST_3P_FAVOR_BOTTOM:
	case eSST_4P:
		return LocalPlayerIndex < 2;
	}
	return false;
}

final function bool HasBottomSafeZone(int LocalPlayerIndex)
{
	switch (SplitscreenType)
	{
	case eSST_NONE:
	case eSST_2P_VERTICAL:
		return true;
	case eSST_2P_HORIZONTAL:
	case eSST_3P_FAVOR_TOP:
		return LocalPlayerIndex != 0;
	case eSST_3P_FAVOR_BOTTOM:
	case eSST_4P:
		return LocalPlayerIndex > 1;
	}
	return false;
}

final function bool HasLeftSafeZone(int LocalPlayerIndex)
{
	switch (SplitscreenType)
	{
	case eSST_NONE:
	case eSST_2P_HORIZONTAL:
		return true;
	case eSST_2P_VERTICAL:
		return LocalPlayerIndex == 0;
	case eSST_3P_FAVOR_TOP:
		return LocalPlayerIndex < 2;
	case eSST_3P_FAVOR_BOTTOM:
	case eSST_4P:
		return LocalPlayerIndex == 0 || LocalPlayerIndex == 2;
	}
	return false;
}

final function bool HasRightSafeZone(int LocalPlayerIndex)
{
	switch (SplitscreenType)
	{
	case eSST_NONE:
	case eSST_2P_HORIZONTAL:
		return true;
	case eSST_2P_VERTICAL:
	case eSST_3P_FAVOR_BOTTOM:
		return LocalPlayerIndex > 0;
	case eSST_3P_FAVOR_TOP:
		return LocalPlayerIndex != 1;
	case eSST_4P:
		return LocalPlayerIndex != 0 && LocalPlayerIndex != 2;
	}
	return false;
}

final function GetPixelSizeOfScreen(out float out_Width, out float out_Height, Canvas Canvas, int LocalPlayerIndex)
{
	switch (SplitscreenType)
	{
	case eSST_NONE:
		out_Width = Canvas.ClipX;
		out_Height = Canvas.ClipY;
		return;
	case eSST_2P_HORIZONTAL:
		out_Width = Canvas.ClipX;
		out_Height = Canvas.ClipY * 2;
		return;
	case eSST_2P_VERTICAL:
		out_Width = Canvas.ClipX * 2;
		out_Height = Canvas.ClipY;
		return;
	case eSST_3P_FAVOR_TOP:
		if (LocalPlayerIndex == 0)
		{
			out_Width = Canvas.ClipX;
		}
		else
		{
			out_Width = Canvas.ClipX * 2;
		}
		out_Height = Canvas.ClipY * 2;
		return;
	case eSST_3P_FAVOR_BOTTOM:
		if (LocalPlayerIndex == 2)
		{
			out_Width = Canvas.ClipX;
		}
		else
		{
			out_Width = Canvas.ClipX * 2;
		}
		out_Height = Canvas.ClipY * 2;
		return;
	case eSST_4P:
		out_Width = Canvas.ClipX * 2;
		out_Height = Canvas.ClipY * 2;
		return;
	}
}

final function CalculateSafeZoneValues(out float out_Horizontal, out float out_Vertical, Canvas Canvas, int LocalPlayerIndex, bool bUseMaxPercent)
{
	local float ScreenWidth, ScreenHeight, XSafeZoneToUse, YSafeZoneToUse;

	XSafeZoneToUse = bUseMaxPercent ? TitleSafeZone.MaxPercentX : TitleSafeZone.RecommendedPercentX;
	YSafeZoneToUse = bUseMaxPercent ? TitleSafeZone.MaxPercentY : TitleSafeZone.RecommendedPercentY;
	GetPixelSizeOfScreen(ScreenWidth, ScreenHeight, Canvas, LocalPlayerIndex);
	out_Horizontal = ScreenWidth * (1 - XSafeZoneToUse) / 2.0f;
	out_Vertical = ScreenHeight * (1 - YSafeZoneToUse) / 2.0f;
}

final function float CalculateDeadZone(LocalPlayer LPlayer, ESafeZoneType SZType, Canvas Canvas, optional bool bUseMaxPercent)
{
	local bool bHasSafeZone;
	local int LocalPlayerIndex;
	local float HorizSafeZoneValue, VertSafeZoneValue;

	if (LPlayer != None)
	{
		LocalPlayerIndex = ConvertLocalPlayerToGamePlayerIndex(LPlayer);
		if (LocalPlayerIndex != -1)
		{
			switch (SZType)
			{
			case eSZ_TOP:
				bHasSafeZone = HasTopSafeZone(LocalPlayerIndex);
				break;
			case eSZ_BOTTOM:
				bHasSafeZone = HasBottomSafeZone(LocalPlayerIndex);
				break;
			case eSZ_LEFT:
				bHasSafeZone = HasLeftSafeZone(LocalPlayerIndex);
				break;
			case eSZ_RIGHT:
				bHasSafeZone = HasRightSafeZone(LocalPlayerIndex);
				break;
			}
			if (bHasSafeZone)
			{
				CalculateSafeZoneValues(HorizSafeZoneValue, VertSafeZoneValue, Canvas, LocalPlayerIndex, bUseMaxPercent);
				if (SZType == eSZ_TOP || SZType == eSZ_BOTTOM)
				{
					return VertSafeZoneValue;
				}
				return HorizSafeZoneValue;
			}
		}
	}
	return 0.0f;
}

final function CalculatePixelCenter(out float out_CenterX, out float out_CenterY, LocalPlayer LPlayer, Canvas Canvas, optional bool bUseMaxPercent)
{
	local int LocalPlayerIndex;
	local float HorizSafeZoneValue, VertSafeZoneValue;

	out_CenterX = Canvas.ClipX / 2.0f;
	out_CenterY = Canvas.ClipY / 2.0f;
	if (LPlayer == None)
	{
		return;
	}
	LocalPlayerIndex = ConvertLocalPlayerToGamePlayerIndex(LPlayer);
	if (LocalPlayerIndex == -1)
	{
		return;
	}

	CalculateSafeZoneValues(HorizSafeZoneValue, VertSafeZoneValue, Canvas, LocalPlayerIndex, bUseMaxPercent);
	switch (SplitscreenType)
	{
	case eSST_NONE:
		return;
	case eSST_2P_HORIZONTAL:
		if (LocalPlayerIndex == 0)
		{
			out_CenterY += VertSafeZoneValue / 2;
		}
		else
		{
			out_CenterY -= VertSafeZoneValue / 2;
		}
		return;
	case eSST_2P_VERTICAL:
		if (LocalPlayerIndex == 0)
		{
			out_CenterX += HorizSafeZoneValue / 2;
		}
		else
		{
			out_CenterX -= HorizSafeZoneValue / 2;
		}
		return;
	case eSST_3P_FAVOR_TOP:
		if (LocalPlayerIndex == 0)
		{
			out_CenterY += VertSafeZoneValue / 2;
		}
		else
		{
			out_CenterY -= VertSafeZoneValue / 2;
			if (LocalPlayerIndex == 1)
			{
				out_CenterX += HorizSafeZoneValue / 2;
			}
			else
			{
				out_CenterX -= HorizSafeZoneValue / 2;
			}
		}
		return;
	case eSST_3P_FAVOR_BOTTOM:
		if (LocalPlayerIndex == 2)
		{
			out_CenterY -= VertSafeZoneValue / 2;
		}
		else
		{
			out_CenterY += VertSafeZoneValue / 2;
			if (LocalPlayerIndex == 0)
			{
				out_CenterX += HorizSafeZoneValue / 2;
			}
			else
			{
				out_CenterX -= HorizSafeZoneValue / 2;
			}
		}
		return;
	case eSST_4P:
		if (LocalPlayerIndex < 2)
		{
			out_CenterY += VertSafeZoneValue / 2;
		}
		else
		{
			out_CenterY -= VertSafeZoneValue / 2;
		}
		if (LocalPlayerIndex == 0 || LocalPlayerIndex == 2)
		{
			out_CenterX += HorizSafeZoneValue / 2;
		}
		else
		{
			out_CenterX -= HorizSafeZoneValue / 2;
		}
		return;
	}
}

event Tick(float DeltaTime);

function DrawTitleSafeArea(Canvas Canvas)
{
	Canvas.SetDrawColor(255, 0, 0, 255);
	Canvas.SetPos(Canvas.ClipX * (1 - TitleSafeZone.MaxPercentX) / 2.0f, Canvas.ClipY * (1 - TitleSafeZone.MaxPercentY) / 2.0f);
	Canvas.DrawBox(Canvas.ClipX * TitleSafeZone.MaxPercentX, Canvas.ClipY * TitleSafeZone.MaxPercentY);

	Canvas.SetDrawColor(255, 255, 0, 255);
	Canvas.SetPos(Canvas.ClipX * (1 - TitleSafeZone.RecommendedPercentX) / 2.0f, Canvas.ClipY * (1 - TitleSafeZone.RecommendedPercentY) / 2.0f);
	Canvas.DrawBox(Canvas.ClipX * TitleSafeZone.RecommendedPercentX, Canvas.ClipY * TitleSafeZone.RecommendedPercentY);
}

event PostRender(Canvas Canvas)
{
	if (bShowTitleSafeZone)
	{
		DrawTitleSafeArea(Canvas);
	}
	ViewportConsole.PostRender_Console(Canvas);
	DrawTransition(Canvas);
}

function DrawTransition(Canvas Canvas)
{
	switch (Outer.TransitionType)
	{
	case TT_Loading:
		DrawTransitionMessage(Canvas, LoadingMessage);
		break;
	case TT_Saving:
		DrawTransitionMessage(Canvas, SavingMessage);
		break;
	case TT_Connecting:
		DrawTransitionMessage(Canvas, ConnectingMessage);
		break;
	case TT_Precaching:
		DrawTransitionMessage(Canvas, PrecachingMessage);
		break;
	case TT_Paused:
		DrawTransitionMessage(Canvas, PausedMessage);
		break;
	}
}

function DrawTransitionMessage(Canvas Canvas, string Message)
{
	local float XL, YL;

	Canvas.Font = class'Engine'.static.GetLargeFont();
	Canvas.bCenter = false;
	Canvas.StrLen(Message, XL, YL);
	Canvas.SetPos(0.5f * (Canvas.ClipX - XL) + 1, 0.66f * Canvas.ClipY - YL * 0.5f + 1);
	Canvas.SetDrawColor(0, 0, 0);
	Canvas.DrawText(Message, false);
	Canvas.SetPos(0.5f * (Canvas.ClipX - XL), 0.66f * Canvas.ClipY - YL * 0.5f);
	Canvas.SetDrawColor(0, 0, 255);
	Canvas.DrawText(Message, false);
}

final function NotifyPlayerAdded(int PlayerIndex, LocalPlayer AddedPlayer)
{
	local int InteractionIndex;

	for (InteractionIndex = 0; InteractionIndex < GlobalInteractions.Length; InteractionIndex++)
	{
		if (GlobalInteractions[InteractionIndex] != None)
		{
			GlobalInteractions[InteractionIndex].NotifyPlayerAdded(PlayerIndex, AddedPlayer);
		}
	}
}

final function NotifyPlayerRemoved(int PlayerIndex, LocalPlayer RemovedPlayer)
{
	local int InteractionIndex;

	for (InteractionIndex = GlobalInteractions.Length - 1; InteractionIndex >= 0; InteractionIndex--)
	{
		if (GlobalInteractions[InteractionIndex] != None)
		{
			GlobalInteractions[InteractionIndex].NotifyPlayerRemoved(PlayerIndex, RemovedPlayer);
		}
	}
}

private final function AddLocalPlayer(LocalPlayer NewPlayer)
{
	local int InsertIndex;

	InsertIndex = Outer.GamePlayers.Length;
	Outer.GamePlayers[InsertIndex] = NewPlayer;
	NotifyPlayerAdded(InsertIndex, NewPlayer);
}

private final function RemoveLocalPlayer(LocalPlayer ExistingPlayer)
{
	local int Index;

	Index = Outer.GamePlayers.Find(ExistingPlayer);
	if (Index != -1)
	{
		Outer.GamePlayers.Remove(Index, 1);
		NotifyPlayerRemoved(Index, ExistingPlayer);
	}
}

defaultproperties
{
	UIControllerClass=class'Engine.UIInteraction'
	ShowFlags=(A=10091,B=0)
	LoadingMessage="LOADING"
	SavingMessage="SAVING"
	ConnectingMessage="CONNECTING"
	PausedMessage="PAUSED"
	PrecachingMessage="PRECACHING"
	TitleSafeZone=(MaxPercentX=0.9,MaxPercentY=0.9,RecommendedPercentX=0.8,RecommendedPercentY=0.8)
	SplitscreenType=eSST_NOVALUE
	Default2PSplitType=eSST_2P_HORIZONTAL
	Default3PSplitType=eSST_3P_FAVOR_TOP
	SubtitleMinRegion=(X=0.0,Y=0.15)
	SubtitleMaxRegion=(X=1.0,Y=0.85)

	SplitscreenInfo(eSST_NONE)=(PlayerData=((SizeX=1.0,SizeY=1.0)))
	SplitscreenInfo(eSST_2P_HORIZONTAL)=(PlayerData=((SizeX=1.0,SizeY=0.5),(SizeX=1.0,SizeY=0.5,OriginY=0.5)))
	SplitscreenInfo(eSST_2P_VERTICAL)=(PlayerData=((SizeX=0.5,SizeY=1.0),(SizeX=0.5,SizeY=1.0,OriginX=0.5)))
	SplitscreenInfo(eSST_3P_FAVOR_TOP)=(PlayerData=((SizeX=1.0,SizeY=0.5),(SizeX=0.5,SizeY=0.5,OriginY=0.5),(SizeX=0.5,SizeY=0.5,OriginX=0.5,OriginY=0.5)))
	SplitscreenInfo(eSST_3P_FAVOR_BOTTOM)=(PlayerData=((SizeX=0.5,SizeY=0.5),(SizeX=0.5,SizeY=0.5,OriginX=0.5),(SizeX=1.0,SizeY=0.5,OriginY=0.5)))
	SplitscreenInfo(eSST_4P)=(PlayerData=((SizeX=0.5,SizeY=0.5),(SizeX=0.5,SizeY=0.5,OriginX=0.5),(SizeX=0.5,SizeY=0.5,OriginY=0.5),(SizeX=0.5,SizeY=0.5,OriginX=0.5,OriginY=0.5)))
}
