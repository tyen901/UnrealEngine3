#pragma once

FORCEINLINE FLOAT GetDistributionRandomFraction(FRandomStream* RandomStream)
{
#if UE3_RETAIL_NATIVE_LOOKUP
	return appSRand();
#else
	return DIST_GET_RANDOM_VALUE(RandomStream);
#endif
}
