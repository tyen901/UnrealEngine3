#include "GameFramework.h"
#include "EngineParticleClasses.h"

void AGameBreakableActor::execGetOffsetToWorld(FFrame& Stack, RESULT_DECL)
{
	P_GET_STRUCT(FVector, Offset);
	P_FINISH;
	*static_cast<FVector*>(Result) = GetOffsetToWorld(Offset);
}

void AGameBreakableActor::execSetParticlesLighting(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(AEmitter, Emit);
	P_FINISH;
	SetParticlesLighting(Emit);
}

FVector AGameBreakableActor::GetOffsetToWorld(FVector Offset)
{
	const FMatrix ActorToWorld = LocalToWorld();
	return (ActorToWorld.GetAxis(0) * Offset.X + ActorToWorld.GetAxis(2) * Offset.Z)
		+ ActorToWorld.GetAxis(1) * Offset.Y;
}

void AGameBreakableActor::SetParticlesLighting(AEmitter* Emit)
{
	UParticleSystemComponent* Particles = Emit->ParticleSystemComponent;
	Particles->bAcceptsLights = bParticlesAcceptLights;
	Particles->bAcceptsDynamicLights = bParticlesAcceptDynamicLights;
	ParticleLightingChannels.bInitialized = TRUE;
	Particles->LightingChannels = ParticleLightingChannels;
}
