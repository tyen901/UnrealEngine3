class CoverReplicator extends ReplicationInfo
	notplaceable
	hidecategories(Navigation, Movement, Collision)
	dependson(CoverLink);

struct ManualCoverTypeInfo
{
	var byte SlotIndex;
	var CoverLink.ECoverType ManualCoverType;

	structdefaultproperties
	{
		SlotIndex=0
		ManualCoverType=CT_None
	}
};

struct CoverReplicationInfo
{
	var CoverLink Link;
	var array<byte> SlotsEnabled;
	var array<byte> SlotsDisabled;
	var array<byte> SlotsAdjusted;
	var array<ManualCoverTypeInfo> SlotsCoverTypeChanged;

	structdefaultproperties
	{
		Link=none
		SlotsEnabled=()
		SlotsDisabled=()
		SlotsAdjusted=()
		SlotsCoverTypeChanged=()
	}
};

var array<CoverReplicationInfo> CoverReplicationData;

function PurgeOldEntries()
{
	local int I;

	I = 0;
	J0x07:
	if(I < CoverReplicationData.Length)
	{
		if(CoverReplicationData[I].Link == none)
		{
			CoverReplicationData.Remove(I--, 1);
		}
		I++;
		goto J0x07;
	}
}

function ReplicateInitialCoverInfo()
{
	local CoverReplicator CoverReplicatorBase;

	CoverReplicatorBase = WorldInfo.Game.GetCoverReplicator();
	CoverReplicatorBase.PurgeOldEntries();
	CoverReplicationData = CoverReplicatorBase.CoverReplicationData;
	if(PlayerController(Owner) != none)
	{
		ServerSendInitialCoverReplicationInfo(0);
	}
}

reliable server function ServerSendInitialCoverReplicationInfo(int Index)
{
	local byte SlotsArrayIndex, NumSlotsEnabled, NumSlotsDisabled, NumSlotsAdjusted, NumCoverTypesChanged, SlotsEnabled[8],
		SlotsDisabled[8], SlotsAdjusted[8];

	local ManualCoverTypeInfo SlotsCoverTypeChanged[8];
	local int I;
	local bool bDone;

	J0x00:
	if((Index < CoverReplicationData.Length) && CoverReplicationData[Index].Link == none)
	{
		CoverReplicationData.Remove(Index, 1);
		goto J0x00;
	}
	if(Index < CoverReplicationData.Length)
	{
		SlotsArrayIndex = 0;
		J0x55:
		NumSlotsEnabled = byte(Clamp(CoverReplicationData[Index].SlotsEnabled.Length - int(SlotsArrayIndex), 0, 8));
		NumSlotsDisabled = byte(Clamp(CoverReplicationData[Index].SlotsDisabled.Length - int(SlotsArrayIndex), 0, 8));
		NumSlotsAdjusted = byte(Clamp(CoverReplicationData[Index].SlotsAdjusted.Length - int(SlotsArrayIndex), 0, 8));
		NumCoverTypesChanged = byte(Clamp(CoverReplicationData[Index].SlotsCoverTypeChanged.Length - int(SlotsArrayIndex), 0, 8));
		if(int(NumSlotsEnabled) == int(0))
		{
			I = 0;
			J0x120:
			if(I < 8)
			{
				SlotsEnabled[I] = 0;
				I++;
				goto J0x120;
			}
		}
		else
		{
			I = 0;
			J0x14E:
			if(I < int(NumSlotsEnabled))
			{
				SlotsEnabled[I] = CoverReplicationData[Index].SlotsEnabled[int(SlotsArrayIndex) + I];
				I++;
				goto J0x14E;
			}
		}
		if(int(NumSlotsDisabled) == int(0))
		{
			I = 0;
			J0x1B1:
			if(I < 8)
			{
				SlotsDisabled[I] = 0;
				I++;
				goto J0x1B1;
			}
		}
		else
		{
			I = 0;
			J0x1DF:
			if(I < int(NumSlotsDisabled))
			{
				SlotsDisabled[I] = CoverReplicationData[Index].SlotsDisabled[int(SlotsArrayIndex) + I];
				I++;
				goto J0x1DF;
			}
		}
		if(int(NumSlotsAdjusted) == int(0))
		{
			I = 0;
			J0x242:
			if(I < 8)
			{
				SlotsAdjusted[I] = 0;
				I++;
				goto J0x242;
			}
		}
		else
		{
			I = 0;
			J0x270:
			if(I < int(NumSlotsAdjusted))
			{
				SlotsAdjusted[I] = CoverReplicationData[Index].SlotsAdjusted[int(SlotsArrayIndex) + I];
				I++;
				goto J0x270;
			}
		}
		if(int(NumCoverTypesChanged) == int(0))
		{
			I = 0;
			J0x2D3:
			if(I < 8)
			{
				SlotsCoverTypeChanged[I].SlotIndex = 0;
				SlotsCoverTypeChanged[I].ManualCoverType = 0;
				I++;
				goto J0x2D3;
			}
		}
		else
		{
			I = 0;
			J0x325:
			if(I < int(NumCoverTypesChanged))
			{
				SlotsCoverTypeChanged[I] = CoverReplicationData[Index].SlotsCoverTypeChanged[int(SlotsArrayIndex) + I];
				I++;
				goto J0x325;
			}
		}
		bDone = ((((CoverReplicationData[Index].SlotsEnabled.Length - int(SlotsArrayIndex)) <= 8) && (CoverReplicationData[Index].SlotsDisabled.Length - int(SlotsArrayIndex)) <= 8) && (CoverReplicationData[Index].SlotsAdjusted.Length - int(SlotsArrayIndex)) <= 8) && (CoverReplicationData[Index].SlotsCoverTypeChanged.Length - int(SlotsArrayIndex)) <= 8;
		ClientReceiveInitialCoverReplicationInfo(Index, CoverReplicationData[Index].Link, NumSlotsEnabled, SlotsEnabled, NumSlotsDisabled, SlotsDisabled, NumSlotsAdjusted, SlotsAdjusted, NumCoverTypesChanged, SlotsCoverTypeChanged, bDone);
		SlotsArrayIndex += 8;
		if(!(bDone))
			goto J0x55;
	}
}

reliable client simulated function ClientReceiveInitialCoverReplicationInfo(int Index, CoverLink Link, byte NumSlotsEnabled, byte SlotsEnabled[8], byte NumSlotsDisabled, byte SlotsDisabled[8], byte NumSlotsAdjusted, byte SlotsAdjusted[8], byte NumCoverTypesChanged, ManualCoverTypeInfo SlotsCoverTypeChanged[8], bool bDone)
{
	local int I;

	if(Link == none)
	{
		if(bDone)
		{
			ServerSendInitialCoverReplicationInfo(Index);
		}
	}
	else
	{
		I = 0;
		J0x2D:
		if(I < int(NumSlotsEnabled))
		{
			Link.SetSlotEnabled(int(SlotsEnabled[I]), true);
			I++;
			goto J0x2D;
		}
		I = 0;
		J0x71:
		if(I < int(NumSlotsDisabled))
		{
			Link.SetSlotEnabled(int(SlotsDisabled[I]), false);
			I++;
			goto J0x71;
		}
		I = 0;
		J0xB5:
		if(I < int(NumSlotsAdjusted))
		{
			if(Link.AutoAdjustSlot(int(SlotsAdjusted[I]), false) && Link.Slots[int(SlotsAdjusted[I])].SlotOwner != none)
			{
				Link.Slots[int(SlotsAdjusted[I])].SlotOwner.NotifyCoverAdjusted();
			}
			I++;
			goto J0xB5;
		}
		I = 0;
		J0x15F:
		if(I < int(NumCoverTypesChanged))
		{
			Link.Slots[int(SlotsCoverTypeChanged[I].SlotIndex)].CoverType = SlotsCoverTypeChanged[I].ManualCoverType;
			if(Link.Slots[int(SlotsCoverTypeChanged[I].SlotIndex)].SlotOwner != none)
			{
				Link.Slots[int(SlotsCoverTypeChanged[I].SlotIndex)].SlotOwner.NotifyCoverAdjusted();
			}
			I++;
			goto J0x15F;
		}
		if(bDone)
		{
			ServerSendInitialCoverReplicationInfo(Index + 1);
		}
	}
}

function NotifyEnabledSlots(CoverLink Link, const out array<int> SlotIndices)
{
	local int Index, SlotIndex, I;
	local PlayerController PC;

	Index = CoverReplicationData.Find('Link', Link);
	if(Index == -1)
	{
		Index = CoverReplicationData.Length;
		CoverReplicationData.Length = CoverReplicationData.Length + 1;
		CoverReplicationData[Index].Link = Link;
		I = 0;
		J0x6A:
		if(I < SlotIndices.Length)
		{
			CoverReplicationData[Index].SlotsEnabled[I] = byte(SlotIndices[I]);
			I++;
			goto J0x6A;
		}
	}
	else
	{
		I = 0;
		J0xB8:
		if(I < SlotIndices.Length)
		{
			SlotIndex = CoverReplicationData[Index].SlotsEnabled.Find(byte(SlotIndices[I]));
			if(SlotIndex == -1)
			{
				CoverReplicationData[Index].SlotsEnabled[CoverReplicationData[Index].SlotsEnabled.Length] = byte(SlotIndices[I]);
			}
			SlotIndex = CoverReplicationData[Index].SlotsDisabled.Find(byte(SlotIndices[I]));
			if(SlotIndex != -1)
			{
				CoverReplicationData[Index].SlotsDisabled.Remove(SlotIndex, 1);
			}
			I++;
			goto J0xB8;
		}
	}
	if(WorldInfo.Game.GetCoverReplicator() == self)
	{
		foreach WorldInfo.AllControllers(Class'Engine.PlayerController', PC)
		{
			if(PC.MyCoverReplicator == none)
			{
				PC.SpawnCoverReplicator();
				continue;
			}
			PC.MyCoverReplicator.NotifyEnabledSlots(Link, SlotIndices);
		}
	}
	if(PlayerController(Owner) != none)
	{
		ServerSendEnabledSlots(Index);
	}
}

reliable server function ServerSendEnabledSlots(int Index)
{
	local int SlotsArrayIndex;
	local byte NumSlotsEnabled, SlotsEnabled[8];
	local int I;
	local bool bDone;

	if(CoverReplicationData[Index].Link != none)
	{
		SlotsArrayIndex = 0;
		J0x23:
		NumSlotsEnabled = byte(Clamp(CoverReplicationData[Index].SlotsEnabled.Length - SlotsArrayIndex, 0, 8));
		I = 0;
		J0x55:
		if(I < int(NumSlotsEnabled))
		{
			SlotsEnabled[I] = CoverReplicationData[Index].SlotsEnabled[SlotsArrayIndex + I];
			I++;
			goto J0x55;
		}
		bDone = (CoverReplicationData[Index].SlotsEnabled.Length - SlotsArrayIndex) <= 8;
		ClientReceiveEnabledSlots(Index, CoverReplicationData[Index].Link, NumSlotsEnabled, SlotsEnabled, bDone);
		SlotsArrayIndex += 8;
		if(!(bDone))
			goto J0x23;
	}
}

reliable client simulated function ClientReceiveEnabledSlots(int Index, CoverLink Link, byte NumSlotsEnabled, byte SlotsEnabled[8], bool bDone)
{
	local int I;

	if(Link == none)
	{
		if(bDone)
		{
			ServerSendEnabledSlots(Index);
		}
	}
	else
	{
		I = 0;
		J0x2D:
		if(I < int(NumSlotsEnabled))
		{
			Link.SetSlotEnabled(int(SlotsEnabled[I]), true);
			I++;
			goto J0x2D;
		}
	}
}

function NotifyDisabledSlots(CoverLink Link, const out array<int> SlotIndices)
{
	local int Index, SlotIndex, I;
	local PlayerController PC;

	Index = CoverReplicationData.Find('Link', Link);
	if(Index == -1)
	{
		Index = CoverReplicationData.Length;
		CoverReplicationData.Length = CoverReplicationData.Length + 1;
		CoverReplicationData[Index].Link = Link;
		I = 0;
		J0x6A:
		if(I < SlotIndices.Length)
		{
			CoverReplicationData[Index].SlotsDisabled[I] = byte(SlotIndices[I]);
			I++;
			goto J0x6A;
		}
	}
	else
	{
		I = 0;
		J0xB8:
		if(I < SlotIndices.Length)
		{
			SlotIndex = CoverReplicationData[Index].SlotsDisabled.Find(byte(SlotIndices[I]));
			if(SlotIndex == -1)
			{
				CoverReplicationData[Index].SlotsDisabled[CoverReplicationData[Index].SlotsDisabled.Length] = byte(SlotIndices[I]);
			}
			SlotIndex = CoverReplicationData[Index].SlotsEnabled.Find(byte(SlotIndices[I]));
			if(SlotIndex != -1)
			{
				CoverReplicationData[Index].SlotsEnabled.Remove(SlotIndex, 1);
			}
			I++;
			goto J0xB8;
		}
	}
	if(WorldInfo.Game.GetCoverReplicator() == self)
	{
		foreach WorldInfo.AllControllers(Class'Engine.PlayerController', PC)
		{
			if(PC.MyCoverReplicator == none)
			{
				PC.SpawnCoverReplicator();
				continue;
			}
			PC.MyCoverReplicator.NotifyDisabledSlots(Link, SlotIndices);
		}
	}
	if(PlayerController(Owner) != none)
	{
		ServerSendDisabledSlots(Index);
	}
}

reliable server function ServerSendDisabledSlots(int Index)
{
	local int SlotsArrayIndex;
	local byte NumSlotsDisabled, SlotsDisabled[8];
	local int I;
	local bool bDone;

	if(CoverReplicationData[Index].Link != none)
	{
		SlotsArrayIndex = 0;
		J0x23:
		NumSlotsDisabled = byte(Clamp(CoverReplicationData[Index].SlotsDisabled.Length - SlotsArrayIndex, 0, 8));
		I = 0;
		J0x55:
		if(I < int(NumSlotsDisabled))
		{
			SlotsDisabled[I] = CoverReplicationData[Index].SlotsDisabled[SlotsArrayIndex + I];
			I++;
			goto J0x55;
		}
		bDone = (CoverReplicationData[Index].SlotsDisabled.Length - SlotsArrayIndex) <= 8;
		ClientReceiveDisabledSlots(Index, CoverReplicationData[Index].Link, NumSlotsDisabled, SlotsDisabled, bDone);
		SlotsArrayIndex += 8;
		if(!(bDone))
			goto J0x23;
	}
}

reliable client simulated function ClientReceiveDisabledSlots(int Index, CoverLink Link, byte NumSlotsDisabled, byte SlotsDisabled[8], bool bDone)
{
	local int I;

	if(Link == none)
	{
		if(bDone)
		{
			ServerSendDisabledSlots(Index);
		}
	}
	else
	{
		I = 0;
		J0x2D:
		if(I < int(NumSlotsDisabled))
		{
			Link.SetSlotEnabled(int(SlotsDisabled[I]), false);
			I++;
			goto J0x2D;
		}
	}
}

function NotifyAutoAdjustSlots(CoverLink Link, const out array<int> SlotIndices)
{
	local int Index, SlotIndex, I;
	local PlayerController PC;

	Index = CoverReplicationData.Find('Link', Link);
	if(Index == -1)
	{
		Index = CoverReplicationData.Length;
		CoverReplicationData.Length = CoverReplicationData.Length + 1;
		CoverReplicationData[Index].Link = Link;
		I = 0;
		J0x6A:
		if(I < SlotIndices.Length)
		{
			CoverReplicationData[Index].SlotsAdjusted[I] = byte(SlotIndices[I]);
			I++;
			goto J0x6A;
		}
	}
	else
	{
		I = 0;
		J0xB8:
		if(I < SlotIndices.Length)
		{
			SlotIndex = CoverReplicationData[Index].SlotsAdjusted.Find(byte(SlotIndices[I]));
			if(SlotIndex == -1)
			{
				CoverReplicationData[Index].SlotsAdjusted[CoverReplicationData[Index].SlotsAdjusted.Length] = byte(SlotIndices[I]);
			}
			SlotIndex = CoverReplicationData[Index].SlotsCoverTypeChanged.Find('SlotIndex', byte(SlotIndices[I]));
			if(SlotIndex != -1)
			{
				CoverReplicationData[Index].SlotsCoverTypeChanged.Remove(SlotIndex, 1);
			}
			I++;
			goto J0xB8;
		}
	}
	if(WorldInfo.Game.GetCoverReplicator() == self)
	{
		foreach WorldInfo.AllControllers(Class'Engine.PlayerController', PC)
		{
			if(PC.MyCoverReplicator == none)
			{
				PC.SpawnCoverReplicator();
				continue;
			}
			PC.MyCoverReplicator.NotifyAutoAdjustSlots(Link, SlotIndices);
		}
	}
	if(PlayerController(Owner) != none)
	{
		ServerSendAdjustedSlots(Index);
	}
}

reliable server function ServerSendAdjustedSlots(int Index)
{
	local int SlotsArrayIndex;
	local byte NumSlotsAdjusted, SlotsAdjusted[8];
	local int I;
	local bool bDone;

	if(CoverReplicationData[Index].Link != none)
	{
		SlotsArrayIndex = 0;
		J0x23:
		NumSlotsAdjusted = byte(Clamp(CoverReplicationData[Index].SlotsAdjusted.Length - SlotsArrayIndex, 0, 8));
		I = 0;
		J0x55:
		if(I < int(NumSlotsAdjusted))
		{
			SlotsAdjusted[I] = CoverReplicationData[Index].SlotsAdjusted[SlotsArrayIndex + I];
			I++;
			goto J0x55;
		}
		bDone = (CoverReplicationData[Index].SlotsAdjusted.Length - SlotsArrayIndex) <= 8;
		ClientReceiveAdjustedSlots(Index, CoverReplicationData[Index].Link, NumSlotsAdjusted, SlotsAdjusted, bDone);
		SlotsArrayIndex += 8;
		if(!(bDone))
			goto J0x23;
	}
}

reliable client simulated function ClientReceiveAdjustedSlots(int Index, CoverLink Link, byte NumSlotsAdjusted, byte SlotsAdjusted[8], bool bDone)
{
	local int I;

	if(Link == none)
	{
		if(bDone)
		{
			ServerSendAdjustedSlots(Index);
		}
	}
	else
	{
		I = 0;
		J0x2D:
		if(I < int(NumSlotsAdjusted))
		{
			if(Link.AutoAdjustSlot(int(SlotsAdjusted[I]), false) && Link.Slots[int(SlotsAdjusted[I])].SlotOwner != none)
			{
				Link.Slots[int(SlotsAdjusted[I])].SlotOwner.NotifyCoverAdjusted();
			}
			I++;
			goto J0x2D;
		}
	}
}

function NotifySetManualCoverTypeForSlots(CoverLink Link, const out array<int> SlotIndices, CoverLink.ECoverType NewCoverType)
{
	local int Index, SlotIndex, I;
	local PlayerController PC;

	Index = CoverReplicationData.Find('Link', Link);
	if(Index == -1)
	{
		Index = CoverReplicationData.Length;
		CoverReplicationData.Length = CoverReplicationData.Length + 1;
		CoverReplicationData[Index].Link = Link;
		CoverReplicationData[Index].SlotsCoverTypeChanged.Length = SlotIndices.Length;
		I = 0;
		J0x88:
		if(I < SlotIndices.Length)
		{
			CoverReplicationData[Index].SlotsCoverTypeChanged[I].SlotIndex = byte(SlotIndices[I]);
			CoverReplicationData[Index].SlotsCoverTypeChanged[I].ManualCoverType = NewCoverType;
			I++;
			goto J0x88;
		}
	}
	else
	{
		I = 0;
		J0x10E:
		if(I < SlotIndices.Length)
		{
			SlotIndex = CoverReplicationData[Index].SlotsCoverTypeChanged.Find('SlotIndex', byte(SlotIndices[I]));
			if(SlotIndex == -1)
			{
				SlotIndex = CoverReplicationData[Index].SlotsCoverTypeChanged.Length;
				CoverReplicationData[Index].SlotsCoverTypeChanged.Length = CoverReplicationData[Index].SlotsCoverTypeChanged.Length + 1;
				CoverReplicationData[Index].SlotsCoverTypeChanged[SlotIndex].SlotIndex = byte(SlotIndices[I]);
			}
			CoverReplicationData[Index].SlotsCoverTypeChanged[SlotIndex].ManualCoverType = NewCoverType;
			SlotIndex = CoverReplicationData[Index].SlotsAdjusted.Find(byte(SlotIndices[I]));
			if(SlotIndex != -1)
			{
				CoverReplicationData[Index].SlotsAdjusted.Remove(SlotIndex, 1);
			}
			I++;
			goto J0x10E;
		}
	}
	if(WorldInfo.Game.GetCoverReplicator() == self)
	{
		foreach WorldInfo.AllControllers(Class'Engine.PlayerController', PC)
		{
			if(PC.MyCoverReplicator == none)
			{
				PC.SpawnCoverReplicator();
				continue;
			}
			PC.MyCoverReplicator.NotifySetManualCoverTypeForSlots(Link, SlotIndices, NewCoverType);
		}
	}
	if(PlayerController(Owner) != none)
	{
		ServerSendManualCoverTypeSlots(Index);
	}
}

reliable server function ServerSendManualCoverTypeSlots(int Index)
{
	local int SlotsArrayIndex;
	local byte NumCoverTypesChanged;
	local ManualCoverTypeInfo SlotsCoverTypeChanged[8];
	local int I;
	local bool bDone;

	if(CoverReplicationData[Index].Link != none)
	{
		SlotsArrayIndex = 0;
		J0x23:
		NumCoverTypesChanged = byte(Clamp(CoverReplicationData[Index].SlotsCoverTypeChanged.Length - SlotsArrayIndex, 0, 8));
		I = 0;
		J0x55:
		if(I < int(NumCoverTypesChanged))
		{
			SlotsCoverTypeChanged[I] = CoverReplicationData[Index].SlotsCoverTypeChanged[SlotsArrayIndex + I];
			I++;
			goto J0x55;
		}
		bDone = (CoverReplicationData[Index].SlotsCoverTypeChanged.Length - SlotsArrayIndex) <= 8;
		ClientReceiveManualCoverTypeSlots(Index, CoverReplicationData[Index].Link, NumCoverTypesChanged, SlotsCoverTypeChanged, bDone);
		SlotsArrayIndex += 8;
		if(!(bDone))
			goto J0x23;
	}
}

reliable client simulated function ClientReceiveManualCoverTypeSlots(int Index, CoverLink Link, byte NumCoverTypesChanged, ManualCoverTypeInfo SlotsCoverTypeChanged[8], bool bDone)
{
	local int I;

	if(Link == none)
	{
		if(bDone)
		{
			ServerSendManualCoverTypeSlots(Index);
		}
	}
	else
	{
		I = 0;
		J0x2D:
		if(I < int(NumCoverTypesChanged))
		{
			Link.Slots[int(SlotsCoverTypeChanged[I].SlotIndex)].CoverType = SlotsCoverTypeChanged[I].ManualCoverType;
			if(Link.Slots[int(SlotsCoverTypeChanged[I].SlotIndex)].SlotOwner != none)
			{
				Link.Slots[int(SlotsCoverTypeChanged[I].SlotIndex)].SlotOwner.NotifyCoverAdjusted();
			}
			I++;
			goto J0x2D;
		}
	}
}

defaultproperties
{
	bOnlyRelevantToOwner=true
	bAlwaysRelevant=false
	NetUpdateFrequency=0.1000000
}
