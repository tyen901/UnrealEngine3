class Texture2D extends Texture
	native(Texture)
	hidecategories(Object);

struct TextureLinkedListMirror
{
	var native const Pointer Element;
	var native const Pointer Next;
	var native const Pointer PrevLink;
};

struct native Texture2DMipMap
{
	var native TextureMipBulkData_Mirror Data{FTextureMipBulkData};
	var native int SizeX;
	var native int SizeY;

	structcpptext
	{
		void Serialize(FArchive& Ar, UObject* Owner, INT MipIdx);
	}
};

var native const IndirectArray_Mirror Mips{TIndirectArray<FTexture2DMipMap>};
var const int SizeX;
var const int SizeY;
var const int TurtleSizeX;
var const int TurtleSizeY;
var const EPixelFormat Format;
var() TextureAddress AddressX;
var() TextureAddress AddressY;
var const int CachedRequestedMips;
var transient const bool bIsStreamable;
var transient const bool bHasCancelationPending;
var transient const bool bHasBeenLoadedFromPersistentArchive;
var transient bool bForceMiplevelsToBeResident;
var() const bool bGlobalForceMipLevelsToBeResident;
var transient float TimeToForceMipLevelsToBeResident;
var name TextureFileCacheName;
var transient const int RequestedMips;
var transient const int ResidentMips;
var native transient const ThreadSafeCounter PendingMipChangeRequestStatus{mutable FThreadSafeCounter};
var native const duplicatetransient noimport TextureLinkedListMirror StreamableTexturesLink{TLinkedList<UTexture2D*>};
var const int MipTailBaseIdx;
var native transient const pointer ResourceMem{FTexture2DResourceMem};
var native transient const int FirstResourceMemMip;
