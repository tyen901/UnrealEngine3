#include "Core.h"
#include "BinkMovieDecoder.h"

#include <cerrno>
#include <cstdint>
#include <memory>
#include <vector>

#pragma pack(push, 8)
extern "C"
{
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/mem.h>
#include <libswresample/swresample.h>
}
#pragma pack(pop)

namespace
{
struct FBoundedArchive
{
	FArchive& Source;
	int Offset;
	int Length;
	int Position = 0;

	static int Read(void* Opaque, std::uint8_t* Destination, int Bytes)
	{
		auto& Input = *static_cast<FBoundedArchive*>(Opaque);
		const int Remaining = Input.Length - Input.Position;
		if (!Remaining)
		{
			return AVERROR_EOF;
		}
		const int Count = Bytes < Remaining ? Bytes : Remaining;
		const int Absolute = Input.Offset + Input.Position;
		if (Input.Source.Tell() != Absolute)
		{
			Input.Source.Seek(Absolute);
		}
		Input.Source.Serialize(Destination, Count);
		if (Input.Source.IsError())
		{
			return AVERROR(EIO);
		}
		Input.Position += Count;
		return Count;
	}

	static std::int64_t Seek(void* Opaque, std::int64_t Position, int Whence)
	{
		auto& Input = *static_cast<FBoundedArchive*>(Opaque);
		switch (Whence & ~AVSEEK_FORCE)
		{
		case AVSEEK_SIZE:
			return Input.Length;
		case SEEK_SET:
			break;
		case SEEK_CUR:
			if (Position < -Input.Position || Position > Input.Length - Input.Position)
			{
				return AVERROR(EINVAL);
			}
			Position += Input.Position;
			break;
		case SEEK_END:
			if (Position < -Input.Length || Position > 0)
			{
				return AVERROR(EINVAL);
			}
			Position += Input.Length;
			break;
		default:
			return AVERROR(EINVAL);
		}

		if (Position < 0 || Position > Input.Length)
		{
			return AVERROR(EINVAL);
		}

		Input.Position = static_cast<int>(Position);
		return Position;
	}
};

struct FTrackDecoder
{
	AVCodecContext* Codec = nullptr;
	SwrContext* Resampler = nullptr;
	std::vector<std::int16_t> InterleavedAudio;

	~FTrackDecoder()
	{
		swr_free(&Resampler);
		avcodec_free_context(&Codec);
	}

	int Open(const AVStream& Stream)
	{
		const AVCodec* Definition = avcodec_find_decoder(Stream.codecpar->codec_id);
		if (!Definition)
		{
			return AVERROR_DECODER_NOT_FOUND;
		}
		Codec = avcodec_alloc_context3(Definition);
		if (!Codec)
		{
			return AVERROR(ENOMEM);
		}
		int Result = avcodec_parameters_to_context(Codec, Stream.codecpar);
		if (Result < 0)
		{
			return Result;
		}
		Codec->pkt_timebase = Stream.time_base;
		return avcodec_open2(Codec, Definition, nullptr);
	}

	int QueueAudio(const AVStream& Stream, const AVFrame& Frame, FBinkAudioSink& Sink)
	{
		if (!Resampler)
		{
			AVChannelLayout Layout = {};
			int Result = av_channel_layout_copy(&Layout, &Frame.ch_layout);
			if (Result < 0)
			{
				return Result;
			}
			Result = swr_alloc_set_opts2(&Resampler, &Layout, AV_SAMPLE_FMT_S16, Frame.sample_rate,
				&Layout, static_cast<AVSampleFormat>(Frame.format), Frame.sample_rate, 0, nullptr);
			av_channel_layout_uninit(&Layout);
			if (Result < 0)
			{
				return Result;
			}
			Result = swr_init(Resampler);
			if (Result < 0)
			{
				return Result;
			}
		}

		const int Capacity = swr_get_out_samples(Resampler, Frame.nb_samples);
		if (Capacity < 0)
		{
			return Capacity;
		}
		const int Channels = Frame.ch_layout.nb_channels;
		InterleavedAudio.resize(static_cast<std::size_t>(Capacity) * Channels);
		auto* Output = reinterpret_cast<std::uint8_t*>(InterleavedAudio.data());
		const int Count = swr_convert(Resampler, &Output, Capacity,
			const_cast<const std::uint8_t**>(Frame.extended_data), Frame.nb_samples);
		if (Count < 0)
		{
			return Count;
		}
		if (Count)
		{
			return Sink.Queue({Stream.id, Frame.sample_rate, Channels, Frame.pts,
				{InterleavedAudio.data(), static_cast<std::size_t>(Count) * Channels}});
		}
		return 0;
	}
};
}

struct FBinkMovieDecoder::FState
{
	explicit FState(FArchive& Source, int Offset, int Length)
		: Input{Source, Offset, Length}
	{
	}

	~FState()
	{
		Tracks.clear();
		av_packet_free(&Packet);
		av_frame_free(&VideoFrame);
		av_frame_free(&AudioFrame);
		avformat_close_input(&Format);
		if (IO)
		{
			av_freep(&IO->buffer);
			avio_context_free(&IO);
		}
	}

	FBoundedArchive Input;
	AVFormatContext* Format = nullptr;
	AVIOContext* IO = nullptr;
	AVPacket* Packet = nullptr;
	AVFrame* VideoFrame = nullptr;
	AVFrame* AudioFrame = nullptr;
	std::vector<std::unique_ptr<FTrackDecoder>> Tracks;
	std::vector<int> AudioTracks;
	int VideoIndex = -1;
	bool EndOfInput = false;
};

FBinkMovieDecoder::FBinkMovieDecoder() = default;

FBinkMovieDecoder::~FBinkMovieDecoder() = default;

int FBinkMovieDecoder::Open(FArchive& Source, int Offset, int Length)
{
	Close();
	const int Size = Source.TotalSize();
	if (Offset < 0 || Length <= 0 || Offset > Size || Length > Size - Offset)
	{
		return AVERROR(EINVAL);
	}

	const AVInputFormat* BinkFormat = av_find_input_format("bink");
	if (!BinkFormat)
	{
		return AVERROR_DEMUXER_NOT_FOUND;
	}

	auto Candidate = std::make_unique<FState>(Source, Offset, Length);
	constexpr int ArchiveBufferBytes = 32 * 1024;
	auto* Buffer = static_cast<std::uint8_t*>(av_malloc(ArchiveBufferBytes));
	if (!Buffer)
	{
		return AVERROR(ENOMEM);
	}
	Candidate->IO = avio_alloc_context(Buffer, ArchiveBufferBytes, 0, &Candidate->Input,
		&FBoundedArchive::Read, nullptr, &FBoundedArchive::Seek);
	if (!Candidate->IO)
	{
		av_free(Buffer);
		return AVERROR(ENOMEM);
	}
	Candidate->Format = avformat_alloc_context();
	if (!Candidate->Format)
	{
		return AVERROR(ENOMEM);
	}
	Candidate->Format->pb = Candidate->IO;
	Candidate->Format->flags |= AVFMT_FLAG_CUSTOM_IO;
	int Result = avformat_open_input(&Candidate->Format, nullptr, BinkFormat, nullptr);
	if (Result < 0)
	{
		return Result;
	}

	for (unsigned Index = 0; Index < Candidate->Format->nb_streams; ++Index)
	{
		const AVStream* Stream = Candidate->Format->streams[Index];
		if (Stream->codecpar->codec_id == AV_CODEC_ID_BINKVIDEO)
		{
			Candidate->VideoIndex = static_cast<int>(Index);
		}
		else if (Stream->codecpar->codec_type == AVMEDIA_TYPE_AUDIO)
		{
			Candidate->AudioTracks.push_back(Stream->id);
		}
	}
	if (Candidate->VideoIndex < 0)
	{
		return AVERROR_DECODER_NOT_FOUND;
	}
	Candidate->Tracks.resize(Candidate->Format->nb_streams);
	auto Decoder = std::make_unique<FTrackDecoder>();
	Result = Decoder->Open(*Candidate->Format->streams[Candidate->VideoIndex]);
	if (Result < 0)
	{
		return Result;
	}
	Candidate->Tracks[Candidate->VideoIndex] = std::move(Decoder);
	Candidate->Packet = av_packet_alloc();
	Candidate->VideoFrame = av_frame_alloc();
	Candidate->AudioFrame = av_frame_alloc();
	if (!Candidate->Packet || !Candidate->VideoFrame || !Candidate->AudioFrame)
	{
		return AVERROR(ENOMEM);
	}

	State = std::move(Candidate);
	return 0;
}

void FBinkMovieDecoder::Close()
{
	State.reset();
}

int FBinkMovieDecoder::Width() const
{
	return State->Tracks[State->VideoIndex]->Codec->width;
}

int FBinkMovieDecoder::Height() const
{
	return State->Tracks[State->VideoIndex]->Codec->height;
}

std::int64_t FBinkMovieDecoder::FrameCount() const
{
	return State->Format->streams[State->VideoIndex]->duration;
}

double FBinkMovieDecoder::SecondsPerFrame() const
{
	return av_q2d(State->Format->streams[State->VideoIndex]->time_base);
}

int FBinkMovieDecoder::WholeFramesPerSecond() const
{
	const AVRational TimeBase = State->Format->streams[State->VideoIndex]->time_base;
	return TimeBase.den / TimeBase.num;
}

std::span<const int> FBinkMovieDecoder::AudioTrackIDs() const
{
	return State->AudioTracks;
}

int FBinkMovieDecoder::FindKeyFrame(int Index, bool bPrevious) const
{
	AVStream* Stream = State->Format->streams[State->VideoIndex];
	const int EntryIndex = av_index_search_timestamp(Stream, Index, bPrevious ? AVSEEK_FLAG_BACKWARD : 0);
	const AVIndexEntry* Entry = avformat_index_get_entry(Stream, EntryIndex);
	return Entry ? static_cast<int>(Entry->timestamp) : -1;
}

int FBinkMovieDecoder::SelectAudioTracks(std::span<const int> TrackIDs)
{
	if (!State)
	{
		return AVERROR(EINVAL);
	}
	std::vector<std::unique_ptr<FTrackDecoder>> Selection(State->Tracks.size());
	std::vector<unsigned> Retained;
	for (int TrackID : TrackIDs)
	{
		unsigned Index = 0;
		for (; Index < State->Format->nb_streams; ++Index)
		{
			const AVStream* Stream = State->Format->streams[Index];
			if (Stream->id == TrackID && Stream->codecpar->codec_type == AVMEDIA_TYPE_AUDIO)
			{
				break;
			}
		}
		if (Index == State->Format->nb_streams)
		{
			return AVERROR_STREAM_NOT_FOUND;
		}
		if (!State->Tracks[Index] && !Selection[Index])
		{
			auto Decoder = std::make_unique<FTrackDecoder>();
			const int Result = Decoder->Open(*State->Format->streams[Index]);
			if (Result < 0)
			{
				return Result;
			}
			Selection[Index] = std::move(Decoder);
		}
		else if (State->Tracks[Index])
		{
			Retained.push_back(Index);
		}
	}
	for (unsigned Index : Retained)
	{
		if (State->Tracks[Index])
		{
			Selection[Index] = std::move(State->Tracks[Index]);
		}
	}
	Selection[State->VideoIndex] = std::move(State->Tracks[State->VideoIndex]);
	State->Tracks.swap(Selection);
	return 0;
}

int FBinkMovieDecoder::Reset()
{
	if (!State)
	{
		return AVERROR(EINVAL);
	}
	const int Result = av_seek_frame(State->Format, State->VideoIndex, 0, AVSEEK_FLAG_BACKWARD);
	if (Result < 0)
	{
		return Result;
	}
	for (const auto& Track : State->Tracks)
	{
		if (Track)
		{
			avcodec_flush_buffers(Track->Codec);
			swr_free(&Track->Resampler);
		}
	}
	State->EndOfInput = false;
	av_packet_unref(State->Packet);
	av_frame_unref(State->VideoFrame);
	av_frame_unref(State->AudioFrame);
	return 0;
}

int FBinkMovieDecoder::Decode(FBinkVideoFrame& Frame, FBinkAudioSink* Audio)
{
	if (!State)
	{
		return AVERROR(EINVAL);
	}

	auto& Video = *State->Tracks[State->VideoIndex];
	for (;;)
	{
		int Result = avcodec_receive_frame(Video.Codec, State->VideoFrame);
		if (Result == 0)
		{
			const AVFrame& Decoded = *State->VideoFrame;
			if (Decoded.format != AV_PIX_FMT_YUV420P && Decoded.format != AV_PIX_FMT_YUVA420P)
			{
				return AVERROR_INVALIDDATA;
			}
			Frame.Width = Decoded.width;
			Frame.Height = Decoded.height;
			Frame.Index = Decoded.pts;
			for (unsigned Plane = 0; Plane < 4; ++Plane)
			{
				Frame.Planes[Plane] = Decoded.data[Plane];
				Frame.Stride[Plane] = Decoded.linesize[Plane];
			}
			return 1;
		}
		if (Result == AVERROR_EOF)
		{
			return 0;
		}
		if (Result != AVERROR(EAGAIN))
		{
			return Result;
		}

		if (State->EndOfInput)
		{
			return AVERROR_BUG;
		}
		Result = av_read_frame(State->Format, State->Packet);
		if (Result == AVERROR_EOF)
		{
			State->EndOfInput = true;
			Result = avcodec_send_packet(Video.Codec, nullptr);
			if (Result < 0)
			{
				return Result;
			}
			continue;
		}
		if (Result < 0)
		{
			return Result;
		}

		const int Index = State->Packet->stream_index;
		FTrackDecoder* Decoder = State->Tracks[Index].get();
		if (Decoder)
		{
			Result = avcodec_send_packet(Decoder->Codec, State->Packet);
		}
		av_packet_unref(State->Packet);
		if (Result < 0)
		{
			return Result;
		}
		if (Decoder && Index != State->VideoIndex)
		{
			for (;;)
			{
				Result = avcodec_receive_frame(Decoder->Codec, State->AudioFrame);
				if (Result == AVERROR(EAGAIN) || Result == AVERROR_EOF)
				{
					break;
				}
				if (Result < 0)
				{
					return Result;
				}
				Result = Audio ? Decoder->QueueAudio(*State->Format->streams[Index], *State->AudioFrame, *Audio) : 0;
				av_frame_unref(State->AudioFrame);
				if (Result < 0)
				{
					return Result;
				}
			}
		}
	}
}
