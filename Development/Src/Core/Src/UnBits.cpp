/*=============================================================================
	UnBits.h: Unreal bitstream manipulation classes.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "CorePrivate.h"
#include "BitCopy/UE3BitCopy.h"

#if WITH_UE3_NETWORKING

// Table.
static BYTE GShift[8]={0x01,0x02,0x04,0x08,0x10,0x20,0x40,0x80};
static BYTE GMask [8]={0x00,0x01,0x03,0x07,0x0f,0x1f,0x3f,0x7f};

/*-----------------------------------------------------------------------------
	FBitWriter.
-----------------------------------------------------------------------------*/

/**
 * Constructor using known size the buffer needs to be
 */
FBitWriter::FBitWriter( INT InMaxBits )
:   Buffer		( (InMaxBits+7)>>3 )
,   Num			( 0 )
,	Max			( InMaxBits )
{
	appMemzero( &Buffer(0), Buffer.Num() );
	ArIsPersistent = ArIsSaving = 1;
	ArNetVer |= 0x80000000;
}

/**
 * Default constructor. Zeros everything.
 */
FBitWriter::FBitWriter(void) : Num(0), Max(0)
{
}

/**
 * Resets the bit writer back to its initial state
 */
void FBitWriter::Reset(void)
{
	FArchive::Reset();
	Num = 0;
	appMemzero( &Buffer(0), Buffer.Num() );
	ArIsPersistent = ArIsSaving = 1;
	ArNetVer |= 0x80000000;
}

void FBitWriter::SerializeBits( void* Src, INT LengthBits )
{
	if( Num+LengthBits<=Max )
	{
		//for( INT i=0; i<LengthBits; i++,Num++ )
		//	if( ((BYTE*)Src)[i>>3] & GShift[i&7] )
		//		Buffer(Num>>3) |= GShift[Num&7];
		if( LengthBits == 1 )
		{
			if( ((BYTE*)Src)[0] & 0x01 )
				Buffer(Num>>3) |= GShift[Num&7];
			Num++;
		}
		else
		{
			appBitsCpy( &Buffer(0), Num, (BYTE*)Src, 0, LengthBits);
			Num += LengthBits;
		}
	}
	else ArIsError = 1;
}
void FBitWriter::Serialize( void* Src, INT LengthBytes )
{
	//warning: Copied and pasted from FBitWriter::SerializeBits
	INT LengthBits = LengthBytes*8;
	if( Num+LengthBits<=Max )
	{
		appBitsCpy( &Buffer(0), Num, (BYTE*)Src, 0, LengthBits);
		Num += LengthBits;
	}
	else ArIsError = 1;
}
void FBitWriter::SerializeInt( DWORD& Value, DWORD ValueMax )
{
	if (Value > ValueMax)
	{
		debugf(NAME_Error, TEXT("FBitWriter::SerializeInt(): Value out of bounds (Value: %u, ValueMax: %u)"), Value, ValueMax);
		appErrorfDebug(TEXT("FBitWriter::SerializeInt(): Value out of bounds (Value: %u, ValueMax: %u)"), Value, ValueMax);
		Value = ValueMax;
	}
	if( Num+(INT)appCeilLogTwo(ValueMax)<=Max )
	{
		DWORD NewValue=0;
		for( DWORD Mask=1; NewValue+Mask<ValueMax && Mask; Mask*=2,Num++ )
		{
			if( Value&Mask )
			{
				Buffer(Num>>3) += GShift[Num&7];
				NewValue += Mask;
			}
		}
	} else ArIsError = 1;
}
/** serializes the specified value, but does not bounds check against Max; instead, it will wrap around if the value exceeds Max
 * (this differs from SerializeInt(), which clamps)
 * @param Result - the value to serialize
 * @param Max - maximum value to write; wrap Result if it exceeds this
 */
void FBitWriter::WriteIntWrapped(DWORD Value, DWORD ValueMax)
{
	//warning: Copied and pasted from FBitWriter::SerializeInt
	if( Num+(INT)appCeilLogTwo(ValueMax)<=Max )
	{
		DWORD NewValue=0;
		for( DWORD Mask=1; NewValue+Mask<ValueMax && Mask; Mask*=2,Num++ )
		{
			if( Value&Mask )
			{
				Buffer(Num>>3) += GShift[Num&7];
				NewValue += Mask;
			}
		}
	} else ArIsError = 1;
}
void FBitWriter::WriteBit( BYTE In )
{
	if( Num+1<=Max )
	{
		if( In )
			Buffer(Num>>3) |= GShift[Num&7];
		Num++;
	}
	else ArIsError = 1;
}

/*-----------------------------------------------------------------------------
	FBitWriterMark.
-----------------------------------------------------------------------------*/

void FBitWriterMark::Pop( FBitWriter& Writer )
{
	checkSlow(Num<=Writer.Num);
	checkSlow(Num<=Writer.Max);

	if( Num&7 )
	{
		Writer.Buffer(Num>>3) &= GMask[Num&7];
	}
	INT Start = (Num       +7)>>3;
	INT End   = (Writer.Num+7)>>3;
	if( End != Start )
	{
		checkSlow(Start<Writer.Buffer.Num());
		checkSlow(End<=Writer.Buffer.Num());
		appMemzero( &Writer.Buffer(Start), End-Start );
	}
	Writer.ArIsError = Overflowed;
	Writer.Num       = Num;
}

/*-----------------------------------------------------------------------------
	FBitReader.
-----------------------------------------------------------------------------*/

//
// Reads bitstreams.
//
FBitReader::FBitReader( BYTE* Src, INT CountBits )
:	Buffer		( (CountBits+7)>>3 )
,   Num			( CountBits )
,	Pos			( 0 )
{
	ArIsPersistent = ArIsLoading = 1;
	ArNetVer |= 0x80000000;
	if( Src )
	{
		appMemcpy( &Buffer(0), Src, (CountBits+7)>>3 );
	}
}
void FBitReader::SetData( FBitReader& Src, INT CountBits )
{
	Num        = CountBits;
	Pos        = 0;
	ArIsError  = 0;
	Buffer.Empty();
	Buffer.Add( (CountBits+7)>>3 );
	Src.SerializeBits( &Buffer(0), CountBits );
}
void FBitReader::SerializeBits( void* Dest, INT LengthBits )
{
	appMemzero( Dest, (LengthBits+7)>>3 );
	if( Pos+LengthBits<=Num )
	{
		//for( INT i=0; i<LengthBits; i++,Pos++ )
		//	if( Buffer(Pos>>3) & GShift[Pos&7] )
		//		((BYTE*)Dest)[i>>3] |= GShift[i&7];
		if( LengthBits == 1 )
		{
			if( Buffer(Pos>>3) & GShift[Pos&7] )
				((BYTE*)Dest)[0] |= 0x01;
			Pos++;
		}
		else
		{
			appBitsCpy( (BYTE*)Dest, 0, &Buffer(0), Pos, LengthBits );
			Pos += LengthBits;
		}
	}
	else SetOverflowed();
}
void FBitReader::SerializeInt( DWORD& Value, DWORD ValueMax )
{
	Value=0;
	for( DWORD Mask=1; Value+Mask<ValueMax && Mask; Mask*=2,Pos++ )
	{
		if( Pos>=Num )
		{
			ArIsError = 1;
			break;
		}
		if( Buffer(Pos>>3) & GShift[Pos&7] )
		{
			Value |= Mask;
		}
	}
}
DWORD FBitReader::ReadInt( DWORD Max )
{
	DWORD Value=0;
	SerializeInt( Value, Max );
	return Value;
}
BYTE FBitReader::ReadBit()
{
	BYTE Bit=0;
	SerializeBits( &Bit, 1 );
	return Bit;
}
void FBitReader::Serialize( void* Dest, INT LengthBytes )
{
	SerializeBits( Dest, LengthBytes*8 );
}
BYTE* FBitReader::GetData()
{
	return &Buffer(0);
}
UBOOL FBitReader::AtEnd()
{
	return ArIsError || Pos==Num;
}
void FBitReader::SetOverflowed()
{
	ArIsError = 1;
}
INT FBitReader::GetNumBytes()
{
	return (Num+7)>>3;
}
INT FBitReader::GetNumBits()
{
	return Num;
}
INT FBitReader::GetPosBits()
{
	return Pos;
}

#endif	//#if WITH_UE3_NETWORKING


