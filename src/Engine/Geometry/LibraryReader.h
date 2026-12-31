#pragma once
#include <memory>
#include <string>
#include <Geometry/LibraryFormat.h>
#include <Geometry/Model.h>
#include <Geometry/Mesh.h>
#include <Audio/AudioClip.h>
#include <Components/SubComponents/Texture.h>

namespace Engine
{
	class LibraryReader
	{
	public:
		static std::shared_ptr<Model> DeserializeModel(const std::string& path);
		static std::shared_ptr<Mesh> DeserializeMesh(const std::string& path);
		static bool ReadMeshFile(const std::string& path, MeshData& out);
		static std::shared_ptr<Texture> DeserializeTexture(const std::string& path);
		static std::shared_ptr<AudioClip> DeserializeAudio(const std::string& path);
	};
}
