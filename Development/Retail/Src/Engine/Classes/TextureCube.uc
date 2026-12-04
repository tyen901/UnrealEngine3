class TextureCube extends Texture
	native(Texture)
	hidecategories(Object);

var transient const int SizeX;
var transient const int SizeY;
var transient const EPixelFormat Format;
var transient const int NumMips;
var transient const bool bIsCubemapValid;
var() const Texture2D FacePosX;
var() const Texture2D FaceNegX;
var() const Texture2D FacePosY;
var() const Texture2D FaceNegY;
var() const Texture2D FacePosZ;
var() const Texture2D FaceNegZ;
