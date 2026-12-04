class SeqEvent_TakeDamage extends SequenceEvent;

var() float MinDamageAmount;
var() float DamageThreshold;
var() array<class<DamageType> > DamageTypes<AllowAbstract>;
var() array<class<DamageType> > IgnoreDamageTypes<AllowAbstract>;
var float CurrentDamage;

final function bool IsValidDamageType(class<DamageType> inDamageType)
{
	local int Idx;
	local bool bValidDamageType;

	if (DamageTypes.Length > 0)
	{
		for (Idx = 0; Idx < DamageTypes.Length; ++Idx)
		{
			if (ClassIsChildOf(inDamageType, DamageTypes[Idx]))
			{
				bValidDamageType = true;
				break;
			}
		}
		if (!bValidDamageType)
			return false;
	}

	for (Idx = 0; Idx < IgnoreDamageTypes.Length; ++Idx)
	{
		if (ClassIsChildOf(inDamageType, IgnoreDamageTypes[Idx]))
			return false;
	}
	return true;
}

final function HandleDamage(Actor InOriginator, Actor InInstigator,
	class<DamageType> inDamageType, int inAmount)
{
	local SeqVar_Float FloatVar;
	local bool bAlreadyActivatedThisTick;

	if (InOriginator != None && bEnabled && inAmount >= MinDamageAmount &&
		IsValidDamageType(inDamageType) &&
		(!bPlayerOnly || (InInstigator != None && InInstigator.IsPlayerOwned())))
	{
		CurrentDamage += inAmount;
		if (CurrentDamage >= DamageThreshold)
		{
			bAlreadyActivatedThisTick = bActive && ActivationTime ~= GetWorldInfo().TimeSeconds;
			if (CheckActivate(InOriginator, InInstigator, false))
			{
				foreach LinkedVariables(class'SeqVar_Float', FloatVar, "Damage Taken")
				{
					if (bAlreadyActivatedThisTick)
						FloatVar.FloatValue += CurrentDamage;
					else
						FloatVar.FloatValue = CurrentDamage;
				}

				if (DamageThreshold <= 0.0)
					CurrentDamage = 0.0;
				else
					CurrentDamage -= DamageThreshold;
			}
		}
	}
}

function Reset()
{
	Super.Reset();
	CurrentDamage = 0.0;
}

defaultproperties
{
	DamageThreshold=100.0
	VariableLinks(1)=(ExpectedType=class'SeqVar_Float',LinkDesc="Damage Taken",bWriteable=true,MinVars=1,MaxVars=255)
	ObjClassVersion=3
	ObjName="Take Damage"
	ObjCategory="Actor"
}
