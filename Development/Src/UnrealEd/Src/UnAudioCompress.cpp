/*=============================================================================
	UnAudioCompress.h: Unreal audio compression - ogg vorbis
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#if UE3_RETAIL_TD
#include "EnginePrivate.h"
#else
#include "UnrealEd.h"
#endif

#include "EngineSoundClasses.h"
#include "UnConsoleSupportContainer.h"
#include "UnConsoleTools.h"
#include "UnAudioDecompress.h"
#include "../Inc/UnAudioCompress.h"
#include <mmreg.h>

// Vorbis encoded sound is about 15% better quality than XMA - adjust the quality setting to get consistent cross platform sound quality
#define VORBIS_QUALITY_MODIFIER		-15

#define SAMPLES_TO_READ		1024
#define SAMPLE_SIZE			( ( DWORD )sizeof( short ) )

/**
 * Create ogg vorbis compressed data from raw PCM data at a given frequency
 */
bool FPCSoundCooker::Cook( const BYTE* SrcBuffer, FSoundQualityInfo* QualityInfo )
{
#if WITH_OGGVORBIS
	short				ReadBuffer[SAMPLES_TO_READ * SAMPLE_SIZE * 2];

	ogg_stream_state	os;		// take physical pages, weld into a logical stream of packets 
	ogg_page			og;		// one ogg bitstream page.  Vorbis packets are inside
	ogg_packet			op;		// one raw packet of data for decode
	vorbis_info			vi;		// struct that stores all the static vorbis bitstream settings
	vorbis_comment		vc;		// struct that stores all the user comments
	vorbis_dsp_state	vd;		// central working state for the packet->PCM decoder
	vorbis_block		vb;		// local working space for packet->PCM decode
	DWORD				i;
	bool				eos;

	// Create a buffer to store compressed data
	CompressedDataStore.Empty();
	FMemoryWriter* CompressedData = new FMemoryWriter( CompressedDataStore );
	BufferOffset = 0;

	float CompressionQuality = ( float )( QualityInfo->Quality + VORBIS_QUALITY_MODIFIER ) / 100.0f;
	CompressionQuality = Clamp( CompressionQuality, -0.1f, 1.0f );

	vorbis_info_init( &vi );

	if( vorbis_encode_init_vbr( &vi, QualityInfo->NumChannels, QualityInfo->SampleRate, CompressionQuality ) )
	{
		return( false );
	}

	// add a comment
	vorbis_comment_init( &vc );
	vorbis_comment_add_tag( &vc, "ENCODER", "UnrealEngine3" );

	// set up the analysis state and auxiliary encoding storage
	vorbis_analysis_init( &vd, &vi );
	vorbis_block_init( &vd, &vb );

	// set up our packet->stream encoder
	ogg_stream_init( &os, 0 );

	ogg_packet header;
	ogg_packet header_comm;
	ogg_packet header_code;

	vorbis_analysis_headerout( &vd, &vc, &header, &header_comm, &header_code);
	ogg_stream_packetin( &os, &header );
	ogg_stream_packetin( &os, &header_comm );
	ogg_stream_packetin( &os, &header_code );

	// This ensures the actual audio data will start on a new page, as per spec
	while( true )
	{
		int result = ogg_stream_flush( &os, &og );
		if( result == 0 )
		{
			break;
		}

		CompressedData->Serialize( og.header, og.header_len );
		CompressedData->Serialize( og.body, og.body_len );
	}

	eos = false;
	while( !eos )
	{
		// Read samples
		DWORD BytesToRead = Min( SAMPLES_TO_READ * QualityInfo->NumChannels * SAMPLE_SIZE, QualityInfo->SampleDataSize - BufferOffset );
		appMemcpy( ReadBuffer, SrcBuffer + BufferOffset, BytesToRead );
		BufferOffset += BytesToRead;

		if( BytesToRead == 0)
		{
			// end of file
			vorbis_analysis_wrote( &vd, 0 );
		}
		else
		{
			// expose the buffer to submit data
			float **buffer = vorbis_analysis_buffer( &vd, SAMPLES_TO_READ );

			if( QualityInfo->NumChannels == 1 )
			{
				for( i = 0; i < BytesToRead / SAMPLE_SIZE; i++ )
				{
					buffer[0][i] = ( ReadBuffer[i] ) / 32768.0f;
				}
			}
			else
			{
				for( i = 0; i < BytesToRead / ( SAMPLE_SIZE * 2 ); i++ )
				{
					buffer[0][i] = ( ReadBuffer[i * 2] ) / 32768.0f;
					buffer[1][i] = ( ReadBuffer[i * 2 + 1] ) / 32768.0f;
				}
			}

			// tell the library how many samples we actually submitted
			vorbis_analysis_wrote( &vd, i );
		}

		// vorbis does some data preanalysis, then divvies up blocks for more involved (potentially parallel) processing.
		while( vorbis_analysis_blockout( &vd, &vb ) == 1 )
		{
			// analysis, assume we want to use bitrate management
			vorbis_analysis( &vb, NULL );
			vorbis_bitrate_addblock( &vb );

			while( vorbis_bitrate_flushpacket( &vd, &op ) )
			{
				// weld the packet into the bitstream
				ogg_stream_packetin( &os, &op );

				// write out pages (if any)
				while( !eos )
				{
					int result = ogg_stream_pageout( &os, &og );
					if( result == 0 )
					{
						break;
					}
					CompressedData->Serialize( og.header, og.header_len );
					CompressedData->Serialize( og.body, og.body_len );

					// this could be set above, but for illustrative purposes, I do	it here (to show that vorbis does know where the stream ends)
					if( ogg_page_eos( &og ) )
					{
						eos = true;
					}
				}
			}
		}
	}

	// clean up and exit.  vorbis_info_clear() must be called last
	ogg_stream_clear( &os );
	vorbis_block_clear( &vb );
	vorbis_dsp_clear( &vd );
	vorbis_comment_clear( &vc );
	vorbis_info_clear( &vi );

	// ogg_page and ogg_packet structs always point to storage in libvorbis.  They're never freed or manipulated directly
	return( true );
#else
	return false;
#endif		// WITH_OGGVOBVIS
}

/**
 * Cooks upto 8 mono files into a multistream file (eg. 5.1). The front left channel is required, the rest are optional.
 *
 * @param	SrcBuffers		Pointers to source buffers
 * @param	SrcBufferSize	Size in bytes of source buffer
 * @param	WaveFormat		Pointer to platform specific wave format description
 * @param	Compression		Quality value ranging from 1 [poor] to 100 [very good]
 *
 * @return	true if succeeded, false otherwise
 */
bool FPCSoundCooker::CookSurround( const BYTE* SrcBuffers[8], FSoundQualityInfo* QualityInfo )
{
#if WITH_OGGVORBIS

	ogg_stream_state	os;		// take physical pages, weld into a logical stream of packets 
	ogg_page			og;		// one ogg bitstream page.  Vorbis packets are inside
	ogg_packet			op;		// one raw packet of data for decode
	vorbis_info			vi;		// struct that stores all the static vorbis bitstream settings
	vorbis_comment		vc;		// struct that stores all the user comments
	vorbis_dsp_state	vd;		// central working state for the packet->PCM decoder
	vorbis_block		vb;		// local working space for packet->PCM decode
	DWORD				i;
	bool				eos;
	int					j;
	int					ChannelCount;

	// Create a buffer to store compressed data
	CompressedDataStore.Empty();
	FMemoryWriter* CompressedData = new FMemoryWriter( CompressedDataStore );
	BufferOffset = 0;

	// Extract the relevant info for compression
	float CompressionQuality = ( float )( QualityInfo->Quality + VORBIS_QUALITY_MODIFIER ) / 100.0f;
	CompressionQuality = Clamp( CompressionQuality, 0.0f, 1.0f );

	// Count up the number of active channels
	ChannelCount = 0;
	for( i = 0; i < 8; i++ )
	{
		if( SrcBuffers[i] )
		{
			ChannelCount++;
		}
	}

	vorbis_info_init( &vi );

	if( vorbis_encode_init_vbr( &vi, ChannelCount, QualityInfo->SampleRate, CompressionQuality ) )
	{
		return( false );
	}

	// add a comment
	vorbis_comment_init( &vc );
	vorbis_comment_add_tag( &vc, "ENCODER", "UnrealEngine3" );

	// set up the analysis state and auxiliary encoding storage
	vorbis_analysis_init( &vd, &vi );
	vorbis_block_init( &vd, &vb );

	// set up our packet->stream encoder
	ogg_stream_init( &os, 0 );

	ogg_packet header;
	ogg_packet header_comm;
	ogg_packet header_code;

	vorbis_analysis_headerout( &vd, &vc, &header, &header_comm, &header_code);
	ogg_stream_packetin( &os, &header );
	ogg_stream_packetin( &os, &header_comm );
	ogg_stream_packetin( &os, &header_code );

	// This ensures the actual audio data will start on a new page, as per spec
	while( true )
	{
		int result = ogg_stream_flush( &os, &og );
		if( result == 0 )
		{
			break;
		}

		CompressedData->Serialize( og.header, og.header_len );
		CompressedData->Serialize( og.body, og.body_len );
	}

	eos = false;
	while( !eos )
	{
		// Read samples
		DWORD BytesToRead = Min( SAMPLES_TO_READ * SAMPLE_SIZE, QualityInfo->SampleDataSize - BufferOffset );
		if( BytesToRead == 0)
		{
			// end of file
			vorbis_analysis_wrote( &vd, 0 );
		}
		else
		{
			// expose the buffer to submit data
			float **buffer = vorbis_analysis_buffer( &vd, SAMPLES_TO_READ );

			ChannelCount = 0;
			for( j = 0; j < 8; j++ )
			{
				if( SrcBuffers[j] )
				{
					short* ReadBuffer = ( short* )( SrcBuffers[j] + BufferOffset );
					for( i = 0; i < BytesToRead / SAMPLE_SIZE; i++ )
					{
						buffer[ChannelCount][i] = ( ReadBuffer[i] ) / 32768.0f;
					}

					ChannelCount++;
				}
			}

			// tell the library how many samples we actually submitted
			vorbis_analysis_wrote( &vd, i );
		}
		BufferOffset += BytesToRead;

		// vorbis does some data preanalysis, then divvies up blocks for more involved (potentially parallel) processing.
		while( vorbis_analysis_blockout( &vd, &vb ) == 1 )
		{
			// analysis, assume we want to use bitrate management
			vorbis_analysis( &vb, NULL );
			vorbis_bitrate_addblock( &vb );

			while( vorbis_bitrate_flushpacket( &vd, &op ) )
			{
				// weld the packet into the bitstream
				ogg_stream_packetin( &os, &op );

				// write out pages (if any)
				while( !eos )
				{
					int result = ogg_stream_pageout( &os, &og );
					if( result == 0 )
					{
						break;
					}
					CompressedData->Serialize( og.header, og.header_len );
					CompressedData->Serialize( og.body, og.body_len );

					// this could be set above, but for illustrative purposes, I do	it here (to show that vorbis does know where the stream ends)
					if( ogg_page_eos( &og ) )
					{
						eos = true;
					}
				}
			}
		}
	}

	// clean up and exit.  vorbis_info_clear() must be called last
	ogg_stream_clear( &os );
	vorbis_block_clear( &vb );
	vorbis_dsp_clear( &vd );
	vorbis_comment_clear( &vc );
	vorbis_info_clear( &vi );

	// ogg_page and ogg_packet structs always point to storage in libvorbis.  They're never freed or manipulated directly
	return( true );

#else
	return false;
#endif		// WITH_OGGVORBIS
}

/**
 * Return the number of bytes created by the previous vorbis encoding
 */
UINT FPCSoundCooker::GetCookedDataSize( void )
{
	check( CompressedDataStore.Num() );
	return( ( UINT )CompressedDataStore.Num() );
}

/**
 * Return the encoded vorbis data
 */
void FPCSoundCooker::GetCookedData( BYTE* CookedData )
{
	FMemoryReader Data( CompressedDataStore );
	Data.Serialize( CookedData, Data.TotalSize() );

	CompressedDataStore.Empty();
}

/** 
 * Decompresses the platform dependent format to raw PCM. Used for quality previewing.
 *
 * @param	UncompressedData		PCM data
 * @param	UncompressedDataSize	Size of PCM data
 * @param	CompressedData			ogg vorbis data
 * @param	CompressedDataSize		Size of ogg vorbis data
 */
INT FPCSoundCooker::Recompress( const BYTE* SrcBuffer, BYTE* DestBuffer, FSoundQualityInfo* QualityInfo )
{
	FVorbisAudioInfo	OggInfo;
	INT					CompressedSize = -1;

	// Cannot quality preview multichannel sounds
	if( QualityInfo->NumChannels > 2 )
	{
		return( -1 );
	}

	if( !Cook( SrcBuffer, QualityInfo ) )
	{
		return( -1 );
	}

	CompressedSize = ( INT )CompressedDataStore.Num();

	// Parse the ogg vorbis header for the relevant information
	if( !OggInfo.ReadCompressedInfo( CompressedDataStore.GetTypedData(), CompressedSize, QualityInfo ) )
	{
		return( -1 );
	}

	// Decompress all the sample data
	OggInfo.ExpandFile( DestBuffer, QualityInfo );

	CompressedDataStore.Empty();
	return( CompressedSize );
}

/**
 * Singleton to return the cooking class for PC sounds
 */
FPCSoundCooker* GetPCSoundCooker( void )
{
	static FPCSoundCooker* SoundCooker = NULL;
	if( !SoundCooker )
	{
		SoundCooker = new FPCSoundCooker();
	}

	return( SoundCooker );
}

// end

/*-----------------------------------------------------------------------------
	Cooking helpers.
-----------------------------------------------------------------------------*/

/*
 * Create a struct to pass to tools from the parsed wave data
 */
void CreateWaveFormat( FWaveModInfo& WaveInfo, WAVEFORMATEXTENSIBLE& WaveFormat )
{
	appMemzero( &WaveFormat, sizeof( WAVEFORMATEXTENSIBLE ) );

	WaveFormat.Format.nAvgBytesPerSec = *WaveInfo.pAvgBytesPerSec;
	WaveFormat.Format.nBlockAlign = *WaveInfo.pBlockAlign;
	WaveFormat.Format.nChannels = *WaveInfo.pChannels;
	WaveFormat.Format.nSamplesPerSec = *WaveInfo.pSamplesPerSec;
	WaveFormat.Format.wBitsPerSample = *WaveInfo.pBitsPerSample;
	WaveFormat.Format.wFormatTag = WAVE_FORMAT_PCM;
}

/**
 * Read a wave file header from bulkdata
 */
UBOOL ReadWaveHeader( FWaveModInfo& WaveInfo, BYTE* RawWaveData, INT Size, INT Offset )
{
	if( Size == 0 )
	{
		return( FALSE );
	}

	// Parse wave info.
	if( !WaveInfo.ReadWaveInfo( RawWaveData + Offset, Size ) )
	{
		return( FALSE );
	}

	// Validate the info
	if( ( *WaveInfo.pChannels != 1 && *WaveInfo.pChannels != 2 ) || *WaveInfo.pBitsPerSample != 16 )
	{
		return( FALSE );
	}

	return( TRUE );
}

/**
 * Cook a simple mono or stereo wave
 */
void CookSimpleWave( USoundNodeWave* SoundNodeWave, FConsoleSoundCooker* SoundCooker, FByteBulkData& DestinationData )
{
	WAVEFORMATEXTENSIBLE	WaveFormat = { 0 };						

	// did we lock existing bulk data?
	UBOOL bWasRawDataLocked = FALSE;

#if UE3_RETAIL_TD
	TArray<BYTE> DecodedSamples;
#else
	// did we allocate some memory for PCM data?
	UBOOL bWasRawDataAlloced = FALSE;

#endif

	// do we have good wave data and WaveInfo?
	UBOOL bHasGoodWaveData = FALSE;

	// sound params
	void* SampleDataStart = NULL;
	INT SampleDataSize = 0;

	// check if there is any raw sound data
	if( SoundNodeWave->RawData.GetBulkDataSize() > 0 )
	{
		// Lock raw wave data.
		BYTE* RawWaveData = ( BYTE * )SoundNodeWave->RawData.Lock( LOCK_READ_ONLY );
		INT RawDataSize = SoundNodeWave->RawData.GetBulkDataSize();

		// mark that we locked the data
		bWasRawDataLocked = TRUE;

		FWaveModInfo WaveInfo;
	
		// parse the wave data
		if( !ReadWaveHeader( WaveInfo, RawWaveData, RawDataSize, 0 ) )
		{
			warnf( TEXT( "Only mono or stereo 16 bit waves allowed: %s (%d bytes)" ), *SoundNodeWave->GetFullName(), RawDataSize );
		}
		else
		{
			// Create wave format structure for encoder. Set up like a regular WAVEFORMATEX.
			CreateWaveFormat( WaveInfo, WaveFormat );

			// copy out some values
			SampleDataStart = WaveInfo.SampleDataStart;
			SampleDataSize = WaveInfo.SampleDataSize;

			// mark that we succeeded
			bHasGoodWaveData = TRUE;
		}
	}
	
	// if the raw data didn't exist, try to uncompress the PC compressed data
	// @todo ship: Duplicate this for surround sound!
	if( !bHasGoodWaveData )
	{
		if( SoundNodeWave->CompressedPCData.GetBulkDataSize() > 0 )
		{
			SoundNodeWave->RemoveAudioResource();
			SoundNodeWave->InitAudioResource( SoundNodeWave->CompressedPCData );

#if UE3_RETAIL_TD
			FVorbisAudioInfo Decoder;
			FSoundQualityInfo SourceInfo = {};
			if (Decoder.ReadCompressedInfo(SoundNodeWave->ResourceData, SoundNodeWave->ResourceSize, &SourceInfo))
			{
				DecodedSamples.Add(SourceInfo.SampleDataSize);
				Decoder.ExpandFile(DecodedSamples.GetData(), &SourceInfo);
				SampleDataSize = SourceInfo.SampleDataSize;
				SampleDataStart = DecodedSamples.GetData();
				WaveFormat.Format.nChannels = SourceInfo.NumChannels;
				WaveFormat.Format.nSamplesPerSec = SourceInfo.SampleRate;
				bHasGoodWaveData = TRUE;
			}
#else
			// should not have had a valid pointer at this point
			check( !SoundNodeWave->VorbisDecompressor );
			// Create a worker to decompress the vorbis data
			FAsyncVorbisDecompress TempDecompress( SoundNodeWave );
			TempDecompress.StartSynchronousTask();

			// Mark that the data needs to be freed
			bWasRawDataAlloced = TRUE;

			// use the PCM Data as the sample data to compress
			SampleDataSize = SoundNodeWave->GetSampleDataSize();
			SampleDataStart = SoundNodeWave->RawPCMData;

			// fill out wave info
			WaveFormat.Format.nAvgBytesPerSec = SoundNodeWave->NumChannels * SoundNodeWave->SampleRate * sizeof( SWORD );
			WaveFormat.Format.nBlockAlign = SoundNodeWave->NumChannels * sizeof( SWORD );
			WaveFormat.Format.nChannels = SoundNodeWave->NumChannels;
			WaveFormat.Format.nSamplesPerSec = SoundNodeWave->SampleRate;
			WaveFormat.Format.wBitsPerSample = 16;
			WaveFormat.Format.wFormatTag = WAVE_FORMAT_PCM;

			// mark that we succeeded
			bHasGoodWaveData = TRUE;
#endif
		}
	}

	// Compress the audio if we have good data
	if( !bHasGoodWaveData )
	{
		warnf( TEXT( "Can't cook %s because there is no source compressed or uncompressed PC sound data" ), *SoundNodeWave->GetFullName() );
	}
	else
	{
		FSoundQualityInfo QualityInfo = { 0 };

		QualityInfo.Quality = SoundNodeWave->CompressionQuality;
		QualityInfo.NumChannels = WaveFormat.Format.nChannels;
		QualityInfo.SampleRate = WaveFormat.Format.nSamplesPerSec;
		QualityInfo.SampleDataSize = SampleDataSize;
#if !UE3_RETAIL_TD
		QualityInfo.bForceRealTimeDecompression = SoundNodeWave->bForceRealTimeDecompression;
		QualityInfo.bLoopingSound = SoundNodeWave->bLoopingSound;
#endif
		appStrcpy( QualityInfo.Name, 128, *SoundNodeWave->GetFullName() );

		// Cook the data.
		if( SoundCooker->Cook( ( const BYTE* )SampleDataStart, &QualityInfo ) == TRUE ) 
		{
			// Make place for cooked data.
			DestinationData.Lock( LOCK_READ_WRITE );
			BYTE* RawCompressedData = ( BYTE* )DestinationData.Realloc( SoundCooker->GetCookedDataSize() );

			// Retrieve cooked data.
			SoundCooker->GetCookedData( RawCompressedData );
			DestinationData.Unlock();

			SoundNodeWave->SampleRate = WaveFormat.Format.nSamplesPerSec;
			SoundNodeWave->NumChannels = WaveFormat.Format.nChannels;
			SoundNodeWave->GetSampleDataSize() = SampleDataSize;
			SoundNodeWave->Duration = ( FLOAT )SoundNodeWave->GetSampleDataSize() / ( SoundNodeWave->SampleRate * sizeof( SWORD ) * SoundNodeWave->NumChannels );
		}
		else
		{
			FString ErrorMessages = SoundCooker->GetCookErrorMessages();
			if( ErrorMessages.Len() > 0 )
			{
				warnf( NAME_Warning, TEXT( "Cooking simple sound failed: %s\nReason: %s\n" ),
					*SoundNodeWave->GetPathName(), *ErrorMessages );
			}
			else
			{
				warnf( NAME_Warning, TEXT( "Cooking simple sound failed (unknown reason): %s\n" ),
					*SoundNodeWave->GetPathName() );
			}

			// Empty data and set invalid format token.
			DestinationData.RemoveBulkData();
		}
	}

	// handle freeing/unlocking temp buffers
	if( bWasRawDataLocked )
	{
		// Unlock source as we no longer need the data
		SoundNodeWave->RawData.Unlock();
	}

#if !UE3_RETAIL_TD
	if( bWasRawDataAlloced )
	{
		// free the allocated memory
		appFree( SoundNodeWave->RawPCMData );
	}
#endif
}

/**
 * Cook a multistream (normally 5.1) wave
 */
void CookSurroundWave( USoundNodeWave* SoundNodeWave, FConsoleSoundCooker* SoundCooker, FByteBulkData& DestinationData )
{
	INT						i, ChannelCount;
	DWORD					SampleDataSize;
	FWaveModInfo			WaveInfo;
	WAVEFORMATEXTENSIBLE	WaveFormat;						
	short*					SourceBuffers[SPEAKER_Count] = { NULL };

	BYTE* RawWaveData = ( BYTE * )SoundNodeWave->RawData.Lock( LOCK_READ_ONLY );

	// Front left channel is the master
	ChannelCount = 1;
	if( ReadWaveHeader( WaveInfo, RawWaveData, SoundNodeWave->ChannelSizes( SPEAKER_FrontLeft ), SoundNodeWave->ChannelOffsets( SPEAKER_FrontLeft ) ) )
	{
		SampleDataSize = WaveInfo.SampleDataSize;
		SourceBuffers[SPEAKER_FrontLeft] = ( short* )WaveInfo.SampleDataStart;

		// Create wave format structure for encoder. Set up like a regular WAVEFORMATEX.
		CreateWaveFormat( WaveInfo, WaveFormat );

		// Extract all the info for the other channels (may be blank)
		for( i = 1; i < SPEAKER_Count; i++ )
		{
			if( ReadWaveHeader( WaveInfo, RawWaveData, SoundNodeWave->ChannelSizes( i ), SoundNodeWave->ChannelOffsets( i ) ) )
			{
				// Only mono files allowed
				if( *WaveInfo.pChannels == 1 )
				{
					SourceBuffers[i] = ( short * )WaveInfo.SampleDataStart;
					ChannelCount++;

					// Truncating to the shortest sound
					if( WaveInfo.SampleDataSize < SampleDataSize )
					{
						SampleDataSize = WaveInfo.SampleDataSize;
					}
				}
			}
		}
	
		// Only allow the formats that can be played back through
		if( ChannelCount == 4 || ChannelCount == 6 || ChannelCount == 7 || ChannelCount == 8 )
		{
			debugf( TEXT( "Cooking %d channels for: %s" ), ChannelCount, *SoundNodeWave->GetFullName() );

			FSoundQualityInfo QualityInfo = { 0 };

			QualityInfo.Quality = SoundNodeWave->CompressionQuality;
			QualityInfo.NumChannels = WaveFormat.Format.nChannels;
			QualityInfo.SampleRate = WaveFormat.Format.nSamplesPerSec;
			QualityInfo.SampleDataSize = SampleDataSize;
#if !UE3_RETAIL_TD
			QualityInfo.bForceRealTimeDecompression = SoundNodeWave->bForceRealTimeDecompression;
			QualityInfo.bLoopingSound = SoundNodeWave->bLoopingSound;
#endif
			appStrcpy( QualityInfo.Name, 128, *SoundNodeWave->GetFullName() );

			if( SoundCooker->CookSurround( ( const BYTE** )SourceBuffers, &QualityInfo ) == TRUE ) 
			{
				// Make place for cooked data.
				DestinationData.Lock( LOCK_READ_WRITE );
				BYTE* RawCompressedData = ( BYTE * )DestinationData.Realloc( SoundCooker->GetCookedDataSize() );

				// Retrieve cooked data.
				SoundCooker->GetCookedData( RawCompressedData );
				DestinationData.Unlock();

				SoundNodeWave->SampleRate = *WaveInfo.pSamplesPerSec;
				SoundNodeWave->NumChannels = ChannelCount;
				SoundNodeWave->GetSampleDataSize() = SampleDataSize * ChannelCount;
				SoundNodeWave->Duration = ( FLOAT )SampleDataSize / ( SoundNodeWave->SampleRate * sizeof( SWORD ) );
			}
			else
			{
				FString ErrorMessages = SoundCooker->GetCookErrorMessages();
				if( ErrorMessages.Len() > 0 )
				{
					warnf( NAME_Warning, TEXT( "Cooking surround sound failed: %s\nReason: %s\n" ),
						*SoundNodeWave->GetPathName(), *ErrorMessages );
				}
				else
				{
					warnf( NAME_Warning, TEXT( "Cooking surround sound failed (unknown reason): %s\n" ),
						*SoundNodeWave->GetPathName() );
				}

				// Empty data and set invalid format token.
				DestinationData.RemoveBulkData();
			}
		}
		else
		{
			warnf( NAME_Warning, TEXT( "No format available for a %d channel surround sound: %s" ), ChannelCount, *SoundNodeWave->GetFullName() );
		}
	}
	else
	{
		warnf( NAME_Warning, TEXT( "Cooking surround sound failed: %s" ), *SoundNodeWave->GetPathName() );
	}

	SoundNodeWave->RawData.Unlock();
}

/**
 * Cooks SoundNodeWave to a specific platform
 *
 * @param	SoundNodeWave			Wave file to cook
 * @param	SoundCooker				Platform specific cooker object to cook with
 * @param	DestinationData			Destination bulk data
 */
UBOOL CookSoundNodeWave( USoundNodeWave* SoundNodeWave, FConsoleSoundCooker* SoundCooker, FByteBulkData& DestinationData )
{
	check( SoundCooker );

	if( DestinationData.GetBulkDataSize() > 0 && SoundNodeWave->NumChannels > 0 )
	{
		// Already cooked for this platform
		return( FALSE );
	}

	// Compress the sound using the platform specific cooker compression (if not already compressed)
#if UE3_RETAIL_TD
	if (SoundNodeWave->ChannelSizes.Num() == 0)
	{
		CookSimpleWave(SoundNodeWave, SoundCooker, DestinationData);
	}
	else if (SoundNodeWave->ChannelSizes.Num() > 0)
	{
		CookSurroundWave(SoundNodeWave, SoundCooker, DestinationData);
	}
#else

	if( SoundNodeWave->ChannelSizes.Num() == 0 )
	{
		check( SoundNodeWave->ChannelOffsets.Num() == 0 );
		check( SoundNodeWave->ChannelSizes.Num() == 0 );
		CookSimpleWave( SoundNodeWave, SoundCooker, DestinationData );
	}
	else if( SoundNodeWave->ChannelSizes.Num() > 0 )
	{
		check( SoundNodeWave->ChannelOffsets.Num() == SPEAKER_Count );
		check( SoundNodeWave->ChannelSizes.Num() == SPEAKER_Count );
		CookSurroundWave( SoundNodeWave, SoundCooker, DestinationData );
	}

#endif
	return( TRUE );
}

/**
 * Cooks SoundNodeWave to all available platforms
 *
 * @param	SoundNodeWave			Wave file to cook
 * @param	Platform				Platform to cook for - PLATFORM_Unknown for all
 */
UBOOL CookSoundNodeWave( USoundNodeWave* SoundNodeWave, UE3::EPlatformType Platform )
{
	UBOOL bDirty = FALSE;

	if( Platform == UE3::PLATFORM_Unknown || Platform == UE3::PLATFORM_Xbox360 )
	{
		FConsoleSupport* XenonSupport = FConsoleSupportContainer::GetConsoleSupportContainer()->GetConsoleSupport( CONSOLESUPPORT_NAME_360 );
		if( XenonSupport )
		{
			bDirty |= CookSoundNodeWave( SoundNodeWave, XenonSupport->GetGlobalSoundCooker(), SoundNodeWave->CompressedXbox360Data );
		}
	}

	if( Platform == UE3::PLATFORM_Unknown || Platform == UE3::PLATFORM_PS3 )
	{
		FConsoleSupport* PS3Support = FConsoleSupportContainer::GetConsoleSupportContainer()->GetConsoleSupport( CONSOLESUPPORT_NAME_PS3 );
		if( PS3Support )
		{
			bDirty |= CookSoundNodeWave( SoundNodeWave, PS3Support->GetGlobalSoundCooker(), SoundNodeWave->CompressedPS3Data );
		}
	}

#if !UE3_RETAIL_TD
	if( Platform == UE3::PLATFORM_Unknown || Platform == UE3::PLATFORM_WiiU )
	{
		FConsoleSupport* WiiUSupport = FConsoleSupportContainer::GetConsoleSupportContainer()->GetConsoleSupport( CONSOLESUPPORT_NAME_WIIU );
		if( WiiUSupport )
		{
			bDirty |= CookSoundNodeWave( SoundNodeWave, WiiUSupport->GetGlobalSoundCooker(), SoundNodeWave->CompressedWiiUData );
		}
	}

	if( Platform == UE3::PLATFORM_Unknown || Platform == UE3::PLATFORM_IPhone )
	{
		FConsoleSupport* IPhoneSupport = FConsoleSupportContainer::GetConsoleSupportContainer()->GetConsoleSupport( CONSOLESUPPORT_NAME_IPHONE );
		if( IPhoneSupport )
		{
			bDirty |= CookSoundNodeWave( SoundNodeWave, IPhoneSupport->GetGlobalSoundCooker(), SoundNodeWave->CompressedIPhoneData );
		}
	}

	if( Platform == UE3::PLATFORM_Unknown || Platform == UE3::PLATFORM_Flash )
	{
		FConsoleSupport* FlashSupport = FConsoleSupportContainer::GetConsoleSupportContainer()->GetConsoleSupport( CONSOLESUPPORT_NAME_FLASH );
		if( FlashSupport )
		{
			bDirty |= CookSoundNodeWave( SoundNodeWave, FlashSupport->GetGlobalSoundCooker(), SoundNodeWave->CompressedFlashData );
		}
	}

#endif

	//Platform == UE3::PLATFORM_WindowsServer intentionally skipped
#if UE3_RETAIL_TD
	if( Platform == UE3::PLATFORM_Unknown || Platform == UE3::PLATFORM_Windows )
#else
	if( Platform == UE3::PLATFORM_Unknown || Platform == UE3::PLATFORM_Windows || Platform == UE3::PLATFORM_WindowsConsole || Platform == UE3::PLATFORM_MacOSX )
#endif
	{
		bDirty |= CookSoundNodeWave( SoundNodeWave, GetPCSoundCooker(), SoundNodeWave->CompressedPCData );
	}

	return( bDirty );
}

#if !UE3_RETAIL_TD
/**
 * Compresses SoundNodeWave for all available platforms, and then decompresses to PCM 
 *
 * @param	SoundNodeWave			Wave file to compress
 * @param	PreviewInfo				Compressed stats and decompressed data
 */
void SoundNodeWaveQualityPreview( USoundNodeWave* SoundNode, FPreviewInfo* PreviewInfo )
{
	FWaveModInfo WaveInfo;
	FSoundQualityInfo QualityInfo = { 0 };

	// Extract the info from the wave header
	if( !ReadWaveHeader( WaveInfo, ( BYTE* )SoundNode->ResourceData, SoundNode->ResourceSize, 0 ) )
	{
		return;
	}

	SoundNode->NumChannels = *WaveInfo.pChannels;
	SoundNode->GetSampleDataSize() = WaveInfo.SampleDataSize;

	// Extract the stats
	PreviewInfo->OriginalSize = SoundNode->ResourceSize;
	PreviewInfo->OggVorbisSize = 0;
	PreviewInfo->PS3Size = 0;
	PreviewInfo->XMASize = 0;

	QualityInfo.Quality = PreviewInfo->QualitySetting;
	QualityInfo.NumChannels = *WaveInfo.pChannels;
	QualityInfo.SampleRate = SoundNode->SampleRate;
	QualityInfo.SampleDataSize = WaveInfo.SampleDataSize;
	QualityInfo.bForceRealTimeDecompression = SoundNode->bForceRealTimeDecompression;
	QualityInfo.bLoopingSound = SoundNode->bLoopingSound;
	appStrcpy( QualityInfo.Name, 128, *SoundNode->GetFullName() );

	// PCM -> Vorbis -> PCM 
	PreviewInfo->DecompressedOggVorbis = ( BYTE* )appMalloc( QualityInfo.SampleDataSize );
	PreviewInfo->OggVorbisSize = GetPCSoundCooker()->Recompress( WaveInfo.SampleDataStart, PreviewInfo->DecompressedOggVorbis, &QualityInfo );
	if( PreviewInfo->OggVorbisSize < 0 )
	{
		debugfSuppressed( NAME_DevAudio, TEXT( "PC decompression failed" ) );
		appFree( PreviewInfo->DecompressedOggVorbis );
		PreviewInfo->DecompressedOggVorbis = NULL;
		PreviewInfo->OggVorbisSize = 0;
	}
	
	FConsoleSupport* XenonSupport = FConsoleSupportContainer::GetConsoleSupportContainer()->GetConsoleSupport( CONSOLESUPPORT_NAME_360 );
	if( XenonSupport )
	{
		// PCM -> XMA -> PCM 
		PreviewInfo->DecompressedXMA = ( BYTE* )appMalloc( QualityInfo.SampleDataSize );
		PreviewInfo->XMASize = XenonSupport->GetGlobalSoundCooker()->Recompress( WaveInfo.SampleDataStart, PreviewInfo->DecompressedXMA, &QualityInfo );
		if( PreviewInfo->XMASize < 0 )
		{
			debugfSuppressed( NAME_DevAudio, TEXT( "Xenon decompression failed" ) );
			appFree( PreviewInfo->DecompressedXMA );
			PreviewInfo->DecompressedXMA = NULL;
			PreviewInfo->XMASize = 0;
		}
	}

	FConsoleSupport* PS3Support = FConsoleSupportContainer::GetConsoleSupportContainer()->GetConsoleSupport( CONSOLESUPPORT_NAME_PS3 );
	if( PS3Support )
	{
		// PCM -> PS3 -> PCM 
		PreviewInfo->DecompressedPS3 = ( BYTE* )appMalloc( QualityInfo.SampleDataSize );
		PreviewInfo->PS3Size = PS3Support->GetGlobalSoundCooker()->Recompress( WaveInfo.SampleDataStart, PreviewInfo->DecompressedPS3, &QualityInfo );
		if( PreviewInfo->PS3Size < 0 )
		{
			debugfSuppressed( NAME_DevAudio, TEXT( "PS3 decompression failed" ) );
			appFree( PreviewInfo->DecompressedPS3 );
			PreviewInfo->DecompressedPS3 = NULL;
			PreviewInfo->PS3Size = 0;
		}
	}
}

#endif

#if WITH_EDITOR
/** 
 * Makes sure ogg vorbis data is available for this sound node by converting on demand
 */
UBOOL USoundNodeWave::ValidateData( void )
{
	return( CookSoundNodeWave( this, GetPCSoundCooker(), CompressedPCData ) );
}

/** 
 * Makes sure ogg vorbis data is available for all sound nodes in this cue by converting on demand
 */
UBOOL USoundCue::ValidateData( void )
{
	TArray<USoundNodeWave*> Waves;
	RecursiveFindNode<USoundNodeWave>( FirstNode, Waves );

	UBOOL Converted = FALSE;
	for( INT WaveIndex = 0; WaveIndex < Waves.Num(); ++WaveIndex )
	{
		USoundNodeWave* Sound = Waves( WaveIndex );
		if( !Sound->bUseTTS )
		{
			Converted |= Sound->ValidateData();
		}
	}

	return( Converted );
}
#endif

#if UE3_RETAIL_TD
namespace UE3::RetailEditor
{
namespace
{
class FInlineWaveBulk
{
public:
	explicit FInlineWaveBulk(FByteBulkData& InBulk) : Bulk(InBulk), Bytes(NULL), Locked(FALSE)
	{
		if (Bulk.GetBulkDataSize() > 0 && Bulk.IsAvailableForUse() && !Bulk.IsStoredInSeparateFile() &&
			(!(Bulk.GetBulkDataFlags() & BULKDATA_StoreOnlyPayload) || Bulk.IsBulkDataLoaded()))
		{
			Bytes = static_cast<BYTE*>(Bulk.Lock(LOCK_READ_ONLY));
			Locked = TRUE;
		}
	}

	~FInlineWaveBulk()
	{
		if (Locked)
			Bulk.Unlock();
	}

	FByteBulkData& Bulk;
	BYTE* Bytes;
	UBOOL Locked;
};

void SetWaveBulk(FByteBulkData& Dest, const BYTE* Bytes, INT Size)
{
	Dest.RemoveBulkData();
	Dest.ClearBulkDataFlags(Dest.GetBulkDataFlags());
	if (Size > 0)
	{
		Dest.Lock(LOCK_READ_WRITE);
		appMemcpy(Dest.Realloc(Size), Bytes, Size);
		Dest.Unlock();
	}
}

UBOOL ReadInlineWave(USoundNodeWave& Wave, FInlineWaveBulk& Raw, FSoundQualityInfo& Info)
{
	if (!Raw.Bytes)
		return FALSE;
	const INT Size = Raw.Bulk.GetBulkDataSize();
	// The native reader can repair a malformed data size in place. Never mutate a donor.
	TArray<BYTE> Validation(Size);
	appMemcpy(Validation.GetData(), Raw.Bytes, Size);
	BYTE* Bytes = Validation.GetData();
	if (!Wave.ChannelSizes.Num())
	{
		FWaveModInfo Header;
		if (Wave.ChannelOffsets.Num() || Size < 4 || appMemcmp(Bytes, "RIFF", 4) ||
			!ReadWaveHeader(Header, Bytes, Size, 0) || *Header.pFormatTag != WAVE_FORMAT_PCM ||
			!*Header.pSamplesPerSec || !Header.SampleDataSize ||
			Header.SampleDataSize % (sizeof(SWORD) * *Header.pChannels))
			return FALSE;
		Info.NumChannels = *Header.pChannels;
		Info.SampleRate = *Header.pSamplesPerSec;
		Info.SampleDataSize = Header.SampleDataSize;
	}
	else
	{
		if (Wave.ChannelOffsets.Num() != SPEAKER_Count || Wave.ChannelSizes.Num() != SPEAKER_Count ||
			Wave.ChannelSizes(SPEAKER_FrontLeft) <= 0 || Wave.ChannelSizes(SPEAKER_FrontRight) <= 0)
			return FALSE;
		DWORD MinChannelSize = MAXINT;
		for (INT Channel = 0; Channel < SPEAKER_Count; ++Channel)
		{
			const INT Length = Wave.ChannelSizes(Channel);
			const INT Offset = Wave.ChannelOffsets(Channel);
			if (!Length)
				continue;
			FWaveModInfo Header;
			if (Length < 4 || Offset < 0 || Offset > Size - Length || appMemcmp(Bytes + Offset, "RIFF", 4) ||
				!ReadWaveHeader(Header, Bytes, Length, Offset) || *Header.pChannels != 1 ||
				*Header.pFormatTag != WAVE_FORMAT_PCM ||
				!*Header.pSamplesPerSec || (Info.SampleRate && Info.SampleRate != *Header.pSamplesPerSec) ||
				!Header.SampleDataSize || Header.SampleDataSize % sizeof(SWORD))
				return FALSE;
			Info.SampleRate = *Header.pSamplesPerSec;
			MinChannelSize = Min(MinChannelSize, Header.SampleDataSize);
			++Info.NumChannels;
		}
		if ((Info.NumChannels != 4 && Info.NumChannels != 6 && Info.NumChannels != 7 && Info.NumChannels != 8) ||
			MinChannelSize > MAXINT / Info.NumChannels)
			return FALSE;
		Info.SampleDataSize = MinChannelSize * Info.NumChannels;
	}
	Info.Duration = FLOAT(Info.SampleDataSize) / (FLOAT(Info.SampleRate) * Info.NumChannels * sizeof(SWORD));
	return appMemcmp(Bytes, Raw.Bytes, Size) == 0;
}

UBOOL ReadRetailVorbis(FInlineWaveBulk& Compressed, FSoundQualityInfo& Info, TArray<BYTE>* Pcm)
{
#if WITH_OGGVORBIS && PLATFORM_DESKTOP
	if (!Compressed.Bytes)
		return FALSE;
	FVorbisAudioInfo Decoder;
	if (!Decoder.ReadCompressedInfo(Compressed.Bytes, Compressed.Bulk.GetBulkDataSize(), NULL) ||
		ov_streams(&Decoder.vf) != 1)
		return FALSE;
	const vorbis_info* Format = ov_info(&Decoder.vf, 0);
	const ogg_int64_t Frames = ov_pcm_total(&Decoder.vf, 0);
	if (!Format || Format->channels < 1 || Format->channels > SPEAKER_Count ||
		Format->rate <= 0 || Format->rate > MAXINT / (SPEAKER_Count * INT(sizeof(SWORD))) || Frames <= 0 ||
		Frames > (MAXINT - 64 * SPEAKER_Count) / (Format->channels * INT(sizeof(SWORD))))
		return FALSE;
	Info.NumChannels = Format->channels;
	Info.SampleRate = Format->rate;
	Info.SampleDataSize = DWORD(Frames * Format->channels * sizeof(SWORD));
	Info.Duration = FLOAT(Frames) / Info.SampleRate;
	if (!Pcm)
		return TRUE;

	Pcm->Add(INT(Info.SampleDataSize));
	INT Position = 0;
	while (Position < Pcm->Num())
	{
		const long Read = ov_read(&Decoder.vf, reinterpret_cast<char*>(Pcm->GetData() + Position),
			Pcm->Num() - Position, 0, sizeof(SWORD), 1, NULL);
		if (Read <= 0 || Read > Pcm->Num() - Position)
			return FALSE;
		Position += INT(Read);
	}
	char End[SPEAKER_Count * sizeof(SWORD)];
	return ov_read(&Decoder.vf, End, sizeof(End), 0, sizeof(SWORD), 1, NULL) == 0;
#else
	return FALSE;
#endif
}

UBOOL AppendPcmWave(TArray<BYTE>& Raw, const BYTE* Samples, INT Size, INT Rate, INT Channels)
{
	ANSICHAR Riff[] = "RIFF";
	ANSICHAR WaveFormat[] = "WAVEfmt ";
	ANSICHAR Data[] = "data";
	DWORD RiffSize = 36 + Size, FormatSize = 16, SampleRate = Rate, DataSize = Size;
	WORD FormatTag = WAVE_FORMAT_PCM, ChannelCount = Channels;
	WORD BlockAlign = Channels * sizeof(SWORD), BitsPerSample = sizeof(SWORD) * 8;
	DWORD ByteRate = SampleRate * BlockAlign;
	FMemoryWriter Writer(Raw, TRUE);
	Writer.Seek(Raw.Num());
	Writer.Serialize(Riff, sizeof(Riff) - 1);
	Writer << RiffSize;
	Writer.Serialize(WaveFormat, sizeof(WaveFormat) - 1);
	Writer << FormatSize << FormatTag << ChannelCount << SampleRate << ByteRate << BlockAlign << BitsPerSample;
	Writer.Serialize(Data, sizeof(Data) - 1);
	Writer << DataSize;
	Writer.Serialize(const_cast<BYTE*>(Samples), Size);
	return !Writer.IsError();
}

UBOOL CreateEditableWave(USoundNodeWave& Source, FSoundQualityInfo& Info, const TArray<BYTE>& Pcm,
	TArray<BYTE>& Raw, TArray<INT>& Offsets, TArray<INT>& Sizes)
{
	if (Info.NumChannels <= 2)
		return AppendPcmWave(Raw, Pcm.GetData(), Pcm.Num(), Info.SampleRate, Info.NumChannels);

	TArray<INT> Speakers;
	if (Source.ChannelSizes.Num() == SPEAKER_Count)
	{
		for (INT Speaker = 0; Speaker < SPEAKER_Count; ++Speaker)
			if (Source.ChannelSizes(Speaker) > 0)
				Speakers.AddItem(Speaker);
	}
	else if (Source.ChannelSizes.Num() == 0 && Info.NumChannels == SPEAKER_Count)
	{
		// The native surround encoder visits all eight speakers in this order.
		for (INT Speaker = 0; Speaker < SPEAKER_Count; ++Speaker)
			Speakers.AddItem(Speaker);
	}
	if ((Info.NumChannels != 4 && Info.NumChannels != 6 && Info.NumChannels != 7 && Info.NumChannels != 8) ||
		DWORD(Speakers.Num()) != Info.NumChannels || !Speakers.ContainsItem(SPEAKER_FrontLeft) ||
		!Speakers.ContainsItem(SPEAKER_FrontRight))
		return FALSE;

	Offsets.AddZeroed(SPEAKER_Count);
	Sizes.AddZeroed(SPEAKER_Count);
	const INT Frames = Pcm.Num() / (sizeof(SWORD) * Info.NumChannels);
	const SWORD* Interleaved = reinterpret_cast<const SWORD*>(Pcm.GetData());
	TArray<SWORD> Mono;
	Mono.Add(Frames);
	for (INT Channel = 0; Channel < Speakers.Num(); ++Channel)
	{
		for (INT Frame = 0; Frame < Frames; ++Frame)
			Mono(Frame) = Interleaved[Frame * Info.NumChannels + Channel];
		const INT Speaker = Speakers(Channel);
		Offsets(Speaker) = Raw.Num();
		if (!AppendPcmWave(Raw, reinterpret_cast<const BYTE*>(Mono.GetData()), Frames * sizeof(SWORD), Info.SampleRate, 1))
			return FALSE;
		Sizes(Speaker) = Raw.Num() - Offsets(Speaker);
	}
	return TRUE;
}
}

UBOOL HydrateRetailSoundWave(USoundNodeWave& Dest, USoundNodeWave& Source)
{
	if (&Dest == &Source)
		return FALSE;
	FInlineWaveBulk Raw(Source.RawData);
	FInlineWaveBulk Compressed(Source.CompressedPCData);
	FSoundQualityInfo Info = {};
	TArray<BYTE> Reconstructed;
	TArray<INT> Offsets, Sizes;
	const INT RawSize = Source.RawData.GetBulkDataSize();
	const INT CompressedSize = Source.CompressedPCData.GetBulkDataSize();
	if (RawSize)
	{
		if (!ReadInlineWave(Source, Raw, Info))
		{
			warnf(NAME_Error, TEXT("Unsupported native WAV source: %s"), *Source.GetFullName());
			return FALSE;
		}
		Offsets = Source.ChannelOffsets;
		Sizes = Source.ChannelSizes;
		if (CompressedSize)
		{
			FSoundQualityInfo Cache = {};
			if (!ReadRetailVorbis(Compressed, Cache, NULL) || Info.NumChannels != Cache.NumChannels ||
				Info.SampleRate != Cache.SampleRate || Info.SampleDataSize != Cache.SampleDataSize)
			{
				warnf(NAME_Error, TEXT("PC Vorbis cache does not match the source PCM: %s"), *Source.GetFullName());
				return FALSE;
			}
		}
	}
	else
	{
		TArray<BYTE> Pcm;
		if (!ReadRetailVorbis(Compressed, Info, &Pcm))
		{
			warnf(NAME_Error, TEXT("Missing or unsupported inline PC Vorbis source: %s"), *Source.GetFullName());
			return FALSE;
		}
		if (!CreateEditableWave(Source, Info, Pcm, Reconstructed, Offsets, Sizes))
		{
			warnf(NAME_Error, TEXT("No verified editable layout for %d-channel wave %s"), Info.NumChannels, *Source.GetFullName());
			return FALSE;
		}
	}

	SetWaveBulk(Dest.RawData, RawSize ? Raw.Bytes : Reconstructed.GetData(), RawSize ? RawSize : Reconstructed.Num());
	SetWaveBulk(Dest.CompressedPCData, Compressed.Bytes, CompressedSize);
	Dest.CompressedXbox360Data.RemoveBulkData();
	Dest.CompressedPS3Data.RemoveBulkData();
	Dest.ChannelOffsets = Offsets;
	Dest.ChannelSizes = Sizes;
	Dest.SampleRate = Info.SampleRate;
	Dest.NumChannels = Info.NumChannels;
	Dest.GetSampleDataSize() = Info.SampleDataSize;
	Dest.Duration = Info.Duration;
	return TRUE;
}
}
#endif
