/*=============================================================================
    ParticleModules_SubUV.cpp: Retail Cascade atlas frame selection.
=============================================================================*/
#include "EnginePrivate.h"
#include "EngineParticleClasses.h"

#if UE3_RETAIL_TD
IMPLEMENT_CLASS(UParticleModuleSubUVBase);
IMPLEMENT_CLASS(UParticleModuleSubUV);
IMPLEMENT_CLASS(UParticleModuleSubUVDirect);
IMPLEMENT_CLASS(UParticleModuleSubUVSelect);

namespace
{
UParticleModuleRequired& GetSubUVRequiredModule(FParticleEmitterInstance* Owner)
{
	return *Owner->SpriteTemplate->GetCurrentLODLevel(Owner)->RequiredModule;
}

UBOOL SelectSubUVImage(FRawDistributionFloat& SubImageIndex, FParticleEmitterInstance* Owner,
	const FBaseParticle& Particle, BYTE Method, FFullSubUVPayload& Payload, INT& ImageIndex,
	FLOAT& Interpolation, UBOOL bSprite)
{
	const UParticleModuleRequired& Required = GetSubUVRequiredModule(Owner);
	const INT TotalImages = Required.SubImages_Horizontal * Required.SubImages_Vertical;
	if (bSprite)
	{
		ImageIndex = appTrunc(Payload.ImageHVInterp_UVOffset.X
			+ Payload.ImageHVInterp_UVOffset.Y * Required.SubImages_Horizontal);
	}

	switch (Method)
	{
	case PSUVIM_Linear:
	case PSUVIM_Linear_Blend:
	{
		const FLOAT Sample = SubImageIndex.GetValue(Particle.RelativeTime, Owner->Component);
		ImageIndex = Clamp(appTrunc(Sample), 0, TotalImages - 1);
		Interpolation = Method == PSUVIM_Linear ? 0.0f : Abs(Sample - FLOAT(ImageIndex));
		return TRUE;
	}
	case PSUVIM_Random:
	case PSUVIM_Random_Blend:
	{
		const UBOOL bSelect = Required.RandomImageTime == 0.0f
			|| Particle.RelativeTime - Payload.RandomImageTime > Required.RandomImageTime
			|| Payload.RandomImageTime == 0.0f;
		if (bSelect)
		{
			Interpolation = appSRand();
			ImageIndex = appTrunc(Interpolation * TotalImages);
			Payload.RandomImageTime = Particle.RelativeTime;
		}
		if (Method == PSUVIM_Random)
		{
			Interpolation = 0.0f;
		}
		return bSelect;
	}
	default:
		ImageIndex = 0;
		Interpolation = 0.0f;
		return TRUE;
	}
}

void WriteSpriteSubUVCell(FFullSubUVPayload& Payload, const UParticleModuleRequired& Required,
	INT Column, INT Row, FLOAT Interpolation, UBOOL bAdvanceSecondImage)
{
	const INT Columns = Required.SubImages_Horizontal;
	INT NextColumn = Column;
	INT NextRow = Row;
	if (bAdvanceSecondImage)
	{
		++NextColumn;
		if (NextColumn == Columns)
		{
			NextColumn = 0;
			++NextRow;
			if (NextRow == Required.SubImages_Vertical)
			{
				NextRow = 0;
			}
		}
	}

	Payload.ImageHVInterp_UVOffset = FVector(FLOAT(Column), FLOAT(Row), Interpolation);
	Payload.Image2HV_UV2Offset.X = FLOAT(NextColumn);
	Payload.Image2HV_UV2Offset.Y = FLOAT(NextRow);
}

void WriteSpriteSubUV(FFullSubUVPayload& Payload, const UParticleModuleRequired& Required,
	INT ImageIndex, FLOAT Interpolation, UBOOL bAdvanceSecondImage)
{
	const INT Columns = Required.SubImages_Horizontal;
	WriteSpriteSubUVCell(Payload, Required, ImageIndex % Columns, ImageIndex / Columns, Interpolation, bAdvanceSecondImage);
}

FIntPoint SelectSubUVCell(FRawDistributionVector& Selection, FParticleEmitterInstance* Owner,
	const FBaseParticle& Particle, BYTE Method, INT TotalImages)
{
	switch (Method)
	{
	case PSUVIM_Linear:
	case PSUVIM_Linear_Blend:
	{
		const FVector Cell = Selection.GetValue(Particle.RelativeTime, Owner->Component);
		return FIntPoint(appTrunc(Cell.X), appTrunc(Cell.Y));
	}
	case PSUVIM_Random:
	case PSUVIM_Random_Blend:
	{
		const INT Column = appTrunc(appSRand() * TotalImages);
		const INT Row = appTrunc(appSRand() * TotalImages);
		return FIntPoint(Column, Row);
	}
	default:
		return FIntPoint(0, 0);
	}
}

void WriteMeshSubUV(FFullSubUVPayload& Payload, INT Columns, INT ImageIndex, FLOAT U, FLOAT V)
{
	Payload.ImageHVInterp_UVOffset.X = FLOAT(ImageIndex % Columns) * U;
	Payload.ImageHVInterp_UVOffset.Y = FLOAT(ImageIndex / Columns) * V;
}
}

void UParticleModuleSubUV::Spawn(FParticleEmitterInstance* Owner, INT Offset, FLOAT SpawnTime)
{
	UParticleLODLevel* LOD = Owner->SpriteTemplate->GetCurrentLODLevel(Owner);
	if (LOD->RequiredModule->InterpolationMethod == PSUVIM_None || Owner->SubUVDataOffset == 0)
	{
		return;
	}
	if (!LOD->TypeDataModule)
	{
		SpawnSprite(Owner, Offset, SpawnTime);
	}
	else if (Cast<UParticleModuleTypeDataMesh>(LOD->TypeDataModule))
	{
		SpawnMesh(Owner, Offset, SpawnTime);
	}
}

void UParticleModuleSubUV::Update(FParticleEmitterInstance* Owner, INT Offset, FLOAT DeltaTime)
{
	UParticleLODLevel* LOD = Owner->SpriteTemplate->GetCurrentLODLevel(Owner);
	const UParticleModuleRequired& Required = *LOD->RequiredModule;
	const BYTE Method = Required.InterpolationMethod;
	if (Method == PSUVIM_None || Owner->SubUVDataOffset == 0
		|| ((Method == PSUVIM_Random || Method == PSUVIM_Random_Blend) && Required.RandomImageChanges == 0))
	{
		return;
	}
	if (!LOD->TypeDataModule)
	{
		UpdateSprite(Owner, Offset, DeltaTime);
	}
	else if (Cast<UParticleModuleTypeDataMesh>(LOD->TypeDataModule))
	{
		UpdateMesh(Owner, Offset, DeltaTime);
	}
}

void UParticleModuleSubUV::SpawnSprite(FParticleEmitterInstance* Owner, INT Offset, FLOAT)
{
	UParticleModuleRequired& Required = GetSubUVRequiredModule(Owner);
	Required.bDirectUV = FALSE;
	const BYTE Method = Required.InterpolationMethod;
	const INT PayloadOffset = Owner->SubUVDataOffset;
	if (Method == PSUVIM_None || PayloadOffset == 0)
	{
		return;
	}

	SPAWN_INIT;
	CurrentOffset = PayloadOffset;
	PARTICLE_ELEMENT(FFullSubUVPayload, Payload);
	INT ImageIndex;
	FLOAT Interpolation = 0.0f;
	const UBOOL bAdvance = SelectSubUVImage(SubImageIndex, Owner, Particle, Method,
		Payload, ImageIndex, Interpolation, TRUE);
	WriteSpriteSubUV(Payload, Required, ImageIndex, Interpolation, bAdvance);
	Payload.Image2HV_UV2Offset.Z = 0.0f;
}

void UParticleModuleSubUV::SpawnMesh(FParticleEmitterInstance* Owner, INT Offset, FLOAT)
{
	UParticleModuleRequired& Required = GetSubUVRequiredModule(Owner);
	Required.bDirectUV = FALSE;
	const BYTE Method = Required.InterpolationMethod;
	const INT PayloadOffset = Owner->SubUVDataOffset;
	if (Method == PSUVIM_None || PayloadOffset == 0)
	{
		return;
	}

	const FLOAT U = 1.0f / Required.SubImages_Horizontal;
	const FLOAT V = 1.0f / Required.SubImages_Vertical;
	SPAWN_INIT;
	CurrentOffset = PayloadOffset;
	PARTICLE_ELEMENT(FFullSubUVPayload, Payload);
	INT ImageIndex;
	FLOAT Interpolation;
	if (SelectSubUVImage(SubImageIndex, Owner, Particle, Method, Payload, ImageIndex, Interpolation, FALSE))
	{
		WriteMeshSubUV(Payload, Required.SubImages_Horizontal, ImageIndex, U, V);
	}
}

void UParticleModuleSubUV::UpdateSprite(FParticleEmitterInstance* Owner, INT Offset, FLOAT)
{
	UParticleModuleRequired& Required = GetSubUVRequiredModule(Owner);
	Required.bDirectUV = FALSE;
	const BYTE Method = Required.InterpolationMethod;
	const INT PayloadOffset = Owner->SubUVDataOffset;
	if (Method == PSUVIM_None || PayloadOffset == 0)
	{
		return;
	}

	// The retail sprite update shares one interpolation temporary for the batch.
	// A held random-blend frame does not replace it.
	FLOAT Interpolation = 0.0f;
	BEGIN_UPDATE_LOOP;
	if (Particle.RelativeTime > 1.0f)
	{
		CONTINUE_UPDATE_LOOP;
	}
	CurrentOffset = PayloadOffset;
	PARTICLE_ELEMENT(FFullSubUVPayload, Payload);
	INT ImageIndex;
	const UBOOL bAdvance = SelectSubUVImage(SubImageIndex, Owner, Particle, Method,
		Payload, ImageIndex, Interpolation, TRUE);
	WriteSpriteSubUV(Payload, Required, ImageIndex, Interpolation, bAdvance);
	END_UPDATE_LOOP;
}

void UParticleModuleSubUV::UpdateMesh(FParticleEmitterInstance* Owner, INT Offset, FLOAT)
{
	UParticleModuleRequired& Required = GetSubUVRequiredModule(Owner);
	Required.bDirectUV = FALSE;
	const BYTE Method = Required.InterpolationMethod;
	const INT PayloadOffset = Owner->SubUVDataOffset;
	if (Method == PSUVIM_None || PayloadOffset == 0)
	{
		return;
	}

	const FLOAT U = 1.0f / Required.SubImages_Horizontal;
	const FLOAT V = 1.0f / Required.SubImages_Vertical;
	BEGIN_UPDATE_LOOP;
	if (Particle.RelativeTime > 1.0f)
	{
		CONTINUE_UPDATE_LOOP;
	}
	CurrentOffset = PayloadOffset;
	PARTICLE_ELEMENT(FFullSubUVPayload, Payload);
	INT ImageIndex;
	FLOAT Interpolation;
	if (SelectSubUVImage(SubImageIndex, Owner, Particle, Method, Payload, ImageIndex, Interpolation, FALSE))
	{
		WriteMeshSubUV(Payload, Required.SubImages_Horizontal, ImageIndex, U, V);
	}
	END_UPDATE_LOOP;
}

void UParticleModuleSubUV::SetToSensibleDefaults(UParticleEmitter*)
{
	UDistributionFloatConstantCurve* Curve = ConstructObject<UDistributionFloatConstantCurve>(
		UDistributionFloatConstantCurve::StaticClass(), this);
	SubImageIndex.Distribution = Curve;
	if (Curve)
	{
		for (INT Key = 0; Key < 2; ++Key)
		{
			Curve->SetKeyOut(0, Curve->CreateNewKey(FLOAT(Key)), 0.0f);
		}
		Curve->bIsDirty = TRUE;
	}
}

void UParticleModuleSubUVSelect::Update(FParticleEmitterInstance* Owner, INT Offset, FLOAT DeltaTime)
{
	UParticleLODLevel* LOD = Owner->SpriteTemplate->GetCurrentLODLevel(Owner);
	if (LOD->RequiredModule->InterpolationMethod == PSUVIM_None)
	{
		return;
	}
	if (!LOD->TypeDataModule)
	{
		UpdateSprite(Owner, Offset, DeltaTime);
	}
	else if (Cast<UParticleModuleTypeDataMesh>(LOD->TypeDataModule))
	{
		UpdateMesh(Owner, Offset, DeltaTime);
	}
}

void UParticleModuleSubUVSelect::UpdateSprite(FParticleEmitterInstance* Owner, INT Offset, FLOAT)
{
	UParticleModuleRequired& Required = GetSubUVRequiredModule(Owner);
	Required.bDirectUV = FALSE;
	const BYTE Method = Required.InterpolationMethod;
	const INT PayloadOffset = Owner->SubUVDataOffset;
	if (Method == PSUVIM_None || PayloadOffset == 0)
	{
		return;
	}
	const INT TotalImages = Required.SubImages_Horizontal * Required.SubImages_Vertical;

	BEGIN_UPDATE_LOOP;
	if (!(Particle.RelativeTime <= 1.0f))
	{
		CONTINUE_UPDATE_LOOP;
	}
	const FIntPoint Cell = SelectSubUVCell(SubImageSelect, Owner, Particle, Method, TotalImages);
	CurrentOffset = PayloadOffset;
	PARTICLE_ELEMENT(FFullSubUVPayload, Payload);
	WriteSpriteSubUVCell(Payload, Required, Cell.X, Cell.Y, 0.0f, TRUE);
	END_UPDATE_LOOP;
}

void UParticleModuleSubUVSelect::UpdateMesh(FParticleEmitterInstance* Owner, INT Offset, FLOAT)
{
	UParticleModuleRequired& Required = GetSubUVRequiredModule(Owner);
	Required.bDirectUV = FALSE;
	const BYTE Method = Required.InterpolationMethod;
	const INT PayloadOffset = Owner->SubUVDataOffset;
	if (Method == PSUVIM_None || PayloadOffset == 0)
	{
		return;
	}

	const INT TotalImages = Required.SubImages_Horizontal * Required.SubImages_Vertical;
	const FLOAT U = 1.0f / Required.SubImages_Horizontal;
	const FLOAT V = 1.0f / Required.SubImages_Vertical;
	BEGIN_UPDATE_LOOP;
	if (!(Particle.RelativeTime <= 1.0f))
	{
		CONTINUE_UPDATE_LOOP;
	}
	const FIntPoint Cell = SelectSubUVCell(SubImageSelect, Owner, Particle, Method, TotalImages);
	CurrentOffset = PayloadOffset;
	PARTICLE_ELEMENT(FFullSubUVPayload, Payload);
	Payload.ImageHVInterp_UVOffset.X = FLOAT(Cell.X) * U;
	Payload.ImageHVInterp_UVOffset.Y = FLOAT(Cell.Y) * V;
	END_UPDATE_LOOP;
}

void UParticleModuleSubUVDirect::Update(FParticleEmitterInstance* Owner, INT Offset, FLOAT DeltaTime)
{
	UParticleLODLevel* LOD = Owner->SpriteTemplate->GetCurrentLODLevel(Owner);
	if (LOD->RequiredModule->InterpolationMethod == PSUVIM_None)
	{
		return;
	}
	if (!LOD->TypeDataModule)
	{
		UpdateSprite(Owner, Offset, DeltaTime);
	}
	else if (Cast<UParticleModuleTypeDataMesh>(LOD->TypeDataModule))
	{
		UpdateMesh(Owner, Offset, DeltaTime);
	}
}

void UParticleModuleSubUVDirect::UpdateSprite(FParticleEmitterInstance* Owner, INT Offset, FLOAT)
{
	UParticleModuleRequired& Required = GetSubUVRequiredModule(Owner);
	Required.bDirectUV = TRUE;
	const INT PayloadOffset = Owner->SubUVDataOffset;
	if (Required.InterpolationMethod == PSUVIM_None || PayloadOffset == 0)
	{
		return;
	}

	BEGIN_UPDATE_LOOP;
	if (!(Particle.RelativeTime <= 1.0f))
	{
		CONTINUE_UPDATE_LOOP;
	}
	const FVector Position = SubUVPosition.GetValue(Particle.RelativeTime, Owner->Component);
	const FVector Size = SubUVSize.GetValue(Particle.RelativeTime, Owner->Component);
	CurrentOffset = PayloadOffset;
	PARTICLE_ELEMENT(FFullSubUVPayload, Payload);
	Payload.ImageHVInterp_UVOffset = FVector(Position.X, Position.Y, 0.0f);
	Payload.Image2HV_UV2Offset.X = Size.X;
	Payload.Image2HV_UV2Offset.Y = Size.Y;
	END_UPDATE_LOOP;
}

void UParticleModuleSubUVDirect::UpdateMesh(FParticleEmitterInstance* Owner, INT Offset, FLOAT)
{
	UParticleModuleRequired& Required = GetSubUVRequiredModule(Owner);
	Required.bDirectUV = TRUE;
	const INT PayloadOffset = Owner->SubUVDataOffset;
	if (Required.InterpolationMethod == PSUVIM_None || PayloadOffset == 0)
	{
		return;
	}

	const FLOAT U = 1.0f / Required.SubImages_Horizontal;
	const FLOAT V = 1.0f / Required.SubImages_Vertical;
	BEGIN_UPDATE_LOOP;
	if (!(Particle.RelativeTime <= 1.0f))
	{
		CONTINUE_UPDATE_LOOP;
	}
	const FVector Position = SubUVPosition.GetValue(Particle.RelativeTime, Owner->Component);
	// The native mesh call evaluates the size distribution without writing it into the payload.
	SubUVSize.GetValue(Particle.RelativeTime, Owner->Component);
	CurrentOffset = PayloadOffset;
	PARTICLE_ELEMENT(FFullSubUVPayload, Payload);
	Payload.ImageHVInterp_UVOffset.X = Position.X * U;
	Payload.ImageHVInterp_UVOffset.Y = Position.Y * V;
	END_UPDATE_LOOP;
}

#if PLATFORM_32BITS
static_assert(sizeof(UParticleModuleSubUVBase) == 0x54);
static_assert(sizeof(UParticleModuleSubUV) == 0x70);
static_assert(offsetof(UParticleModuleSubUV, SubImageIndex) == 0x54);
static_assert(sizeof(UParticleModuleSubUVDirect) == 0x8c);
static_assert(offsetof(UParticleModuleSubUVDirect, SubUVPosition) == 0x54);
static_assert(offsetof(UParticleModuleSubUVDirect, SubUVSize) == 0x70);
static_assert(sizeof(UParticleModuleSubUVSelect) == 0x70);
static_assert(offsetof(UParticleModuleSubUVSelect, SubImageSelect) == 0x54);
static_assert(offsetof(FFullSubUVPayload, RandomImageTime) == 0);
static_assert(offsetof(FFullSubUVPayload, ImageHVInterp_UVOffset) == 4);
static_assert(offsetof(FFullSubUVPayload, Image2HV_UV2Offset) == 0x10);
#endif

namespace UE3::RetailEngine
{
UClass* StaticClassParticleModuleSubUVBase() { return UParticleModuleSubUVBase::StaticClass(); }
UClass* StaticClassParticleModuleSubUV() { return UParticleModuleSubUV::StaticClass(); }
UClass* StaticClassParticleModuleSubUVDirect() { return UParticleModuleSubUVDirect::StaticClass(); }
UClass* StaticClassParticleModuleSubUVSelect() { return UParticleModuleSubUVSelect::StaticClass(); }
}
#endif
