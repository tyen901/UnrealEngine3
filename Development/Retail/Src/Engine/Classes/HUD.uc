class HUD extends Actor
	native
	config(Game)
	transient;

struct native ConsoleMessage
{
	var string Text;
	var Color TextColor;
	var float MessageLife;
	var PlayerReplicationInfo PRI;
};

struct native HudLocalizedMessage
{
	var class<LocalMessage> Message;
	var string StringMessage;
	var int Switch;
	var float EndOfLife, Lifetime, PosY;
	var Color DrawColor;
	var int FontSize;
	var Font StringFont;
	var float DX, DY;
	var bool Drawn;
	var int Count;
	var Object OptionalObject;
};

var const Color WhiteColor, GreenColor, RedColor;
var PlayerController PlayerOwner;
var HUD HudOwner;
var PlayerReplicationInfo ViewedInfo;
var float ProgressFadeTime;
var Color MOTDColor;
var ScoreBoard ScoreBoard;
var transient bool LostFocusPaused;
var config bool bShowHUD;
var bool bShowScores, bShowDebugInfo;
var() bool bShowBadConnectionAlert;
var globalconfig bool bMessageBeep;
var globalconfig float HudCanvasScale;
var array<ConsoleMessage> ConsoleMessages;
var const Color ConsoleColor;
var globalconfig int ConsoleMessageCount, ConsoleFontSize, MessageFontOffset;
var int MaxHUDAreaMessageCount;
var() transient HudLocalizedMessage LocalMessages[8];
var() float ConsoleMessagePosX, ConsoleMessagePosY;
var Canvas Canvas;
var transient float LastHUDRenderTime, RenderDelta, SizeX, SizeY, CenterX, CenterY, RatioX, RatioY;
var globalconfig array<name> DebugDisplay;

native final function Draw3DLine(Vector Start, Vector End, Color LineColor);

native final function Draw2DLine(int X1, int Y1, int X2, int Y2, Color LineColor);

event PostBeginPlay()
{
	Super.PostBeginPlay();
	PlayerOwner = PlayerController(Owner);
}

function SpawnScoreBoard(class<ScoreBoard> ScoringType)
{
	if (ScoringType != None)
	{
		ScoreBoard = Spawn(ScoringType, PlayerOwner);
	}
	if (ScoreBoard != None)
	{
		ScoreBoard.HudOwner = self;
	}
}

event Destroyed()
{
	if (ScoreBoard != None)
	{
		ScoreBoard.Destroy();
		ScoreBoard = None;
	}
	Super.Destroyed();
}

exec function ToggleHUD()
{
	bShowHUD = !bShowHUD;
}

exec function ShowHUD()
{
	ToggleHUD();
}

exec function ShowScores()
{
	SetShowScores(!bShowScores);
}

exec function SetShowScores(bool bNewValue)
{
	bShowScores = bNewValue;
	if (ScoreBoard != None)
	{
		ScoreBoard.ChangeState(bShowScores);
	}
}

exec function ShowDebug(optional name DebugType)
{
	local int I;
	local bool bFound;

	if (DebugType == 'None')
	{
		bShowDebugInfo = !bShowDebugInfo;
	}
	else
	{
		bShowDebugInfo = true;
		I = 0;
		while ((I < DebugDisplay.Length) && (!bFound))
		{
			if (DebugDisplay[I] == DebugType)
			{
				DebugDisplay.Remove(I, 1);
				bFound = true;
			}
			I++;
		}
		if (!bFound)
		{
			DebugDisplay[DebugDisplay.Length] = DebugType;
		}
		SaveConfig();
	}
}

function bool ShouldDisplayDebug(name DebugType)
{
	local int I;

	I = 0;
	while (I < DebugDisplay.Length)
	{
		if (DebugDisplay[I] == DebugType)
		{
			return true;
		}
		I++;
	}
	return false;
}

exec function FXPlay(class<Pawn> aClass, string FXAnimPath)
{
	local Pawn P;
	local Pawn ClosestPawn;
	local float ThisDistance;
	local float ClosestPawnDistance;
	local string FxAnimGroup;
	local string FxAnimName;
	local int dotPos;

	if (WorldInfo.NetMode == NM_Standalone)
	{
		ClosestPawn = None;
		ClosestPawnDistance = 10000000.0;
		foreach DynamicActors(class'Pawn', P)
		{
			if (ClassIsChildOf(P.Class, aClass) && (P != PlayerController(Owner).Pawn))
			{
				ThisDistance = VSize((P.Location - PlayerController(Owner).Pawn.Location));
				if (ThisDistance < ClosestPawnDistance)
				{
					ClosestPawn = P;
					ClosestPawnDistance = ThisDistance;
				}
			}
		}
		if (ClosestPawn.Mesh != None)
		{
			dotPos = InStr(FXAnimPath, ".");
			if (dotPos != -1)
			{
				FxAnimGroup = Left(FXAnimPath, dotPos);
				FxAnimName = Right(FXAnimPath, ((Len(FXAnimPath) - dotPos) - 1));
				ClosestPawn.Mesh.PlayFaceFXAnim(None, FxAnimName, FxAnimGroup);
			}
		}
	}
}

exec function FXStop(class<Pawn> aClass)
{
	local Pawn P;
	local Pawn ClosestPawn;
	local float ThisDistance;
	local float ClosestPawnDistance;

	if (WorldInfo.NetMode == NM_Standalone)
	{
		ClosestPawn = None;
		ClosestPawnDistance = 10000000.0;
		foreach DynamicActors(class'Pawn', P)
		{
			if (ClassIsChildOf(P.Class, aClass) && (P != PlayerController(Owner).Pawn))
			{
				ThisDistance = VSize((P.Location - PlayerController(Owner).Pawn.Location));
				if (ThisDistance < ClosestPawnDistance)
				{
					ClosestPawn = P;
					ClosestPawnDistance = ThisDistance;
				}
			}
		}
		if (ClosestPawn.Mesh != None)
		{
			ClosestPawn.Mesh.StopFaceFXAnim();
		}
	}
}

function DrawRoute(Pawn Target)
{
	local int I;
	local Controller C;
	local Vector Start;
	local Vector RealStart;
	local bool bPath;
	local Actor FirstRouteCache;

	C = Target.Controller;
	if (C == None)
	{
		return;
	}
	if (C.CurrentPath != None)
	{
		Start = C.CurrentPath.Start.Location;
	}
	else
	{
		Start = Target.Location;
	}
	RealStart = Start;
	if (C.bAdjusting)
	{
		Draw3DLine(C.Pawn.Location, C.AdjustLoc, MakeColor(255, 0, 255, 255));
		Start = C.AdjustLoc;
	}
	if (C.RouteCache.Length > 0)
	{
		FirstRouteCache = C.RouteCache[0];
	}
	if ((C == PlayerOwner) || ((C.MoveTarget == FirstRouteCache) && (C.MoveTarget != None)))
	{
		if ((C == PlayerOwner) && (C.Destination != vect(0.0, 0.0, 0.0)))
		{
			if (C.PointReachable(C.Destination))
			{
				Draw3DLine(C.Pawn.Location, C.Destination, MakeColor(255, 255, 255, 255));
				return;
			}
			C.FindPathTo(C.Destination);
		}
		if (C.RouteCache.Length > 0)
		{
			I = 0;
			while (I < C.RouteCache.Length)
			{
				if (C.RouteCache[I] == None)
				{
					break;
				}
				bPath = true;
				Draw3DLine(Start, C.RouteCache[I].Location, MakeColor(0, 255, 0, 255));
				Start = C.RouteCache[I].Location;
				I++;
			}
			if (bPath)
			{
				Draw3DLine(RealStart, C.Destination, MakeColor(255, 255, 255, 255));
			}
		}
	}
	else if (Target.Velocity != vect(0.0, 0.0, 0.0))
	{
		Draw3DLine(RealStart, C.Destination, MakeColor(255, 255, 255, 255));
	}
	if (C == PlayerOwner)
	{
		return;
	}
	Draw3DLine((Target.Location + (Target.BaseEyeHeight * vect(0.0, 0.0, 1.0))), C.FocalPoint, MakeColor(255, 0, 0, 255));
}

function PreCalcValues()
{
	SizeX = float(Canvas.SizeX);
	SizeY = float(Canvas.SizeY);
	CenterX = (SizeX * 0.5);
	CenterY = (SizeY * 0.5);
	RatioX = (SizeX / 1024.0);
	RatioY = (SizeY / 768.0);
}

event PostRender()
{
	local float XL;
	local float YL;
	local float YPos;

	RenderDelta = (WorldInfo.TimeSeconds - LastHUDRenderTime);
	if ((SizeX != float(Canvas.SizeX)) || (SizeY != float(Canvas.SizeY)))
	{
		PreCalcValues();
	}
	if (PlayerOwner != None)
	{
		if (PlayerOwner.ViewTarget != None)
		{
			if (Pawn(PlayerOwner.ViewTarget) != None)
			{
				ViewedInfo = Pawn(PlayerOwner.ViewTarget).PlayerReplicationInfo;
			}
			else
			{
				ViewedInfo = PlayerOwner.PlayerReplicationInfo;
			}
		}
		else if (PlayerOwner.Pawn != None)
		{
			ViewedInfo = PlayerOwner.Pawn.PlayerReplicationInfo;
		}
		else
		{
			ViewedInfo = PlayerOwner.PlayerReplicationInfo;
		}
		PlayerOwner.DrawDebugTextList(Canvas, RenderDelta);
	}
	if (bShowDebugInfo)
	{
		Canvas.Font = class'Engine'.static.GetTinyFont();
		Canvas.DrawColor = ConsoleColor;
		Canvas.StrLen("X", XL, YL);
		YPos = 0.0;
		PlayerOwner.ViewTarget.DisplayDebug(self, YL, YPos);
		if (ShouldDisplayDebug('AI') && (Pawn(PlayerOwner.ViewTarget) != None))
		{
			DrawRoute(Pawn(PlayerOwner.ViewTarget));
		}
	}
	else if (bShowHUD)
	{
		if (bShowScores)
		{
			if (ScoreBoard != None)
			{
				ScoreBoard.Canvas = Canvas;
				ScoreBoard.DrawHUD();
				if (ScoreBoard.bDisplayMessages)
				{
					DisplayConsoleMessages();
				}
			}
		}
		else
		{
			DrawHUD();
			if (PlayerOwner.ProgressTimeOut > WorldInfo.TimeSeconds)
			{
				DisplayProgressMessage();
			}
			DisplayConsoleMessages();
			DisplayLocalMessages();
		}
	}
	else
	{
		DrawDemoHUD();
	}
	if (bShowBadConnectionAlert)
	{
		DisplayBadConnectionAlert();
	}
	LastHUDRenderTime = WorldInfo.TimeSeconds;
}

function DrawHUD()
{
	PlayerOwner.DrawHUD(self);
	DrawEngineHUD();
}

function DrawDemoHUD();

function DrawEngineHUD()
{
	local float CrosshairSize;
	local float XL;
	local float YL;
	local float Y;
	local string myText;

	Canvas.SetDrawColor(255, 255, 255, 255);
	myText = "UnrealEngine3";
	Canvas.Font = class'Engine'.static.GetSmallFont();
	Canvas.StrLen(myText, XL, YL);
	Y = (YL * 1.67);
	Canvas.SetPos((CenterX - (XL / 2.0)), (YL * 0.5));
	Canvas.DrawText(myText, true);
	Canvas.SetDrawColor(200, 200, 200, 255);
	myText = "Copyright 1998-2008 Epic Games, Inc. All Rights Reserved.";
	Canvas.Font = class'Engine'.static.GetTinyFont();
	Canvas.StrLen(myText, XL, YL);
	Canvas.SetPos((CenterX - (XL / 2.0)), Y);
	Canvas.DrawText(myText, true);
	if ((PlayerOwner != None) && (Pawn(PlayerOwner.ViewTarget) != None))
	{
		CrosshairSize = 4.0;
		Canvas.SetPos((CenterX - CrosshairSize), CenterY);
		Canvas.DrawRect(((2.0 * CrosshairSize) + 1.0), 1.0);
		Canvas.SetPos(CenterX, (CenterY - CrosshairSize));
		Canvas.DrawRect(1.0, ((2.0 * CrosshairSize) + 1.0));
	}
}

function DisplayProgressMessage()
{
	local int I;
	local int LineCount;
	local float FontDX;
	local float FontDY;
	local float X;
	local float Y;
	local int Alpha;
	local float TimeLeft;

	TimeLeft = (PlayerOwner.ProgressTimeOut - WorldInfo.TimeSeconds);
	if (TimeLeft >= ProgressFadeTime)
	{
		Alpha = 255;
	}
	else
	{
		Alpha = int(((255.0 * TimeLeft) / ProgressFadeTime));
	}
	LineCount = 0;
	I = 0;
	while (I < 2)
	{
		if (PlayerOwner.ProgressMessage[I] != "")
		{
			LineCount++;
		}
		I++;
	}
	if ((WorldInfo.GRI != None) && (WorldInfo.GRI.MessageOfTheDay != ""))
	{
		LineCount++;
	}
	Canvas.Font = class'Engine'.static.GetMediumFont();
	Canvas.TextSize("A", FontDX, FontDY);
	X = (((0.5 * HudCanvasScale) * float(Canvas.SizeX)) + (((1.0 - HudCanvasScale) / 2.0) * float(Canvas.SizeX)));
	Y = (((0.5 * HudCanvasScale) * float(Canvas.SizeY)) + (((1.0 - HudCanvasScale) / 2.0) * float(Canvas.SizeY)));
	Y -= (FontDY * (float(LineCount) / 2.0));
	I = 0;
	while (I < 2)
	{
		if (PlayerOwner.ProgressMessage[I] != "")
		{
			Canvas.DrawColor = MakeColor(255, 255, 255);
			Canvas.DrawColor.A = byte(Alpha);
			Canvas.TextSize(PlayerOwner.ProgressMessage[I], FontDX, FontDY);
			Canvas.SetPos((X - (FontDX / 2.0)), Y);
			Canvas.DrawText(PlayerOwner.ProgressMessage[I]);
			Y += FontDY;
		}
		I++;
	}
	if ((WorldInfo.GRI != None) && (WorldInfo.NetMode != NM_Standalone))
	{
		Canvas.DrawColor = MOTDColor;
		Canvas.DrawColor.A = byte(Alpha);
		if (WorldInfo.GRI.MessageOfTheDay != "")
		{
			Canvas.TextSize(WorldInfo.GRI.MessageOfTheDay, FontDX, FontDY);
			Canvas.SetPos((X - (FontDX / 2.0)), Y);
			Canvas.DrawText(WorldInfo.GRI.MessageOfTheDay);
			Y += FontDY;
		}
	}
}

function DisplayBadConnectionAlert();

function ClearMessage(out HudLocalizedMessage M)
{
	M.Message = None;
	M.StringFont = None;
}

function Message(PlayerReplicationInfo PRI, coerce string msg, name MsgType, optional float Lifetime)
{
	if (bMessageBeep)
	{
		PlayerOwner.PlayBeepSound();
	}
	if ((MsgType == 'Say') || (MsgType == 'TeamSay'))
	{
		msg = ((PRI.GetPlayerAlias() $ ": ") $ msg);
	}
	AddConsoleMessage(msg, class'LocalMessage', PRI, Lifetime);
}

function DisplayConsoleMessages()
{
	local int Idx;
	local int XPos;
	local int YPos;
	local float XL;
	local float YL;

	if (ConsoleMessages.Length == 0)
	{
		return;
	}
	Idx = 0;
	while (Idx < ConsoleMessages.Length)
	{
		if ((ConsoleMessages[Idx].Text == "") || (ConsoleMessages[Idx].MessageLife < WorldInfo.TimeSeconds))
		{
			ConsoleMessages.Remove((Idx--), 1);
		}
		Idx++;
	}
	XPos = int((((ConsoleMessagePosX * HudCanvasScale) * float(Canvas.SizeX)) + (((1.0 - HudCanvasScale) / 2.0) * float(Canvas.SizeX))));
	YPos = int((((ConsoleMessagePosY * HudCanvasScale) * float(Canvas.SizeY)) + (((1.0 - HudCanvasScale) / 2.0) * float(Canvas.SizeY))));
	Canvas.Font = class'Engine'.static.GetSmallFont();
	Canvas.DrawColor = ConsoleColor;
	Canvas.TextSize("A", XL, YL);
	YPos -= int((YL * float(ConsoleMessages.Length)));
	YPos -= int(YL);
	Idx = 0;
	while (Idx < ConsoleMessages.Length)
	{
		if (ConsoleMessages[Idx].Text != "")
		{
			Canvas.StrLen(ConsoleMessages[Idx].Text, XL, YL);
			Canvas.SetPos(float(XPos), float(YPos));
			Canvas.DrawColor = ConsoleMessages[Idx].TextColor;
			Canvas.DrawText(ConsoleMessages[Idx].Text, false);
			YPos += int(YL);
		}
		Idx++;
	}
}

function AddConsoleMessage(
	string M,
	class<LocalMessage> InMessageClass,
	PlayerReplicationInfo PRI,
	optional float Lifetime
)
{
	local int Idx;
	local int MsgIdx;

	MsgIdx = -1;
	if (bMessageBeep && InMessageClass.default.bBeep)
	{
		PlayerOwner.PlayBeepSound();
	}
	if (ConsoleMessages.Length < ConsoleMessageCount)
	{
		MsgIdx = ConsoleMessages.Length;
	}
	else
	{
		Idx = 0;
		while ((Idx < ConsoleMessages.Length) && (MsgIdx == -1))
		{
			if (ConsoleMessages[Idx].Text == "")
			{
				MsgIdx = Idx;
			}
			Idx++;
		}
	}
	if ((MsgIdx == ConsoleMessageCount) || (MsgIdx == -1))
	{
		Idx = 0;
		while (Idx < (ConsoleMessageCount - 1))
		{
			ConsoleMessages[Idx] = ConsoleMessages[(Idx + 1)];
			Idx++;
		}
		MsgIdx = (ConsoleMessageCount - 1);
	}
	if (MsgIdx >= ConsoleMessages.Length)
	{
		ConsoleMessages.Length = (MsgIdx + 1);
	}
	ConsoleMessages[MsgIdx].Text = M;
	if (Lifetime != 0.0)
	{
		ConsoleMessages[MsgIdx].MessageLife = (WorldInfo.TimeSeconds + Lifetime);
	}
	else
	{
		ConsoleMessages[MsgIdx].MessageLife = (WorldInfo.TimeSeconds + InMessageClass.default.Lifetime);
	}
	ConsoleMessages[MsgIdx].TextColor = InMessageClass.static.GetConsoleColor(PRI);
	ConsoleMessages[MsgIdx].PRI = PRI;
}

function LocalizedMessage(
	class<LocalMessage> InMessageClass,
	PlayerReplicationInfo RelatedPRI_1,
	string CriticalString,
	int Switch,
	float Position,
	float Lifetime,
	int FontSize,
	Color DrawColor,
	optional Object OptionalObject
)
{
	local int I;
	local int LocalMessagesArrayCount;
	local int MessageCount;

	if ((InMessageClass == None) || (CriticalString == ""))
	{
		return;
	}
	if (bMessageBeep && InMessageClass.default.bBeep)
	{
		PlayerOwner.PlayBeepSound();
	}
	if (!InMessageClass.default.bIsSpecial)
	{
		AddConsoleMessage(CriticalString, InMessageClass, RelatedPRI_1);
		return;
	}
	LocalMessagesArrayCount = ArrayCount(LocalMessages);
	I = LocalMessagesArrayCount;
	if (InMessageClass.default.bIsUnique)
	{
		I = 0;
		while (I < LocalMessagesArrayCount)
		{
			if (LocalMessages[I].Message == InMessageClass)
			{
				if (InMessageClass.default.bCountInstances && (LocalMessages[I].StringMessage ~= CriticalString))
				{
					MessageCount = ((LocalMessages[I].Count == 0) ? 2 : (LocalMessages[I].Count + 1));
				}
				break;
			}
			I++;
		}
	}
	else if (InMessageClass.default.bIsPartiallyUnique)
	{
		I = 0;
		while (I < LocalMessagesArrayCount)
		{
			if ((LocalMessages[I].Message == InMessageClass) && InMessageClass.static.PartiallyDuplicates(Switch, LocalMessages[I].Switch, OptionalObject, LocalMessages[I].OptionalObject))
			{
				break;
			}
			I++;
		}
	}
	if (I == LocalMessagesArrayCount)
	{
		I = 0;
		while (I < LocalMessagesArrayCount)
		{
			if (LocalMessages[I].Message == None)
			{
				break;
			}
			I++;
		}
	}
	if (I == LocalMessagesArrayCount)
	{
		I = 0;
		while (I < (LocalMessagesArrayCount - 1))
		{
			LocalMessages[I] = LocalMessages[(I + 1)];
			I++;
		}
	}
	ClearMessage(LocalMessages[I]);
	AddLocalizedMessage(I, InMessageClass, CriticalString, Switch, Position, Lifetime, FontSize, DrawColor, MessageCount, OptionalObject);
}

function AddLocalizedMessage(
	int Index,
	class<LocalMessage> InMessageClass,
	string CriticalString,
	int Switch,
	float Position,
	float Lifetime,
	int FontSize,
	Color DrawColor,
	optional int MessageCount,
	optional Object OptionalObject
)
{
	LocalMessages[Index].Message = InMessageClass;
	LocalMessages[Index].Switch = Switch;
	LocalMessages[Index].EndOfLife = (Lifetime + WorldInfo.TimeSeconds);
	LocalMessages[Index].StringMessage = CriticalString;
	LocalMessages[Index].Lifetime = Lifetime;
	LocalMessages[Index].PosY = Position;
	LocalMessages[Index].DrawColor = DrawColor;
	LocalMessages[Index].FontSize = FontSize;
	LocalMessages[Index].Count = MessageCount;
	LocalMessages[Index].OptionalObject = OptionalObject;
}

function GetScreenCoords(float PosY, out float ScreenX, out float ScreenY, out HudLocalizedMessage InMessage)
{
	ScreenX = (0.5 * Canvas.ClipX);
	ScreenY = (((PosY * HudCanvasScale) * Canvas.ClipY) + (((1.0 - HudCanvasScale) * 0.5) * Canvas.ClipY));
	ScreenX -= (InMessage.DX * 0.5);
	ScreenY -= (InMessage.DY * 0.5);
}

function DrawMessage(int I, float PosY, out float DX, out float DY)
{
	local float FadeValue;
	local float ScreenX;
	local float ScreenY;

	FadeValue = FMin(1.0, (LocalMessages[I].EndOfLife - WorldInfo.TimeSeconds));
	Canvas.DrawColor = LocalMessages[I].DrawColor;
	Canvas.DrawColor.A = byte((FadeValue * float(Canvas.DrawColor.A)));
	Canvas.Font = LocalMessages[I].StringFont;
	GetScreenCoords(PosY, ScreenX, ScreenY, LocalMessages[I]);
	DX = (LocalMessages[I].DX / Canvas.ClipX);
	DY = (LocalMessages[I].DY / Canvas.ClipY);
	DrawMessageText(LocalMessages[I], ScreenX, ScreenY);
	LocalMessages[I].Drawn = true;
}

function DrawMessageText(HudLocalizedMessage LocalMessage, float ScreenX, float ScreenY)
{
	Canvas.SetPos(ScreenX, ScreenY);
	Canvas.DrawTextClipped(LocalMessage.StringMessage, false);
}

function DisplayLocalMessages()
{
	local int I, J, LocalMessagesArrayCount, AreaMessageCount, FontSize;
	local float PosY, DX, DY, FadeValue;

	if (LocalMessages[0].Message == None)
	{
		return;
	}

	Canvas.Reset(true);
	LocalMessagesArrayCount = ArrayCount(LocalMessages);

	for (I = 0; I < LocalMessagesArrayCount; ++I)
	{
		if (LocalMessages[I].Message == None)
		{
			break;
		}

		LocalMessages[I].Drawn = false;
		if (LocalMessages[I].StringFont == None)
		{
			FontSize = LocalMessages[I].FontSize + MessageFontOffset;
			LocalMessages[I].StringFont = GetFontSizeIndex(FontSize);
			Canvas.Font = LocalMessages[I].StringFont;
			Canvas.TextSize(LocalMessages[I].StringMessage, DX, DY);
			LocalMessages[I].DX = DX;
			LocalMessages[I].DY = DY;

			if (LocalMessages[I].StringFont == None)
			{
				for (J = I; J < LocalMessagesArrayCount - 1; ++J)
				{
					LocalMessages[J] = LocalMessages[J + 1];
				}
				ClearMessage(LocalMessages[J]);
				--I;
			}
		}
		else
		{
			FadeValue = LocalMessages[I].EndOfLife - WorldInfo.TimeSeconds;
			if (FadeValue <= 0.0)
			{
				for (J = I; J < LocalMessagesArrayCount - 1; ++J)
				{
					LocalMessages[J] = LocalMessages[J + 1];
				}
				ClearMessage(LocalMessages[J]);
				--I;
			}
		}
	}

	for (I = 0; I < LocalMessagesArrayCount; ++I)
	{
		if (LocalMessages[I].Message == None)
		{
			break;
		}
		if (LocalMessages[I].Drawn)
		{
			continue;
		}

		PosY = LocalMessages[I].PosY;
		AreaMessageCount = 0;
		for (J = I; J < LocalMessagesArrayCount; ++J)
		{
			if (LocalMessages[J].Drawn || LocalMessages[I].PosY != LocalMessages[J].PosY)
			{
				continue;
			}
			DrawMessage(J, PosY, DX, DY);
			PosY += DY;
			AreaMessageCount++;
		}

		if (AreaMessageCount > MaxHUDAreaMessageCount)
		{
			LocalMessages[I].EndOfLife = WorldInfo.TimeSeconds;
		}
	}
}

static function Font GetFontSizeIndex(int FontSize)
{
	if (FontSize == 0)
	{
		return class'Engine'.static.GetTinyFont();
	}
	else if (FontSize == 1)
	{
		return class'Engine'.static.GetSmallFont();
	}
	else if (FontSize == 2)
	{
		return class'Engine'.static.GetMediumFont();
	}
	else if (FontSize == 3)
	{
		return class'Engine'.static.GetLargeFont();
	}
	else
	{
		return class'Engine'.static.GetLargeFont();
	}
}

static function Color GetRYGColorRamp(float Pct)
{
	local Color GYRColor;

	GYRColor.A = 255;
	if (Pct < 0.34)
	{
		GYRColor.R = byte((128.0 + (127.0 * FClamp((3.0 * Pct), 0.0, 1.0))));
		GYRColor.G = 0;
		GYRColor.B = 0;
	}
	else if (Pct < 0.67)
	{
		GYRColor.R = 255;
		GYRColor.G = byte((255.0 * FClamp((3.0 * (Pct - 0.33)), 0.0, 1.0)));
		GYRColor.B = 0;
	}
	else
	{
		GYRColor.R = byte((255.0 * FClamp((3.0 * (1.0 - Pct)), 0.0, 1.0)));
		GYRColor.G = 255;
		GYRColor.B = 0;
	}
	return GYRColor;
}

function PlayerOwnerDied();

event OnLostFocusPause(bool Enable)
{
	if (LostFocusPaused == Enable)
	{
		return;
	}
	if (WorldInfo.NetMode != NM_Client)
	{
		LostFocusPaused = Enable;
		PlayerOwner.SetPause(Enable);
	}
}

defaultproperties
{
	WhiteColor=(R=255,G=255,B=255,A=255)
	GreenColor=(R=0,G=255,B=0,A=255)
	RedColor=(R=255,G=0,B=0,A=255)
	ProgressFadeTime=1.0
	MOTDColor=(R=255,G=255,B=255,A=255)
	bShowHUD=True
	bMessageBeep=True
	HudCanvasScale=0.95
	ConsoleColor=(R=153,G=216,B=253,A=255)
	ConsoleMessageCount=16
	ConsoleFontSize=5
	MaxHUDAreaMessageCount=3
	ConsoleMessagePosY=0.8
	DebugDisplay(0)=AI
	bHidden=True
	TickGroup=TG_DuringAsyncWork
}
