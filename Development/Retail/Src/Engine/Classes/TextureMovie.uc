class TextureMovie extends Texture
	native(Texture)
	hidecategories(Object);

var const int SizeX;
var const int SizeY;
var const EPixelFormat Format;
var() TextureAddress AddressX;
var() TextureAddress AddressY;
var() enum EMovieStreamSource
{
	MovieStream_File,
	MovieStream_Memory
} MovieStreamSource;
var const class<CodecMovie> DecoderClass;
var transient const CodecMovie Decoder;
var const bool Paused;
var const bool Stopped;
var() bool Looping;
var() bool AutoPlay;
var native const UntypedBulkData_Mirror Data{FByteBulkData};
var native transient const pointer ReleaseCodecFence{FRenderCommandFence};

native function Play();
native function Pause();
native function Stop();

defaultproperties
{
	DecoderClass=class'CodecMovieFallback'
	Stopped=True
	Looping=True
	AutoPlay=True
	NeverStream=True
}
