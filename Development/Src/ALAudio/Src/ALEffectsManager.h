#pragma once

class FALEffectsManager final : public FAudioEffectsManager
{
public:
	FALEffectsManager( UALAudioDevice& Device, const TArray<FSoundSource*>& Sources );
	~FALEffectsManager() override;

	void SetReverbEffectParameters( const FAudioReverbEffect& Reverb ) override;
	void SetEQEffectParameters( const FAudioEQEffect& EQ ) override;
	void* UpdateEffect( FSoundSource* Source ) override;

private:
	static const INT MaxAuxiliarySlots = 8;
	ALCint MaxAuxiliarySends;
	INT NumAuxiliarySlots;
	ALuint AuxiliarySlots[MaxAuxiliarySlots];
	ALuint ReverbEffect;
	ALuint EqualizerEffect;
};
