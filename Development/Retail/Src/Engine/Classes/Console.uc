class Console extends Interaction
	within GameViewportClient
	native(UserInterface)
	transient
	config(Input);

const MaxHistory = 16;

var LocalPlayer ConsoleTargetPlayer;
var UIScene LargeConsoleScene;
var UIScene MiniConsoleScene;
var UILabel ConsoleBufferText;
var ConsoleEntry MiniConsoleInput;
var ConsoleEntry LargeConsoleInput;
var Texture2D DefaultTexture_Black;
var Texture2D DefaultTexture_White;
var globalconfig name ConsoleKey;
var globalconfig name TypeKey;
var globalconfig int MaxScrollbackSize;
var array<string> Scrollback;
var int SBHead;
var int SBPos;
var config int HistoryTop;
var config int HistoryBot;
var config int HistoryCur;
var config string History[MaxHistory];
var string TypedStr;
var int TypedStrPos;
var transient bool bCaptureKeyInput;
var bool bCtrl;
var config bool bEnableUI;

function Initialized()
{
	Super.Initialized();
	if (bEnableUI)
	{
		LargeConsoleScene = UIScene(DynamicLoadObject("EngineScenes.ConsoleScene", class'UIScene'));
		MiniConsoleScene = UIScene(DynamicLoadObject("EngineScenes.MiniConsole", class'UIScene'));
		Outer.UIController.SceneClient.InitializeScene(LargeConsoleScene, None, LargeConsoleScene);
		Outer.UIController.SceneClient.InitializeScene(MiniConsoleScene, None, MiniConsoleScene);
		LargeConsoleInput = ConsoleEntry(LargeConsoleScene.FindChild('CommandRegion'));
		MiniConsoleInput = ConsoleEntry(MiniConsoleScene.FindChild('CommandRegion'));
		ConsoleBufferText = UILabel(LargeConsoleScene.FindChild('BufferText'));
	}
}

function SetInputText(string Text)
{
	TypedStr = Text;
	if (bEnableUI)
	{
		MiniConsoleInput.SetValue(Text);
		LargeConsoleInput.SetValue(Text);
	}
}

function SetCursorPos(int Position)
{
	TypedStrPos = Position;
	if (bEnableUI)
	{
		MiniConsoleInput.CursorPosition = Position;
		LargeConsoleInput.CursorPosition = Position;
	}
}

function PurgeCommandFromHistory(string Command)
{
	local int HistoryIdx, Idx, NextIdx;

	if (HistoryTop >= 0 && HistoryTop < MaxHistory)
	{
		for (HistoryIdx = 0; HistoryIdx < MaxHistory; ++HistoryIdx)
		{
			if (History[HistoryIdx] ~= Command)
			{
				Idx = HistoryIdx;
				NextIdx = (HistoryIdx + 1) % MaxHistory;
				while (Idx != HistoryTop)
				{
					History[Idx] = History[NextIdx];
					Idx = NextIdx;
					NextIdx = (NextIdx + 1) % MaxHistory;
				}
				HistoryTop = HistoryTop == 0 ? MaxHistory - 1 : HistoryTop - 1;
			}
		}
	}
}

function ConsoleCommand(string Command)
{
	if (HistoryTop == 0 ? !(History[MaxHistory - 1] ~= Command) : !(History[HistoryTop - 1] ~= Command))
	{
		PurgeCommandFromHistory(Command);
		History[HistoryTop] = Command;
		HistoryTop = (HistoryTop + 1) % MaxHistory;
		if (HistoryBot == -1 || HistoryBot == HistoryTop)
		{
			HistoryBot = (HistoryBot + 1) % MaxHistory;
		}
	}
	HistoryCur = HistoryTop;
	SaveConfig();

	if (bEnableUI)
	{
		OutputText("\n\\>\\>\\>" @ Command @ "\\<\\<\\<");
	}
	else
	{
		OutputText("\n>>>" @ Command @ "<<<");
	}

	if (ConsoleTargetPlayer != None)
	{
		ConsoleTargetPlayer.Actor.ConsoleCommand(Command);
	}
	else if (Outer.Outer.GamePlayers.Length > 0 && Outer.Outer.GamePlayers[0].Actor != None)
	{
		Outer.Outer.GamePlayers[0].Actor.ConsoleCommand(Command);
	}
	else
	{
		Outer.ConsoleCommand(Command);
	}
}

function ClearOutput()
{
	SBHead = 0;
	Scrollback.Remove(0, Scrollback.Length);
	if (bEnableUI)
	{
		ConsoleBufferText.SetValue("");
	}
}

function OutputTextLine(coerce string Text)
{
	if (Scrollback.Length > MaxScrollbackSize)
	{
		Scrollback.Remove(0, 1);
		SBHead = MaxScrollbackSize - 1;
	}
	else
	{
		SBHead++;
	}
	Scrollback.Length = Scrollback.Length + 1;
	Scrollback[SBHead] = Text;
	if (bEnableUI && ConsoleBufferText != None)
	{
		ConsoleBufferText.SetArrayValue(Scrollback);
	}
}

event OutputText(coerce string Text)
{
	local string RemainingText;
	local int StringLength, LineLength;

	RemainingText = Text;
	StringLength = Len(Text);
	while (StringLength > 0)
	{
		LineLength = InStr(RemainingText, "\n");
		if (LineLength == -1)
		{
			LineLength = StringLength;
		}
		OutputTextLine(Left(RemainingText, LineLength));
		RemainingText = Mid(RemainingText, LineLength + 1);
		StringLength -= LineLength + 1;
	}
}

function StartTyping(coerce string Text)
{
	GotoState('Typing');
	SetInputText(Text);
	SetCursorPos(Len(Text));
}

function PostRender_Console(Canvas Canvas);
function bool InputKey(int ControllerId, name Key, EInputEvent Event,
	optional float AmountDepressed = 1.0, optional bool bGamepad = false);

function bool InputChar(int ControllerId, string Unicode)
{
	return bCaptureKeyInput;
}

function bool IsUIConsoleOpen()
{
	return bEnableUI && Outer.UIController.SceneClient.ActiveScenes.Find(LargeConsoleScene) != -1;
}

function bool IsUIMiniConsoleOpen()
{
	return bEnableUI && Outer.UIController.SceneClient.ActiveScenes.Find(MiniConsoleScene) != -1;
}

function FlushPlayerInput()
{
	local PlayerController PC;

	if (ConsoleTargetPlayer != None)
	{
		PC = ConsoleTargetPlayer.Actor;
	}
	else if (Outer.Outer.GamePlayers.Length > 0 && Outer.Outer.GamePlayers[0].Actor != None)
	{
		PC = Outer.Outer.GamePlayers[0].Actor;
	}
	if (PC != None && PC.PlayerInput != None)
	{
		PC.PlayerInput.ResetInput();
	}
}

state Typing
{
	function bool InputChar(int ControllerId, string Unicode)
	{
		local int Character;

		if (IsUIMiniConsoleOpen())
		{
			return false;
		}
		if (bCaptureKeyInput)
		{
			return true;
		}
		while (Len(Unicode) > 0)
		{
			Character = Asc(Left(Unicode, 1));
			Unicode = Mid(Unicode, 1);
			if (Character >= 32 && Character < 256
				&& Character != Asc(string(TypeKey)) && Character != Asc(string(ConsoleKey)))
			{
				SetInputText(Left(TypedStr, TypedStrPos) $ Chr(Character) $ Right(TypedStr, Len(TypedStr) - TypedStrPos));
				SetCursorPos(TypedStrPos + 1);
			}
		}
		return true;
	}

	function bool InputKey(int ControllerId, name Key, EInputEvent Event,
		optional float AmountDepressed = 1.0, optional bool bGamepad = false)
	{
		local string Temp;

		if (Event == IE_Pressed)
		{
			bCaptureKeyInput = false;
		}
		if (Key == 'Escape' && Event == IE_Released)
		{
			if (TypedStr != "")
			{
				SetInputText("");
				SetCursorPos(0);
				HistoryCur = HistoryTop;
			}
			else
			{
				GotoState('');
			}
			return true;
		}
		if (Key == ConsoleKey && Event == IE_Pressed)
		{
			GotoState('Open');
			bCaptureKeyInput = true;
			return true;
		}
		if (Key == TypeKey && Event == IE_Pressed)
		{
			GotoState('');
			bCaptureKeyInput = true;
			return true;
		}
		if (Key == 'Enter' && Event == IE_Released)
		{
			if (TypedStr != "")
			{
				Temp = TypedStr;
				SetInputText("");
				SetCursorPos(0);
				ConsoleCommand(Temp);
				OutputText("");
			}
			GotoState('');
			return true;
		}
		if (Global.InputKey(ControllerId, Key, Event, AmountDepressed, bGamepad))
		{
			return true;
		}
		if (Event != IE_Pressed && Event != IE_Repeat)
		{
			return Key != 'LeftMouseButton' && Key != 'MiddleMouseButton' && Key != 'RightMouseButton';
		}

		if (Key == 'Up')
		{
			if (HistoryBot >= 0)
			{
				if (HistoryCur == HistoryBot)
				{
					HistoryCur = HistoryTop;
				}
				else
				{
					HistoryCur--;
					if (HistoryCur < 0)
					{
						HistoryCur = MaxHistory - 1;
					}
				}
				SetInputText(History[HistoryCur]);
				SetCursorPos(Len(History[HistoryCur]));
			}
		}
		else if (Key == 'Down')
		{
			if (HistoryBot >= 0)
			{
				HistoryCur = HistoryCur == HistoryTop ? HistoryBot : (HistoryCur + 1) % MaxHistory;
				SetInputText(History[HistoryCur]);
				SetCursorPos(Len(History[HistoryCur]));
			}
		}
		else if (Key == 'BackSpace')
		{
			if (TypedStrPos > 0)
			{
				SetInputText(Left(TypedStr, TypedStrPos - 1) $ Right(TypedStr, Len(TypedStr) - TypedStrPos));
				SetCursorPos(TypedStrPos - 1);
			}
		}
		else if (Key == 'Delete')
		{
			if (TypedStrPos < Len(TypedStr))
			{
				SetInputText(Left(TypedStr, TypedStrPos) $ Right(TypedStr, Len(TypedStr) - TypedStrPos - 1));
			}
		}
		else if (Key == 'Left')
		{
			SetCursorPos(Max(0, TypedStrPos - 1));
		}
		else if (Key == 'Right')
		{
			SetCursorPos(Min(Len(TypedStr), TypedStrPos + 1));
		}
		else if (Key == 'Home')
		{
			SetCursorPos(0);
		}
		else if (Key == 'End')
		{
			SetCursorPos(Len(TypedStr));
		}
		return true;
	}

	event PostRender_Console(Canvas Canvas)
	{
		local float XL, YL, ClipX, ClipY, LeftPos;
		local string OutStr;

		if (IsUIMiniConsoleOpen())
		{
			return;
		}
		Global.PostRender_Console(Canvas);
		Canvas.Font = class'Engine'.Static.GetSmallFont();
		OutStr = "(>" @ TypedStr;
		Canvas.StrLen(OutStr, XL, YL);
		ClipX = Canvas.ClipX;
		ClipY = Canvas.ClipY;
		LeftPos = 0;
		if (class'WorldInfo'.Static.IsConsoleBuild())
		{
			ClipX -= 32;
			ClipY -= 32;
			LeftPos = 32;
		}
		Canvas.SetPos(LeftPos, ClipY - 6 - YL);
		Canvas.DrawTile(DefaultTexture_Black, ClipX, YL + 6, 0, 0, 32, 32);
		Canvas.SetPos(LeftPos, ClipY - 6 - YL);
		Canvas.SetDrawColor(0, 255, 0);
		Canvas.DrawTile(DefaultTexture_White, ClipX, 2, 0, 0, 32, 32);
		Canvas.SetPos(LeftPos, ClipY - 3 - YL);
		Canvas.bCenter = false;
		Canvas.DrawText(OutStr, false);

		OutStr = "(>" @ Left(TypedStr, TypedStrPos);
		Canvas.StrLen(OutStr, XL, YL);
		Canvas.SetPos(LeftPos + XL, ClipY - 1 - YL);
		Canvas.DrawText("_");
	}

	event BeginState(name PreviousStateName)
	{
		if (bEnableUI && MiniConsoleScene != None)
		{
			Outer.UIController.OpenScene(MiniConsoleScene);
		}
		else if (PreviousStateName == '')
		{
			FlushPlayerInput();
		}
		bCaptureKeyInput = true;
		HistoryCur = HistoryTop;
	}

	event EndState(name NextStateName)
	{
		if (MiniConsoleScene != None)
		{
			Outer.UIController.CloseScene(MiniConsoleScene);
		}
	}
}

state Open
{
	function bool InputChar(int ControllerId, string Unicode)
	{
		local int Character;

		if (bCaptureKeyInput)
		{
			return true;
		}
		while (Len(Unicode) > 0)
		{
			Character = Asc(Left(Unicode, 1));
			Unicode = Mid(Unicode, 1);
			if (Character >= 32 && Character < 256
				&& Character != Asc(string(TypeKey)) && Character != Asc(string(ConsoleKey)))
			{
				SetInputText(Left(TypedStr, TypedStrPos) $ Chr(Character) $ Right(TypedStr, Len(TypedStr) - TypedStrPos));
				SetCursorPos(TypedStrPos + 1);
			}
		}
		return true;
	}

	function bool InputKey(int ControllerId, name Key, EInputEvent Event,
		optional float AmountDepressed = 1.0, optional bool bGamepad = false)
	{
		local string Temp;

		if (Event == IE_Pressed)
		{
			bCaptureKeyInput = false;
		}
		if (Key == 'LeftControl')
		{
			if (Event == IE_Released)
			{
				bCtrl = false;
			}
			else if (Event == IE_Pressed)
			{
				bCtrl = true;
			}
			return true;
		}
		else if (Key == 'Escape' && Event == IE_Released)
		{
			if (TypedStr != "")
			{
				SetInputText("");
				SetCursorPos(0);
				HistoryCur = HistoryTop;
			}
			else
			{
				GotoState('');
			}
			return true;
		}
		else if (Key == ConsoleKey && Event == IE_Pressed)
		{
			GotoState('');
			bCaptureKeyInput = true;
			return true;
		}
		else if (Key == TypeKey && Event == IE_Pressed)
		{
			GotoState('Typing');
			bCaptureKeyInput = true;
			return true;
		}
		else if (Key == 'Enter' && Event == IE_Released)
		{
			if (TypedStr != "")
			{
				Temp = TypedStr;
				SetInputText("");
				SetCursorPos(0);
				if (Temp ~= "cls")
				{
					ClearOutput();
				}
				else
				{
					ConsoleCommand(Temp);
				}
			}
			return true;
		}
		else if (Global.InputKey(ControllerId, Key, Event, AmountDepressed, bGamepad))
		{
			return true;
		}
		else if (Event != IE_Pressed && Event != IE_Repeat)
		{
			return Key != 'LeftMouseButton' && Key != 'MiddleMouseButton' && Key != 'RightMouseButton';
		}

		if (Key == 'Up')
		{
			if (!bCtrl)
			{
				if (HistoryBot >= 0)
				{
					if (HistoryCur == HistoryBot)
					{
						HistoryCur = HistoryTop;
					}
					else
					{
						HistoryCur--;
						if (HistoryCur < 0)
						{
							HistoryCur = MaxHistory - 1;
						}
					}
					SetInputText(History[HistoryCur]);
					SetCursorPos(Len(History[HistoryCur]));
				}
			}
			else if (SBPos < Scrollback.Length - 1)
			{
				SBPos++;
				if (SBPos >= Scrollback.Length)
				{
					SBPos = Scrollback.Length - 1;
				}
			}
		}
		else if (Key == 'Down')
		{
			if (!bCtrl)
			{
				if (HistoryBot >= 0)
				{
					HistoryCur = HistoryCur == HistoryTop ? HistoryBot : (HistoryCur + 1) % MaxHistory;
					SetInputText(History[HistoryCur]);
					SetCursorPos(Len(History[HistoryCur]));
				}
			}
			else if (SBPos > 0)
			{
				SBPos--;
				if (SBPos < 0)
				{
					SBPos = 0;
				}
			}
		}
		else if (Key == 'BackSpace')
		{
			if (TypedStrPos > 0)
			{
				SetInputText(Left(TypedStr, TypedStrPos - 1) $ Right(TypedStr, Len(TypedStr) - TypedStrPos));
				SetCursorPos(TypedStrPos - 1);
			}
		}
		else if (Key == 'Delete')
		{
			if (TypedStrPos < Len(TypedStr))
			{
				SetInputText(Left(TypedStr, TypedStrPos) $ Right(TypedStr, Len(TypedStr) - TypedStrPos - 1));
			}
		}
		else if (Key == 'Left')
		{
			SetCursorPos(Max(0, TypedStrPos - 1));
		}
		else if (Key == 'Right')
		{
			SetCursorPos(Min(Len(TypedStr), TypedStrPos + 1));
		}
		else if (Key == 'Home')
		{
			if (bCtrl)
			{
				SBPos = 0;
			}
			else
			{
				SetCursorPos(0);
			}
		}
		else if (Key == 'End')
		{
			if (bCtrl)
			{
				SBPos = Scrollback.Length - 1;
			}
			else
			{
				SetCursorPos(Len(TypedStr));
			}
		}
		else if (Key == 'PageUp' || Key == 'MouseScrollUp')
		{
			if (SBPos < Scrollback.Length - 1)
			{
				SBPos += bCtrl ? 5 : 1;
				if (SBPos >= Scrollback.Length)
				{
					SBPos = Scrollback.Length - 1;
				}
			}
		}
		else if (Key == 'PageDown' || Key == 'MouseScrollDown')
		{
			if (SBPos > 0)
			{
				SBPos -= bCtrl ? 5 : 1;
				if (SBPos < 0)
				{
					SBPos = 0;
				}
			}
		}
		return true;
	}

	event PostRender_Console(Canvas Canvas)
	{
		local float Height, XL, YL, Y;
		local string OutStr;
		local int Idx;

		if (IsUIConsoleOpen())
		{
			return;
		}
		Canvas.Font = class'Engine'.Static.GetSmallFont();
		Height = Canvas.ClipY * 0.75;
		Canvas.SetDrawColor(255, 255, 255, 255);
		Canvas.SetPos(0, 0);
		Canvas.DrawTile(DefaultTexture_Black, Canvas.ClipX, Height, 0, 0, 32, 32);

		OutStr = "(>" @ TypedStr;
		Canvas.StrLen(OutStr, XL, YL);
		Canvas.SetPos(0, Height - 12 - YL);
		Canvas.SetDrawColor(0, 255, 0);
		Canvas.DrawTile(DefaultTexture_White, Canvas.ClipX, 2, 0, 0, 32, 32);
		Canvas.SetPos(0, Height);
		Canvas.DrawTile(DefaultTexture_White, Canvas.ClipX, 2, 0, 0, 32, 32);
		Canvas.SetPos(0, Height - 5 - YL);
		Canvas.bCenter = false;
		Canvas.DrawText(OutStr, false);

		OutStr = "(>" @ Left(TypedStr, TypedStrPos);
		Canvas.StrLen(OutStr, XL, YL);
		Canvas.SetPos(XL, Height - 3 - YL);
		Canvas.DrawText("_");

		Idx = SBHead - SBPos;
		Y = Height - 16 - YL * 2;
		if (Scrollback.Length == 0)
		{
			return;
		}
		Canvas.SetDrawColor(255, 255, 255, 255);
		while (Y > YL && Idx >= 0)
		{
			Canvas.SetPos(0, Y);
			Canvas.DrawText(Scrollback[Idx], false);
			Idx--;
			Y -= YL;
		}
	}

	event BeginState(name PreviousStateName)
	{
		bCaptureKeyInput = true;
		HistoryCur = HistoryTop;
		SBPos = 0;
		bCtrl = false;
		if (bEnableUI && LargeConsoleScene != None)
		{
			Outer.UIController.OpenScene(LargeConsoleScene);
		}
		else if (PreviousStateName == '')
		{
			FlushPlayerInput();
		}
	}

	event EndState(name NextStateName)
	{
		if (LargeConsoleScene != None)
		{
			Outer.UIController.CloseScene(LargeConsoleScene);
		}
	}
}

defaultproperties
{
	DefaultTexture_Black=Texture2D'EngineResources.Black'
	DefaultTexture_White=Texture2D'EngineResources.White'
	ConsoleKey=Tilde
	MaxScrollbackSize=1024
	HistoryBot=-1
	OnReceivedNativeInputKey=InputKey
	OnReceivedNativeInputChar=InputChar
}
