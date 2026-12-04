class RequestedTextureResources extends Object
	native;

cpptext
{
	virtual void Serialize(FArchive& Ar);
}

var transient string Filename;
var const native map{FString, INT} TextureResourceInformation;
