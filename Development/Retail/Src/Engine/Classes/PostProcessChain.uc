class PostProcessChain extends Object
	native;

var array<PostProcessEffect> Effects;

final function PostProcessEffect FindPostProcessEffect(name EffectName)
{
	local int Idx;

	Idx = 0;
	J0x07:
	if(Idx < Effects.Length)
	{
		if((Effects[Idx] != none) && Effects[Idx].EffectName == EffectName)
		{
			return Effects[Idx];
		}
		Idx++;
		goto J0x07;
	}
	return none;
}
