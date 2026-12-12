#pragma once

#include "UnFbxSourceData.h"
#include <cmath>

namespace UnFbx
{
inline bool ApplySourceParentScale(ufbx_transform& Local, const ufbx_matrix& World,
	const ufbx_matrix& ParentWorld, bool bApplyToTranslation, bool bIgnoreScaleX = false)
{
	const double ScaleTolerance = 0.000001;
	const ufbx_vec3 ParentScale = ufbx_matrix_to_transform(&ParentWorld).scale;
	const bool bScaled = (!bIgnoreScaleX && std::fabs(ParentScale.x - 1) > ScaleTolerance) ||
		std::fabs(ParentScale.y - 1) > ScaleTolerance || std::fabs(ParentScale.z - 1) > ScaleTolerance;
	if (bScaled && bApplyToTranslation)
	{
		ufbx_transform ScaleTransform = ufbx_identity_transform;
		ScaleTransform.scale = ufbx_matrix_to_transform(&World).scale;
		const ufbx_matrix WorldScale = ufbx_transform_to_matrix(&ScaleTransform);
		const ufbx_matrix InvWorldScale = ufbx_matrix_invert(&WorldScale);
		const ufbx_matrix WorldWithoutScale = ufbx_matrix_mul(&World, &InvWorldScale);
		const ufbx_matrix InverseBasis = ufbx_matrix_invert(&WorldWithoutScale);
		ScaleTransform.scale = ParentScale;
		const ufbx_matrix Parent = ufbx_transform_to_matrix(&ScaleTransform);
		const ufbx_matrix Correction = ufbx_matrix_mul(&InverseBasis, &Parent);
		const ufbx_vec3 LocalScale = ufbx_matrix_to_transform(&Correction).scale;
		Local.translation.x *= LocalScale.x;
		Local.translation.y *= LocalScale.y;
		Local.translation.z *= LocalScale.z;
	}
	return bScaled;
}
}
