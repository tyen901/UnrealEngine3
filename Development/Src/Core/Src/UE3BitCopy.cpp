// Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.

#include "BitCopy/UE3BitCopy.h"
#include <algorithm>

// Optimized arbitrary bit range memory copy routine.
void appBitsCpy( unsigned char* Dest, int DestBit, unsigned char* Src, int SrcBit, int BitCount )
{
	if( BitCount==0 ) return;

	// Special case - always at least one bit to copy,
	// a maximum of 2 bytes to read, 2 to write - only touch bytes that are actually used.
	if( BitCount <= 8 )
	{
		unsigned int DestIndex	   = DestBit/8;
		unsigned int SrcIndex	   = SrcBit /8;
		unsigned int LastDest	   =( DestBit+BitCount-1 )/8;
		unsigned int LastSrc	   =( SrcBit +BitCount-1 )/8;
		unsigned int ShiftSrc     = SrcBit & 7;
		unsigned int ShiftDest    = DestBit & 7;
		unsigned int FirstMask    = 0xFF << ShiftDest;
		unsigned int LastMask     = 0xFE << ((DestBit + BitCount-1) & 7) ; // Pre-shifted left by 1.
		unsigned int Accu;

		if( SrcIndex == LastSrc )
			Accu = (Src[SrcIndex] >> ShiftSrc);
		else
			Accu =( (Src[SrcIndex] >> ShiftSrc) | (Src[LastSrc ] << (8-ShiftSrc)) );

		if( DestIndex == LastDest )
		{
			unsigned int MultiMask = FirstMask & ~LastMask;
			Dest[DestIndex] = ( ( Dest[DestIndex] & ~MultiMask ) | ((Accu << ShiftDest) & MultiMask) );
		}
		else
		{
			Dest[DestIndex] = (unsigned char)( ( Dest[DestIndex] & ~FirstMask ) | (( Accu << ShiftDest) & FirstMask) ) ;
			Dest[LastDest ] = (unsigned char)( ( Dest[LastDest ] & LastMask  )  | (( Accu >> (8-ShiftDest)) & ~LastMask) ) ;
		}

		return;
	}

	// Main copier, uses byte sized shifting. Minimum size is 9 bits, so at least 2 reads and 2 writes.
	unsigned int DestIndex		= DestBit/8;
	unsigned int FirstSrcMask  = 0xFF << ( DestBit & 7);
	unsigned int LastDest		= ( DestBit+BitCount )/8;
	unsigned int LastSrcMask   = 0xFF << ((DestBit + BitCount) & 7);
	unsigned int SrcIndex		= SrcBit/8;
	unsigned int LastSrc		= ( SrcBit+BitCount )/8;
	int   ShiftCount    = (DestBit & 7) - (SrcBit & 7);
	int   DestLoop      = LastDest-DestIndex;
	int   SrcLoop       = LastSrc -SrcIndex;
	unsigned int FullLoop;
	unsigned int BitAccu;

	// Lead-in needs to read 1 or 2 source bytes depending on alignment.
	if( ShiftCount>=0 )
	{
		FullLoop  = std::max(DestLoop, SrcLoop);
		BitAccu   = Src[SrcIndex] << ShiftCount;
		ShiftCount += 8; //prepare for the inner loop.
	}
	else
	{
		ShiftCount +=8; // turn shifts -7..-1 into +1..+7
		FullLoop  = std::max(DestLoop, SrcLoop-1);
		BitAccu   = Src[SrcIndex] << ShiftCount;
		SrcIndex++;
		ShiftCount += 8; // Prepare for inner loop.
		BitAccu = ( ( (unsigned int)Src[SrcIndex] << ShiftCount ) + (BitAccu)) >> 8;
	}

	// Lead-in - first copy.
	Dest[DestIndex] = (unsigned char) (( BitAccu & FirstSrcMask) | ( Dest[DestIndex] &  ~FirstSrcMask ) );
	SrcIndex++;
	DestIndex++;

	// Fast inner loop.
	for(; FullLoop>1; FullLoop--)
	{   // ShiftCount ranges from 8 to 15 - all reads are relevant.
		BitAccu = (( (unsigned int)Src[SrcIndex] << ShiftCount ) + (BitAccu)) >> 8; // Copy in the new, discard the old.
		SrcIndex++;
		Dest[DestIndex] = (unsigned char) BitAccu;  // Copy low 8 bits.
		DestIndex++;
	}

	// Lead-out.
	if( LastSrcMask != 0xFF)
	{
		if ((unsigned int)(SrcBit+BitCount-1)/8 == SrcIndex ) // Last legal byte ?
		{
			BitAccu = ( ( (unsigned int)Src[SrcIndex] << ShiftCount ) + (BitAccu)) >> 8;
		}
		else
		{
			BitAccu = BitAccu >> 8;
		}

		Dest[DestIndex] = (unsigned char)( ( Dest[DestIndex] & LastSrcMask ) | (BitAccu & ~LastSrcMask) );
	}
}
