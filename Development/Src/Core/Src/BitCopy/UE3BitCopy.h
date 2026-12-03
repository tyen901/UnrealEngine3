// Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.

#pragma once

// The buffers must cover the specified bit ranges and the ranges must not overlap.
void appBitsCpy(unsigned char* Dest, int DestBit, unsigned char* Src, int SrcBit, int BitCount);
