#pragma once

namespace UnFbx
{
	UBOOL WriteStaticMesh(FArchive& Destination, UStaticMesh& Mesh, INT LODIndex, INT UVChannel, FFeedbackContext& Warn);
	UBOOL WriteSkeletalMesh(FArchive& Destination, const USkeletalMesh& Mesh, FFeedbackContext& Warn);
}
