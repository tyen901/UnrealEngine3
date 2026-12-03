class Input extends Interaction
	native(UserInterface)
	config(Input)
	transient;

struct native KeyBind
{
	var config name Name;
	var config string Command;
	var config bool Control, Shift, Alt;

	structcpptext
	{
		FKeyBind()
			: Name(), Control(FALSE), Shift(FALSE), Alt(FALSE)
		{}
	}
};

struct native InputOverridePair
{
	var config name Key;
	var config KeyBind Binding;
};

var config array<KeyBind> Bindings;
var config array<InputOverridePair> OverrideBindings;
var const array<name> PressedKeys;
var const EInputEvent CurrentEvent;
var const float CurrentDelta;
var const float CurrentDeltaTime;
var native const Map{FName,void*} NameToPtr;
var native const init array<pointer> AxisArray{FLOAT};

cpptext
{
	virtual UBOOL InputKey(INT ControllerId, FName Key, EInputEvent Event, FLOAT AmountDepressed = 1.f, UBOOL bGamepad = FALSE);
	virtual UBOOL InputAxis(INT ControllerId, FName Key, FLOAT Delta, FLOAT DeltaTime, UBOOL bGamepad = FALSE);
	virtual void Tick(FLOAT DeltaTime);
	UBOOL IsPressed(FName InKey) const;
	UBOOL IsCtrlPressed() const;
	UBOOL IsShiftPressed() const;
	UBOOL IsAltPressed() const;
	virtual UBOOL Exec(const TCHAR* Cmd, FOutputDevice& Ar);
	virtual void FlushPressedKeys() { PressedKeys.Empty(); }
	BYTE* FindButtonName(const TCHAR* ButtonName);
	FLOAT* FindAxisName(const TCHAR* ButtonName);
	FString GetBindNameFromCommand(const FString& KeyCommand, INT* StartBindIndex = NULL) const;
	void ExecInputCommands(const TCHAR* Cmd, FOutputDevice& Ar);
	virtual void UpdateAxisValue(FLOAT* Axis, FLOAT Delta);
}

exec function SetBind(name BindName, string Command)
{
	local KeyBind NewBind;
	local int BindIndex;

	for (BindIndex = Bindings.Length - 1; BindIndex >= 0; --BindIndex)
	{
		if (Bindings[BindIndex].Name == BindName)
		{
			Bindings.Remove(BindIndex, 1);
			break;
		}
	}

	NewBind.Name = BindName;
	NewBind.Command = Command;
	Bindings[Bindings.Length] = NewBind;
	SaveConfig();
}

native function string GetBind(name Key);
native function ResetInput();
