#pragma once
#include <string>
#include <glad/glad.h>
#include "Resources/Resource.h"
#include "Utility/FileSystem.h"
#include <unordered_set>
#include <functional>
#include <vector>

namespace Engine
{
	class Texture : public Resource
	{
	public:
		Texture(std::string name, std::string path) : Resource(name, path) {}
		//Texture(const Texture&) = delete; // Value access needed for import logic on FileManagerWindow.cpp
		Texture& operator=(const Texture&) = delete;

		void Release() override;
		void UpdateFrom(const Texture& other);

		using Decoder = std::function<bool(const std::string&, const TextureMeta&, std::vector<unsigned char>&, int&, int&)>;
		static void SetDecoder(Decoder dec) { decoder = std::move(dec); }
		static bool DecodeImage(const std::string& path, const TextureMeta& settings, std::vector<unsigned char>& pixels, int& width, int& height)
		{
			return decoder && decoder(path, settings, pixels, width, height);
		}
		bool Load(const std::string& path, const TextureMeta& settings = {});
		bool LoadRaw(int width, int height, unsigned char channels, const unsigned char* data, const TextureMeta& settings = {});
		void Destroy();

		void Bind(unsigned int unit = 0) const;
		static void Unbind(unsigned int unit = 0);

		bool IsValid() const { return id != 0; }
		GLuint GetID() const { return id; }

	private:
		void ApplySampling(const TextureMeta& settings);

	public:
		GLuint id = 0;
		int width = 0;
		int height = 0;
		unsigned char channels = 4;
		const static std::unordered_set<fs::path> textureExtensions;

	private:
		TextureMeta m_settings;
		inline static Decoder decoder;
	};
}