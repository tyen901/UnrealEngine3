#pragma once

namespace UE3::RetailTextureCompression
{
inline void StoreTextureMip(UTexture2D& Texture, INT Width, INT Height, const void* Data, INT NumBytes)
{
	FTexture2DMipMap& Mip = *new(Texture.Mips) FTexture2DMipMap;
	Mip.SizeX = Width;
	Mip.SizeY = Height;
	Mip.Data.Lock(LOCK_READ_WRITE);
	appMemcpy(Mip.Data.Realloc(NumBytes), Data, NumBytes);
	Mip.Data.Unlock();
}

inline void EncodeTextureMip(UTexture2D& Texture, const FColor* Pixels, INT Width, INT Height, EPixelFormat Format)
{
	TArray<BYTE> Encoded;
	EncodeDxtMip(Pixels, Width, Height, Format, Encoded);
	const INT BlockSizeX = GPixelFormats[Format].BlockSizeX;
	const INT BlockSizeY = GPixelFormats[Format].BlockSizeY;
	check(Encoded.Num() == CalculateImageBytes(Align(Width, BlockSizeX), Align(Height, BlockSizeY), 0, Format));
	StoreTextureMip(Texture, Max(BlockSizeX, Width), Max(BlockSizeY, Height), Encoded.GetData(), Encoded.Num());
}
}
