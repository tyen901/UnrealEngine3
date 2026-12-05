#include "RetailEditorFrame.h"
#include "Cascade.h"

namespace
{
const INT EmitterWidth = 180;
const INT EmitterHeadHeight = 60;
const INT ModuleHeight = 40;

struct HCascadeEmitterProxy : public HHitProxy
{
	DECLARE_HIT_PROXY(HCascadeEmitterProxy,HHitProxy);

	explicit HCascadeEmitterProxy(UParticleEmitter* InEmitter)
		: HHitProxy(HPP_UI), Emitter(InEmitter)
	{
	}

	UParticleEmitter* Emitter;
};
IMPLEMENT_HIT_PROXY(HCascadeEmitterProxy,HHitProxy);

struct HCascadeModuleProxy : public HHitProxy
{
	DECLARE_HIT_PROXY(HCascadeModuleProxy,HHitProxy);

	HCascadeModuleProxy(UParticleEmitter* InEmitter, UParticleModule* InModule)
		: HHitProxy(HPP_UI), Emitter(InEmitter), Module(InModule)
	{
	}

	UParticleEmitter* Emitter;
	UParticleModule* Module;
};
IMPLEMENT_HIT_PROXY(HCascadeModuleProxy,HHitProxy);

void DrawEntry(FCanvas* Canvas, INT X, INT Y, INT Height, const FColor& Color,
	const TCHAR* Title, UParticleEmitter* Emitter, UParticleModule* Module)
{
	if (Canvas->IsHitTesting())
	{
		Canvas->SetHitProxy(Module ? static_cast<HHitProxy*>(new HCascadeModuleProxy(Emitter, Module))
			: static_cast<HHitProxy*>(new HCascadeEmitterProxy(Emitter)));
	}
	DrawTile(Canvas, X, Y, EmitterWidth - 1, Height - 1, 0, 0, 1, 1, Color);
	if (Canvas->IsHitTesting())
	{
		Canvas->SetHitProxy(NULL);
	}
	else
	{
		DrawString(Canvas, X + 5, Y + 5, Title, GEngine->SmallFont, FColor(0, 0, 0));
	}
}
}

void FCascadeEmitterEdViewportClient::Draw(FViewport* Viewport, FCanvas* Canvas)
{
	UCascadeOptions& Options = *Cascade->EditorOptions;
	const INT EntryHeight = Options.bUseSlimCascadeDraw ? Max(Options.SlimCascadeDrawHeight, 20) : ModuleHeight;
	Clear(Canvas, Canvas->IsHitTesting() ? FLinearColor::White : FLinearColor(Options.Empty_Background));

	for (INT Index = 0; Index < Cascade->PartSys->Emitters.Num(); ++Index)
	{
		UParticleEmitter* Emitter = Cascade->PartSys->Emitters(Index);
		if (!Emitter)
		{
			continue;
		}

		const INT X = Index * EmitterWidth;
		DrawEntry(Canvas, X, 0, EmitterHeadHeight,
			Cascade->SelectedEmitter == Emitter ? Options.Emitter_Selected : Options.Emitter_Unselected,
			*Emitter->GetEmitterName().ToString(), Emitter, NULL);

		UParticleLODLevel* Level = Emitter->GetLODLevel(Cascade->PartSys->EditorLODSetting);
		if (!Level)
		{
			continue;
		}
		INT Y = EmitterHeadHeight;
		const auto DrawModule = [&](UParticleModule* Module, const FColor& Normal, const FColor& Selected)
		{
			if (Module)
			{
				DrawEntry(Canvas, X, Y, EntryHeight, Cascade->SelectedModule == Module ? Selected : Normal,
					*Module->GetClass()->GetDescription(), Emitter, Module);
				Y += EntryHeight;
			}
		};
		DrawModule(Level->TypeDataModule, Options.ModuleColor_TypeData_Unselected, Options.ModuleColor_TypeData_Selected);
		DrawModule(Level->RequiredModule, Options.ModuleColor_Required_Unselected, Options.ModuleColor_Required_Selected);
		for (INT ModuleIndex = 0; ModuleIndex < Level->Modules.Num(); ++ModuleIndex)
		{
			DrawModule(Level->Modules(ModuleIndex), Options.ModuleColor_General_Unselected, Options.ModuleColor_General_Selected);
		}
	}
}

UBOOL FCascadeEmitterEdViewportClient::InputKey(FViewport* Viewport, INT, FName Key, EInputEvent Event, FLOAT, UBOOL)
{
	if (Key != KEY_LeftMouseButton || Event != IE_Pressed)
	{
		return FALSE;
	}
	HHitProxy* Hit = Viewport->GetHitProxy(Viewport->GetMouseX(), Viewport->GetMouseY());
	if (Hit && Hit->IsA(HCascadeModuleProxy::StaticGetType()))
	{
		const HCascadeModuleProxy* ModuleHit = static_cast<const HCascadeModuleProxy*>(Hit);
		Cascade->Select(ModuleHit->Emitter, ModuleHit->Module);
	}
	else if (Hit && Hit->IsA(HCascadeEmitterProxy::StaticGetType()))
	{
		Cascade->Select(static_cast<const HCascadeEmitterProxy*>(Hit)->Emitter, NULL);
	}
	else
	{
		Cascade->Select(NULL, NULL);
	}
	return TRUE;
}
