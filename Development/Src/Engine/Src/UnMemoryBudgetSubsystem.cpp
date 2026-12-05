#include "EnginePrivate.h"
#include "UnCoreNative.h"

#if UE3_RETAIL_NATIVE_LOOKUP

#include "EngineAnimClasses.h"
#include "EngineSoundClasses.h"

#pragma pack(push, 4)
class UMemoryBudgetSubsystem : public USubsystem
{
public:
	DECLARE_BASE_CLASS(UMemoryBudgetSubsystem, USubsystem, CLASS_Transient, CASTCLASS_None, Engine)
	DECLARE_SERIALIZER_AND_DTOR(UMemoryBudgetSubsystem)
	DECLARE_INTRINSIC_CONSTRUCTOR(UMemoryBudgetSubsystem)
	enum { IsIntrinsic = 0 };

	static const TCHAR* StaticConfigName() { return TEXT("Juice"); }

	FLOAT MemoryBudgetRefreshRate;
	FLOAT MemoryBudgetTimeSinceLastRefresh;

	virtual void Tick(FLOAT DeltaTime);
	virtual void RenderAllocations(UCanvas* Canvas);
	virtual void DumpAllocations();
	virtual void DumpAudioAllocationsByType();

	DECLARE_FUNCTION(execGetSubsystem);
	DECLARE_FUNCTION(execRenderAllocations);
	DECLARE_FUNCTION(execDumpAllocations);
	DECLARE_FUNCTION(execDumpAudioAllocationsByType);
};
#pragma pack(pop)

IMPLEMENT_CLASS(UMemoryBudgetSubsystem)

#if _WINDOWS && !PLATFORM_64BITS
static_assert(sizeof(UMemoryBudgetSubsystem) == 0x48);
static_assert(offsetof(UMemoryBudgetSubsystem, MemoryBudgetRefreshRate) == 0x40);
static_assert(offsetof(UMemoryBudgetSubsystem, MemoryBudgetTimeSinceLastRefresh) == 0x44);
#endif

namespace
{
constexpr INT BytesPerKilobyte = 1024;
constexpr INT TextureBudget = 0x0e0d1eb8;
constexpr INT MeshBudget = 0x025a6666;
constexpr INT AnimationBudget = 0x01b33333;
constexpr INT AudioBudget = 0x0c800000;
constexpr INT BarHeight = 10;
constexpr INT BarWidth = 250;
constexpr INT LineHeight = 12;
constexpr INT SectionSpacing = 20;
constexpr INT DisplayLeft = 10;
constexpr INT DisplayTop = 50;

struct FMemoryCategory
{
	const TCHAR* Prefix;
	const TCHAR* Label;
};

const FMemoryCategory AssetCategories[] =
{
	{TEXT(""), TEXT("UNKNOWN")},
	{TEXT("A_"), TEXT("Audio")},
	{TEXT("B_"), TEXT("Building")},
	{TEXT("CH_"), TEXT("Character")},
	{TEXT("FX_"), TEXT("Effect")},
	{TEXT("G_"), TEXT("Ground")},
	{TEXT("L_"), TEXT("Lighting")},
	{TEXT("M_"), TEXT("Material")},
	{TEXT("MU_"), TEXT("Music")},
	{TEXT("P_"), TEXT("Props")},
	{TEXT("UI_"), TEXT("UI")},
	{TEXT(""), TEXT("Vehicle")},
	{TEXT("VO_"), TEXT(" Voiceover")},
	{TEXT("WP_"), TEXT("Weapon")},
	{TEXT(""), TEXT("Rendertargets")},
};

const FMemoryCategory AudioCategories[] =
{
	{TEXT(""), TEXT("Unknown type")},
	{TEXT("A_Character"), TEXT("Character")},
	{TEXT("A_Material_Footstep"), TEXT("Material footstep")},
	{TEXT("A_Material_Handstep"), TEXT("Material handstep")},
	{TEXT("A_Prop"), TEXT("Prop")},
	{TEXT("A_HUD"), TEXT("HUD")},
	{TEXT("A_WP"), TEXT("Weapon")},
	{TEXT("A_VO"), TEXT("Voiceover")},
	{TEXT("A_Ambience"), TEXT("Ambience")},
	{TEXT("A_Effects"), TEXT("Effects")},
	{TEXT("A_M"), TEXT("Music")},
	{TEXT("A_Sp"), TEXT("Level specific")},
};

enum
{
	CharacterAssetCategory = 3,
	RenderTargetAssetCategory = ARRAY_COUNT(AssetCategories) - 1,
};

template <size_t N>
INT FindCategory(const FString& Name, const FMemoryCategory (&Categories)[N])
{
	for (INT Index = 1; Index < INT(N); ++Index)
	{
		const TCHAR* Prefix = Categories[Index].Prefix;
		if (*Prefix && appStrnicmp(*Name, Prefix, appStrlen(Prefix)) == 0)
		{
			return Index;
		}
	}
	return 0;
}

INT AssetCategory(const UObject& Asset)
{
	if (Asset.IsA(UTextureRenderTarget::StaticClass()))
	{
		return RenderTargetAssetCategory;
	}
	const FString Package = Asset.GetPathName();
	if (appStrnicmp(*Package, TEXT("AS_"), 3) == 0)
	{
		return CharacterAssetCategory;
	}
	return FindCategory(Package, AssetCategories);
}

INT AudioCategory(const USoundNodeWave& Wave)
{
	return FindCategory(Wave.GetPathName(), AudioCategories);
}

struct FMemoryUsage
{
	INT64 TypeBytes[ARRAY_COUNT(AudioCategories)] = {};
	INT64 TotalBytes = 0;
};

INT64 TextureUsage;
INT64 MeshUsage;
INT64 AnimationUsage;
FMemoryUsage AudioUsage;

struct FAssetAllocation
{
	UObject* Asset;
	const TCHAR* Type;
	INT Bytes;
	INT Category;
};

template <typename AssetClass>
void GatherMeshes(TArray<FAssetAllocation>& Allocations, const TCHAR* Type)
{
	for (TObjectIterator<AssetClass> It; It; ++It)
	{
		AssetClass* Asset = *It;
		INT Bytes = Asset->GetResourceSize();
		if (!Bytes)
		{
			FArchiveCountMem SerializedSize(Asset);
			Bytes = INT(SerializedSize.GetNum());
		}
		const FAssetAllocation Entry = {Asset, Type, Bytes, AssetCategory(*Asset)};
		Allocations.AddItem(Entry);
	}
}

void GatherMeshUsage(TArray<FAssetAllocation>& Allocations)
{
	GatherMeshes<UStaticMesh>(Allocations, TEXT("StaticMesh"));
	GatherMeshes<USkeletalMesh>(Allocations, TEXT("SkeletalMesh"));
	GatherMeshes<UModel>(Allocations, TEXT("BSP(Model)"));
	GatherMeshes<UModelComponent>(Allocations, TEXT("BSP(ModelComponent)"));
	GatherMeshes<UBrushComponent>(Allocations, TEXT("BSP(BrushComponent)"));
}

void GatherAnimationUsage(TArray<FAssetAllocation>& Allocations)
{
	for (TObjectIterator<UAnimSequence> It; It; ++It)
	{
		UAnimSequence* Sequence = *It;
		const FAssetAllocation Entry =
		{
			Sequence, TEXT("AnimSequence"),
			Sequence->GetResourceSize(), AssetCategory(*Sequence)
		};
		Allocations.AddItem(Entry);
	}
}

INT64 GetTotalBytes(const TArray<FAssetAllocation>& Allocations)
{
	INT64 Bytes = 0;
	for (INT Index = 0; Index < Allocations.Num(); ++Index)
	{
		Bytes += Allocations(Index).Bytes;
	}
	return Bytes;
}

UBOOL HasAudioDevice()
{
	return GEngine && GEngine->GetAudioDevice() != NULL;
}

void RefreshAudioUsage()
{
	AudioUsage = FMemoryUsage();
	if (!HasAudioDevice())
	{
		return;
	}
	for (TObjectIterator<USoundNodeWave> It; It; ++It)
	{
		USoundNodeWave* Wave = *It;
		INT Bytes = 0;
		switch (Wave->DecompressionType)
		{
		case DTYPE_Preview:
		case DTYPE_Native:
			Bytes = Wave->GetSampleDataSize();
			break;
		case DTYPE_RealTime:
			Bytes = Wave->CompressedPCData.GetBulkDataSize();
			break;
		}
		AudioUsage.TotalBytes += Bytes;
		AudioUsage.TypeBytes[AudioCategory(*Wave)] += Bytes;
	}
}

struct FTextureAllocation
{
	UTexture* Texture;
	INT Category;
	INT AllMipBytes;
	INT SelectedMipBytes;
};

void GatherTextureUsage(TArray<FTextureAllocation>& Allocations)
{
	for (TObjectIterator<UTexture2D> It; It; ++It)
	{
		UTexture2D* Texture = *It;
		const FTextureAllocation Entry =
		{
			Texture, AssetCategory(*Texture), Texture->CalcTextureMemorySize(TMC_AllMips),
			Texture->CalcTextureMemorySize(Texture->LODBias)
		};
		Allocations.AddItem(Entry);
	}
	for (TObjectIterator<UTextureRenderTarget> It; It; ++It)
	{
		UTextureRenderTarget* Target = *It;
		const INT Bytes = Target->GetResourceSize();
		const FTextureAllocation Entry = {Target, RenderTargetAssetCategory, Bytes, Bytes};
		Allocations.AddItem(Entry);
	}
}

void RefreshTextureUsage()
{
	TArray<FTextureAllocation> Allocations;
	GatherTextureUsage(Allocations);
	TextureUsage = 0;
	for (INT Index = 0; Index < Allocations.Num(); ++Index)
	{
		TextureUsage += Allocations(Index).SelectedMipBytes;
	}
}

INT Kilobytes(INT64 Bytes)
{
	return INT(Bytes / BytesPerKilobyte);
}

FString AllocationFilename(const TCHAR* Type)
{
	return appGameLogDir() + FString::Printf(TEXT("Win32_%sUsageSplit.csv"), Type);
}

void WriteAllocationReport(const TCHAR* Type, const FString& Output)
{
	appSaveStringToFile(Output, *AllocationFilename(Type), TRUE);
}

IMPLEMENT_COMPARE_CONSTREF(FAssetAllocation, MemoryBudget,
{
	return B.Bytes - A.Bytes;
})

IMPLEMENT_COMPARE_CONSTREF(FTextureAllocation, MemoryBudget,
{
	return B.SelectedMipBytes - A.SelectedMipBytes;
})

FString FormatAllocationRows(TArray<FAssetAllocation>& Allocations)
{
	Sort<USE_COMPARE_CONSTREF(FAssetAllocation, MemoryBudget)>(Allocations.GetData(), Allocations.Num());
	FString Output;
	for (INT Index = 0; Index < Allocations.Num(); ++Index)
	{
		const FAssetAllocation& Entry = Allocations(Index);
		Output += FString::Printf(TEXT("%s,%i,%s,%s") LINE_TERMINATOR,
			*Entry.Asset->GetPathName(), Kilobytes(Entry.Bytes), AssetCategories[Entry.Category].Label, Entry.Type);
	}
	return Output;
}

FLinearColor UsageColor(INT64 Bytes, INT Budget)
{
	if (Bytes > Budget)
	{
		return FLinearColor(1.f, 0.f, 0.f);
	}
	if (Bytes > INT64(Budget) * 9 / 10)
	{
		return FLinearColor(1.f, 1.f, 0.f);
	}
	return FLinearColor(0.f, 1.f, 0.f);
}

INT DrawUsageSection(FCanvas* Canvas, UFont* Font, INT X, INT Y,
	const TCHAR* Header, const TCHAR* TotalFormat, INT64 Usage, INT Budget)
{
	const FLinearColor Color = UsageColor(Usage, Budget);
	const FString Total = FString::Printf(TotalFormat, Kilobytes(Usage), Kilobytes(Budget));
	DrawShadowedString(Canvas, X, Y, Header, Font, FLinearColor::White);
	Y += LineHeight;
	DrawShadowedString(Canvas, X, Y, *Total, Font, Color);
	Y += SectionSpacing;
	DrawBox2D(Canvas, FVector2D(X, Y), FVector2D(X + BarWidth, Y + BarHeight), FLinearColor::White);
	const FLOAT UsedWidth = BarWidth * Min(1.f, FLOAT(Usage) / Budget);
	DrawTile(Canvas, X, Y, UsedWidth, BarHeight, 0, 0, 1, 1, Color);
	return Y + BarHeight + LineHeight;
}
}

void UMemoryBudgetSubsystem::Tick(FLOAT DeltaTime)
{
	if (MemoryBudgetRefreshRate <= 0.f)
	{
		return;
	}
	MemoryBudgetTimeSinceLastRefresh += DeltaTime;
	if (MemoryBudgetTimeSinceLastRefresh <= MemoryBudgetRefreshRate)
	{
		return;
	}

	RefreshTextureUsage();
	TArray<FAssetAllocation> Allocations;
	GatherMeshUsage(Allocations);
	MeshUsage = GetTotalBytes(Allocations);
	Allocations.Empty();
	GatherAnimationUsage(Allocations);
	AnimationUsage = GetTotalBytes(Allocations);
	RefreshAudioUsage();
	MemoryBudgetTimeSinceLastRefresh = 0.f;
}

void UMemoryBudgetSubsystem::RenderAllocations(UCanvas* Canvas)
{
	if (!Canvas)
	{
		return;
	}

	constexpr INT X = DisplayLeft;
	INT Y = DisplayTop;
	UFont* Font = GEngine->SmallFont;
	FCanvas* DrawCanvas = Canvas->Canvas;
	Y = DrawUsageSection(DrawCanvas, Font, X, Y, TEXT("Texture Usage"), TEXT("Total textures  %d KB/ %d KB "), TextureUsage, TextureBudget);
	Y = DrawUsageSection(DrawCanvas, Font, X, Y, TEXT("Mesh Usage"), TEXT("Total meshes  %d KB/ %d KB "), MeshUsage, MeshBudget);
	Y = DrawUsageSection(DrawCanvas, Font, X, Y, TEXT("Animation Usage"), TEXT("Total anims  %d KB/ %d KB "), AnimationUsage, AnimationBudget);
	if (HasAudioDevice())
	{
		Y = DrawUsageSection(DrawCanvas, Font, X, Y, TEXT("Audio Usage"), TEXT("Total audio  %d KB/ %d KB "), AudioUsage.TotalBytes, AudioBudget);
		for (INT Index = 0; Index < ARRAY_COUNT(AudioCategories); ++Index)
		{
			const INT64 Bytes = AudioUsage.TypeBytes[Index];
			if (Bytes > 0)
			{
				const FString Label = FString::Printf(TEXT("%s: %d KB (%d%%)"), AudioCategories[Index].Label,
					Kilobytes(Bytes), INT(Bytes * 100 / AudioUsage.TotalBytes));
				DrawShadowedString(DrawCanvas, X, Y, *Label, Font, FLinearColor::White);
				Y += LineHeight;
			}
		}
	}
}

void UMemoryBudgetSubsystem::DumpAllocations()
{
	TArray<FTextureAllocation> Textures;
	GatherTextureUsage(Textures);
	Sort<USE_COMPARE_CONSTREF(FTextureAllocation, MemoryBudget)>(Textures.GetData(), Textures.Num());
	FString TextureRows;
	for (INT Index = 0; Index < Textures.Num(); ++Index)
	{
		const FTextureAllocation& Entry = Textures(Index);
		const UTexture* Texture = Entry.Texture;
		TextureRows += FString::Printf(TEXT("%s, %i, %s, %4d, %4d, %4d, %4d") LINE_TERMINATOR,
			*Texture->GetPathName(), Kilobytes(Entry.SelectedMipBytes), AssetCategories[Entry.Category].Label,
			INT(Texture->GetSurfaceWidth()), INT(Texture->GetSurfaceHeight()), Kilobytes(Entry.AllMipBytes), Entry.Category);
	}
	WriteAllocationReport(TEXT("Texture"), TextureRows);

	TArray<FAssetAllocation> Allocations;
	GatherAnimationUsage(Allocations);
	WriteAllocationReport(TEXT("Anim"), FormatAllocationRows(Allocations));
	Allocations.Empty();
	GatherMeshUsage(Allocations);
	WriteAllocationReport(TEXT("Mesh"), FormatAllocationRows(Allocations));

	FString AudioRows;
	Allocations.Empty();
	if (HasAudioDevice())
	{
		for (TObjectIterator<USoundNodeWave> It; It; ++It)
		{
			USoundNodeWave* Wave = *It;
			const FAssetAllocation Entry = {Wave, TEXT("SoundNodeWave"), Wave->GetResourceSize(), AssetCategory(*Wave)};
			Allocations.AddItem(Entry);
		}
		Sort<USE_COMPARE_CONSTREF(FAssetAllocation, MemoryBudget)>(Allocations.GetData(), Allocations.Num());
		for (INT Index = 0; Index < Allocations.Num(); ++Index)
		{
			const FAssetAllocation& Entry = Allocations(Index);
			USoundNodeWave* Wave = static_cast<USoundNodeWave*>(Entry.Asset);
			AudioRows += FString::Printf(TEXT("%s,%i,%s,%i,%f") LINE_TERMINATOR,
				*Wave->GetPathName(), Kilobytes(Entry.Bytes), AssetCategories[Entry.Category].Label,
				Wave->CompressionQuality, Wave->GetDuration());
		}
	}
	WriteAllocationReport(TEXT("Audio"), AudioRows);
}

void UMemoryBudgetSubsystem::DumpAudioAllocationsByType()
{
	if (!HasAudioDevice())
	{
		return;
	}
	FString Output;
	TArray<FAssetAllocation> Waves;
	INT64 Bytes = 0;
	for (TObjectIterator<USoundNodeWave> It; It; ++It)
	{
		USoundNodeWave* Wave = *It;
		const FAssetAllocation Entry = {Wave, TEXT("SoundNodeWave"), Wave->GetResourceSize(), AudioCategory(*Wave)};
		Waves.AddItem(Entry);
		Bytes += Entry.Bytes;
	}
	Sort<USE_COMPARE_CONSTREF(FAssetAllocation, MemoryBudget)>(Waves.GetData(), Waves.Num());
	const TCHAR* Divider = TEXT("======================================================================") LINE_TERMINATOR;
	Output += TEXT("Audio Usage ") LINE_TERMINATOR;
	Output += Divider;
	Output += TEXT("Sound Name, Resource Size (KB)") LINE_TERMINATOR;
	INT64 Subtotals[ARRAY_COUNT(AudioCategories)] = {};
	for (INT Index = 0; Index < Waves.Num(); ++Index)
	{
		const FAssetAllocation& Entry = Waves(Index);
		Subtotals[Entry.Category] += Entry.Bytes;
		Output += FString::Printf(TEXT("%s,%i") LINE_TERMINATOR, *Entry.Asset->GetPathName(), Kilobytes(Entry.Bytes));
	}
	Output += Divider;
	for (INT Category = 0; Category < ARRAY_COUNT(AudioCategories); ++Category)
	{
		Output += FString::Printf(TEXT("Subtotal Wave Size for %s is %i KB") LINE_TERMINATOR,
			AudioCategories[Category].Label, Kilobytes(Subtotals[Category]));
	}
	Output += Divider;
	Output += TEXT("Name, Wave Name, Resource Size (KB)") LINE_TERMINATOR;
	for (INT Category = 0; Category < ARRAY_COUNT(AudioCategories); ++Category)
	{
		Output += FString::Printf(TEXT("Wave allocations for %s ") LINE_TERMINATOR, AudioCategories[Category].Label);
		for (INT Index = 0; Index < Waves.Num(); ++Index)
		{
			const FAssetAllocation& Entry = Waves(Index);
			if (Entry.Category == Category)
			{
				Output += FString::Printf(TEXT("%s,%s,%i") LINE_TERMINATOR,
					*Entry.Asset->GetName(), *Entry.Asset->GetPathName(), Kilobytes(Entry.Bytes));
			}
		}
	}
	Output += Divider;
	Output += TEXT("Total Num Wave, Total Audio Resource Usage (KB)") LINE_TERMINATOR;
	Output += FString::Printf(TEXT(" %i,  %i ") LINE_TERMINATOR, Waves.Num(), Kilobytes(Bytes));
	Output += Divider;
	WriteAllocationReport(TEXT("AudioByType"), Output);
}

void UMemoryBudgetSubsystem::execGetSubsystem(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	static UMemoryBudgetSubsystem* Subsystem = NULL;
	if (!Subsystem)
	{
		Subsystem = ConstructObject<UMemoryBudgetSubsystem>(UMemoryBudgetSubsystem::StaticClass());
		Subsystem->AddToRoot();
	}
	*static_cast<UMemoryBudgetSubsystem**>(Result) = Subsystem;
}

void UMemoryBudgetSubsystem::execRenderAllocations(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(UCanvas, Canvas);
	P_FINISH;
	RenderAllocations(Canvas);
}

void UMemoryBudgetSubsystem::execDumpAllocations(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	DumpAllocations();
}

void UMemoryBudgetSubsystem::execDumpAudioAllocationsByType(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	DumpAudioAllocationsByType();
}

namespace
{
const Native* FindMemoryBudgetSubsystemNative(const TCHAR* Name)
{
	static const struct
	{
		const TCHAR* Name;
		Native Function;
	} Entries[] =
	{
		{TEXT("intUMemoryBudgetSubsystemexecDumpAudioAllocationsByType"), static_cast<Native>(&UMemoryBudgetSubsystem::execDumpAudioAllocationsByType)},
		{TEXT("intUMemoryBudgetSubsystemexecDumpAllocations"), static_cast<Native>(&UMemoryBudgetSubsystem::execDumpAllocations)},
		{TEXT("intUMemoryBudgetSubsystemexecRenderAllocations"), static_cast<Native>(&UMemoryBudgetSubsystem::execRenderAllocations)},
		{TEXT("intUMemoryBudgetSubsystemexecGetSubsystem"), static_cast<Native>(&UMemoryBudgetSubsystem::execGetSubsystem)},
	};
	for (const auto& Entry : Entries)
	{
		if (appStrcmp(Name, Entry.Name) == 0)
		{
			return &Entry.Function;
		}
	}
	return NULL;
}
}

void InitializeRetailMemoryBudgetSubsystemRegistrant(INT& Lookup)
{
	UMemoryBudgetSubsystem::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindMemoryBudgetSubsystemNative);
}

#endif
