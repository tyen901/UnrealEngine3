#pragma once

struct ufbx_scene;
struct ufbx_error;
struct FbxSceneInfo;

namespace UnFbx
{
enum class ESourceMeshKind
{
	Invalid,
	Static,
	Deformed,
};

enum class ESceneContent
{
	MetadataOnly,
	Full,
};

class FSourceScene
{
public:
	FSourceScene() = default;
	~FSourceScene();

	FSourceScene(const FSourceScene&) = delete;
	FSourceScene& operator=(const FSourceScene&) = delete;

	bool Load(const char* Utf8Filename, ESceneContent Content, ufbx_error* OutError = nullptr);
	void Reset();

	const ufbx_scene* Get() const { return Scene; }

private:
	ufbx_scene* Scene = nullptr;
};

ESourceMeshKind DetectSourceMesh(const char* Utf8Filename);
void DescribeSourceScene(const FSourceScene& Source, FbxSceneInfo& Info);
}
