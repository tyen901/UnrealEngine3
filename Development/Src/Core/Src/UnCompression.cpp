/*=============================================================================
	UnCompression.cpp: Core compression interfaces.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "CorePrivate.h"

/*-----------------------------------------------------------------------------
	Compression.
-----------------------------------------------------------------------------*/

/** Base compression method to use. Fixed on console but cooker needs to change this depending on target. */
ECompressionFlags GBaseCompressionMethod = COMPRESS_Default;

#include <zlib.h>

/**
 * Thread-safe abstract compression routine. Compresses memory from uncompressed buffer and writes it to compressed
 * buffer. Updates CompressedSize with size of compressed data.
 *
 * @param	CompressedBuffer			Buffer compressed data is going to be written to
 * @param	CompressedSize	[in/out]	Size of CompressedBuffer, at exit will be size of compressed data
 * @param	UncompressedBuffer			Buffer containing uncompressed data
 * @param	UncompressedSize			Size of uncompressed data in bytes
 * @return TRUE if compression succeeds, FALSE if it fails because CompressedBuffer was too small or other reasons
 */
static UBOOL appCompressMemoryZLIB( void* CompressedBuffer, INT& CompressedSize, const void* UncompressedBuffer, INT UncompressedSize )
{
	// Zlib wants to use unsigned long.
	unsigned long ZCompressedSize	= CompressedSize;
	unsigned long ZUncompressedSize	= UncompressedSize;
	// Compress data
	UBOOL bOperationSucceeded = compress( (BYTE*) CompressedBuffer, &ZCompressedSize, (const BYTE*) UncompressedBuffer, ZUncompressedSize ) == Z_OK ? TRUE : FALSE;
	// Propagate compressed size from intermediate variable back into out variable.
	CompressedSize = ZCompressedSize;
	return bOperationSucceeded;
}

/**
 * Thread-safe abstract compression routine. Compresses memory from uncompressed buffer and writes it to compressed
 * buffer. Updates CompressedSize with size of compressed data.
 *
 * @param	UncompressedBuffer			Buffer containing uncompressed data
 * @param	UncompressedSize			Size of uncompressed data in bytes
 * @param	CompressedBuffer			Buffer compressed data is going to be read from
 * @param	CompressedSize				Size of CompressedBuffer data in bytes
 * @return TRUE if compression succeeds, FALSE if it fails because CompressedBuffer was too small or other reasons
 */
UBOOL appUncompressMemoryZLIB( void* UncompressedBuffer, INT UncompressedSize, const void* CompressedBuffer, INT CompressedSize )
{
	// Zlib wants to use unsigned long.
	unsigned long ZCompressedSize	= CompressedSize;
	unsigned long ZUncompressedSize	= UncompressedSize;

	// Uncompress data.
	UBOOL bOperationSucceeded = uncompress( (BYTE*) UncompressedBuffer, &ZUncompressedSize, (const BYTE*) CompressedBuffer, ZCompressedSize ) == Z_OK ? TRUE : FALSE;

	// Sanity check to make sure we uncompressed as much data as we expected to.
	check( UncompressedSize == ZUncompressedSize );
	return bOperationSucceeded;
}


#if WITH_XDK

#if !XBOX
#pragma comment(lib,"XCompress.lib")
#endif
// Undefine WITH_XDK in UnBuild.h if you don't have Xbox 360 XDK access or don't want to install it.
#include <Xcompress.h>

/**
 * Thread-safe abstract compression routine. Compresses memory from uncompressed buffer and writes it to compressed
 * buffer. Updates CompressedSize with size of compressed data.
 *
 * @param	CompressedBuffer			Buffer compressed data is going to be written to
 * @param	CompressedSize	[in/out]	Size of CompressedBuffer, at exit will be size of compressed data
 * @param	UncompressedBuffer			Buffer containing uncompressed data
 * @param	UncompressedSize			Size of uncompressed data in bytes
 * @return TRUE if compression succeeds, FALSE if it fails because CompressedBuffer was too small or other reasons
 */
static UBOOL appCompressMemoryLZX( void* CompressedBuffer, INT& CompressedSize, const void* UncompressedBuffer, INT UncompressedSize )
{
	XMEMCOMPRESSION_CONTEXT CompressionContext = NULL;
	HRESULT hr = E_FAIL;

	// Check the arguments.
	if(UncompressedBuffer == NULL)
	{
		return FALSE;
	}

	// Create a compression context.
	if (FAILED(hr = XMemCreateCompressionContext(XMEMCODEC_LZX, NULL, 0, &CompressionContext)))
	{
		return FALSE;
	}

	// Reduce size by 4 as LZX requires 4 byte padding to avoid reading past the end during decompression. We reduce
	// the in-size so the compressor can fail if the buffer is not big enough to include the padding.
	SIZE_T CompressedSizeOut = CompressedSize - 4;

	// Compress the data from the UncompressedBuffer buffer
	// and copy it to the CompressedBuffer buffer.
	hr = XMemCompress(CompressionContext, CompressedBuffer, &CompressedSizeOut, UncompressedBuffer, UncompressedSize);

	// Increase reported compressed size by 4 to pad as LZX reads past the end of compressed data when decompressing.
	CompressedSize = CompressedSizeOut + 4;

	// Destroy the decompression context.
	XMemDestroyCompressionContext( CompressionContext );

	return SUCCEEDED(hr);
}

/**
 * Thread-safe abstract decompression routine. Decompresses memory from a compressed buffer and writes it to
 * uncompressed buffer.
 *
 * @param	UncompressedBuffer			Buffer containing uncompressed data
 * @param	UncompressedSize			Size of uncompressed data in bytes
 * @param	CompressedBuffer			Buffer compressed data is going to be read from
 * @param	CompressedSize				Size of CompressedBuffer data in bytes
 * @return TRUE if decompression succeeds, FALSE if it fails
 */
UBOOL appUncompressMemoryLZX( void* UncompressedBuffer, INT UncompressedSize, const void* CompressedBuffer, INT CompressedSize )
{
	XMEMDECOMPRESSION_CONTEXT CompressionContext = NULL;
	HRESULT hr = E_FAIL;

	// Check the arguments.
	if(CompressedBuffer == NULL || UncompressedSize == 0)
	{
		return FALSE;
	}

	// Create a decompression context.
	if (FAILED(hr = XMemCreateDecompressionContext(XMEMCODEC_LZX, NULL, 0, &CompressionContext)))
	{
		return FALSE;
	}

	// Compressed size was padded in the compressor so we have an extra 4 bytes of data at the end. The LZX decompressor
	// reads past the end of memory so this is required to avoid crashes.
	CompressedSize -= 4;

	SIZE_T UncompressedSizeOut = UncompressedSize;

	// Decompress the data from the CompressedBuffer buffer and copy it to the UncompressedBuffer buffer.
	hr = XMemDecompress(CompressionContext, UncompressedBuffer, &UncompressedSizeOut, CompressedBuffer, CompressedSize);

	// Destroy the decompression context.
	XMemDestroyDecompressionContext( CompressionContext );

	// Make sure we uncompressed the correct number of bytes if decompression succeeded as XMemDecompress
	// doesn't do a very good job of detecting bad input data.
	return SUCCEEDED(hr) && (UncompressedSize == UncompressedSizeOut);
}
#endif


#if WITH_LZO
#include "lzokay.hpp"

/** Compress a raw LZO1X block and return the required size for a retry. */
static UBOOL appCompressMemoryLZO( ECompressionFlags Flags, void* CompressedBuffer, INT& CompressedSize, const void* UncompressedBuffer, INT UncompressedSize )
{
	if( UncompressedSize < 0 || UncompressedSize > MaxUncompressedSize || CompressedSize < 0 )
	{
		return FALSE;
	}

	lzokay::CompressionMode Mode = lzokay::CompressionMode::Balanced;
	if( Flags & COMPRESS_BiasSpeed )
	{
		Mode = lzokay::CompressionMode::Speed;
	}
	else if( Flags & COMPRESS_BiasMemory )
	{
		Mode = lzokay::CompressionMode::Size;
	}

	// Encode into scratch so an undersized destination is untouched and can be retried.
	const std::size_t ScratchSize = lzokay::compress_worst_size(UncompressedSize);
	BYTE* Scratch = static_cast<BYTE*>(appMalloc(ScratchSize));
	std::size_t Written = 0;
	const lzokay::EResult Result = lzokay::compress(static_cast<const BYTE*>(UncompressedBuffer),
		UncompressedSize, Scratch, ScratchSize, Written, Mode);
	const UBOOL bSucceeded = Result == lzokay::EResult::Success && Written <= static_cast<std::size_t>(CompressedSize);
	if( bSucceeded )
	{
		appMemcpy(CompressedBuffer, Scratch, Written);
	}
	appFree(Scratch);
	if( Result == lzokay::EResult::Success )
	{
		CompressedSize = static_cast<INT>(Written);
	}
	return bSucceeded;
}

/** Decode a complete raw LZO1X block to the length specified by the archive. */
static UBOOL appUncompressMemoryLZO( void* UncompressedBuffer, INT UncompressedSize, const void* CompressedBuffer, INT CompressedSize )
{
	if( UncompressedSize < 0 || CompressedSize < 0 )
	{
		return FALSE;
	}

	BYTE EmptyOutput = 0;
	BYTE* Output = UncompressedSize == 0 ? &EmptyOutput : static_cast<BYTE*>(UncompressedBuffer);
	std::size_t Written = 0;
	const lzokay::EResult Result = lzokay::decompress(static_cast<const BYTE*>(CompressedBuffer),
		CompressedSize, Output, UncompressedSize, Written);
	return Result == lzokay::EResult::Success && Written == static_cast<std::size_t>(UncompressedSize);
}
#endif // WITH_LZO

/** Time spent compressing data in seconds. */
DOUBLE GCompressorTime		= 0;
/** Number of bytes before compression.		*/
QWORD GCompressorSrcBytes	= 0;
/** Nubmer of bytes after compression.		*/
QWORD GCompressorDstBytes	= 0;

/**
 * Thread-safe abstract compression routine. Compresses memory from uncompressed buffer and writes it to compressed
 * buffer. Updates CompressedSize with size of compressed data. Compression controlled by the passed in flags.
 *
 * @param	Flags						Flags to control what method to use and optionally control memory vs speed
 * @param	CompressedBuffer			Buffer compressed data is going to be written to
 * @param	CompressedSize	[in/out]	Size of CompressedBuffer, at exit will be size of compressed data
 * @param	UncompressedBuffer			Buffer containing uncompressed data
 * @param	UncompressedSize			Size of uncompressed data in bytes
 * @return TRUE if compression succeeds, FALSE if it fails because CompressedBuffer was too small or other reasons
 */
UBOOL appCompressMemory( ECompressionFlags Flags, void* CompressedBuffer, INT& CompressedSize, const void* UncompressedBuffer, INT UncompressedSize )
{
	DOUBLE CompressorStartTime = appSeconds();

	// make sure a valid compression scheme was provided
	check(Flags & (COMPRESS_ZLIB | COMPRESS_LZO | COMPRESS_LZX));

	UBOOL bCompressSucceeded = FALSE;

	// Always bias for speed if option is set.
	if( GAlwaysBiasCompressionForSize )
	{
		INT NewFlags = Flags;
		NewFlags &= ~COMPRESS_BiasSpeed;
		NewFlags |= COMPRESS_BiasMemory;
		Flags = (ECompressionFlags) NewFlags;
	}

	switch(Flags & COMPRESSION_FLAGS_TYPE_MASK)
	{
		case COMPRESS_ZLIB:
			bCompressSucceeded = appCompressMemoryZLIB(CompressedBuffer, CompressedSize, UncompressedBuffer, UncompressedSize);
			break;
		case COMPRESS_LZO:
#if WITH_LZO
			bCompressSucceeded = appCompressMemoryLZO(Flags, CompressedBuffer, CompressedSize, UncompressedBuffer, UncompressedSize);
			break;
#endif
		case COMPRESS_LZX:
#if WITH_XDK
			bCompressSucceeded = appCompressMemoryLZX(CompressedBuffer, CompressedSize, UncompressedBuffer, UncompressedSize);
			break;
#endif
		default:
			warnf(TEXT("appCompressMemory - This compression type not supported"));
			bCompressSucceeded =  FALSE;
	}

	// Keep track of compression time and stats.
	GCompressorTime += appSeconds() - CompressorStartTime;
	if( bCompressSucceeded )
	{
		GCompressorSrcBytes += UncompressedSize;
		GCompressorDstBytes += CompressedSize;
	}

	return bCompressSucceeded;
}

/**
 * Thread-safe abstract decompression routine. Uncompresses memory from compressed buffer and writes it to uncompressed
 * buffer. UncompressedSize is expected to be the exact size of the data after decompression.
 *
 * @param	Flags						Flags to control what method to use to decompress
 * @param	UncompressedBuffer			Buffer containing uncompressed data
 * @param	UncompressedSize			Size of uncompressed data in bytes
 * @param	CompressedBuffer			Buffer compressed data is going to be read from
 * @param	CompressedSize				Size of CompressedBuffer data in bytes
 * @param	bIsSourcePadded				Whether the source memory is padded with a full cache line at the end
 * @return TRUE if compression succeeds, FALSE if it fails because CompressedBuffer was too small or other reasons
 */
UBOOL appUncompressMemory( ECompressionFlags Flags, void* UncompressedBuffer, INT UncompressedSize, const void* CompressedBuffer, INT CompressedSize, UBOOL bIsSourcePadded /*= FALSE*/ )
{
	// Keep track of time spent uncompressing memory.
	STAT(DOUBLE UncompressorStartTime = appSeconds();)

	// make sure a valid compression scheme was provided
	check(Flags & (COMPRESS_ZLIB | COMPRESS_LZO | COMPRESS_LZX));

	UBOOL bUncompressSucceeded = FALSE;

	switch(Flags & COMPRESSION_FLAGS_TYPE_MASK)
	{
		case COMPRESS_ZLIB:
#if PS3
			if (Flags & COMPRESS_ForcePPUDecompressZLib)
			{
				bUncompressSucceeded = appUncompressMemoryZLIB(UncompressedBuffer, UncompressedSize, CompressedBuffer, CompressedSize);
			}
			else
			{
				bUncompressSucceeded = appUncompressMemoryZLIBPS3(UncompressedBuffer, UncompressedSize, CompressedBuffer, CompressedSize, bIsSourcePadded);
			}
#else
			bUncompressSucceeded = appUncompressMemoryZLIB(UncompressedBuffer, UncompressedSize, CompressedBuffer, CompressedSize);
#endif
			break;
		case COMPRESS_LZO:
#if WITH_LZO
			bUncompressSucceeded = appUncompressMemoryLZO(UncompressedBuffer, UncompressedSize, CompressedBuffer, CompressedSize);
			break;
#endif
		case COMPRESS_LZX:
#if WITH_XDK
			bUncompressSucceeded = appUncompressMemoryLZX(UncompressedBuffer, UncompressedSize, CompressedBuffer, CompressedSize);
			break;
#endif
		default:
			warnf(TEXT("appUncompressMemory - This compression type not supported"));
			bUncompressSucceeded = FALSE;
	}
	INC_FLOAT_STAT_BY(STAT_UncompressorTime,(FLOAT)(appSeconds()-UncompressorStartTime));

	return bUncompressSucceeded;
}
