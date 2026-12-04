/*=============================================================================
	ShadowVolumeCache.h: Retained shadow index buffers keyed by active light.
=============================================================================*/

#pragma once

class FLightSceneInfo;

struct FCachedShadowVolume
{
	FCachedShadowVolume() : NumTriangles(0) {}

	FIndexBufferRHIRef IndexBuffer;
	UINT NumTriangles;
};

class FShadowVolumeCache : public FRenderResource
{
public:
	virtual ~FShadowVolumeCache() { ReleaseResource(); }
	virtual void ReleaseRHI() { Volumes.Empty(); }

	TMap<const FLightSceneInfo*, FCachedShadowVolume> Volumes;
};
