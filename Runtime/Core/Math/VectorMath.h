#pragma once

#include <xmmintrin.h>

namespace UE3::Core
{
inline float ReciprocalSquareRoot(float SizeSquared)
{
    const float Estimate = _mm_cvtss_f32(_mm_rsqrt_ss(_mm_set_ss(SizeSquared)));
    return (3.0f - (Estimate * SizeSquared) * Estimate) * (Estimate * 0.5f);
}
}
