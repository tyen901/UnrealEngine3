#include "EnginePrivate.h"

static_assert(sizeof(ACheckpoint) == 0x318);
static_assert(offsetof(ACheckpoint, CheckpointTextureResources) == 0x314);
static_assert(sizeof(URequestedTextureResources) == 0x84);
static_assert(offsetof(URequestedTextureResources, TextureResourceInformation) == 0x48);

IMPLEMENT_CLASS(ACheckpoint);
IMPLEMENT_CLASS(URequestedTextureResources);

namespace
{
	constexpr INT LegacyInlineTextureRequestsVersion = 535;
	constexpr INT CheckpointTextureResourceVersion = 536;
}

void URequestedTextureResources::Serialize(FArchive& Ar)
{
	Super::Serialize(Ar);
	Ar << TextureResourceInformation;
}

void ACheckpoint::Serialize(FArchive& Ar)
{
	Super::Serialize(Ar);
	if (Ar.Ver() == LegacyInlineTextureRequestsVersion && Ar.IsLoading())
	{
		TMap<FString, INT> LegacyRequests;
		Ar << LegacyRequests;
	}
	else if (Ar.Ver() >= CheckpointTextureResourceVersion && CheckpointTextureResources != NULL)
	{
		CheckpointTextureResources->Serialize(Ar);
	}
}
