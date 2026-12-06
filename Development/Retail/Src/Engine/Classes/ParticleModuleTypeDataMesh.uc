class ParticleModuleTypeDataMesh extends ParticleModuleTypeDataBase
	native
	editinlinenew
	hidecategories(Object);

enum EMeshScreenAlignment
{
	PSMA_MeshFaceCameraWithRoll,
	PSMA_MeshFaceCameraWithSpin,
	PSMA_MeshFaceCameraWithLockedAxis
};

var(Mesh) StaticMesh Mesh;
var(Mesh) bool CastShadows;
var(Mesh) bool DoCollisions;
var(Mesh) bool bOverrideMaterial;
var(Mesh) ParticleModuleTypeDataMesh.EMeshScreenAlignment MeshAlignment;
