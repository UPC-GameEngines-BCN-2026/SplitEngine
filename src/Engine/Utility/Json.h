#pragma once

#include <nlohmann/json.hpp>
#include <fstream>
#include <iostream>

/*
	Register the serializable classes here.
	For each serializable class call the macro NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT
	The first parameter should be the class name, and the rest of parameters should be the field names that should be serialized.
	For example:
	
	NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Person, name, age, eyeColor);

	It is recommended to add a partial definition here, to not have to include the target classes, to avoid circular references.
	For example:

	NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(class Person, name, age, eyeColor);

	-------------------------------------------------------------------------------------------------------------------------------------

	If private fields need to be serialized, the NLOHMANN_DEFINE_TYPE_INTRUSIVE_WITH_DEFAULT macro should be called instead. 
	And it should be placed inside the class itself.
	For example:

	class Person {
	private:
		std::string name;
		uint64_t name;
		Color eyeColor;

		NLOHMANN_DEFINE_TYPE_INTRUSIVE_WITH_DEFAULT(Person, name, age, eyeColor);
	};

*/
// -------------------------------- Serialization registry --------------------------------
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(class Time, targetFrameRate);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(class RenderSettings, screenWidth, screenHeight);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(class EditorSettings, editorMode);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(class Matrix4x4, m);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(class ModelNode, name, transform, meshIndices, children);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(class Vector2, x, y);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(class Vector3, x, y, z);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(class Vector4, x, y, z, w);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(class Vertex, position, normal, uv, tangent);
//NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(class Mesh, vertices, indices, VAO, VBO, EBO, indexCount, materialIndex); on Mesh class as it needs private members
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(class Texture, id, path, width, height);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(class TextureSlot, path, texture);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(class Color, r, g, b, a);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(class Model, path, meshes, materials, node);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(class lTexture, diffuse, normal, metallic, roughness, ambient, emissive);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(class lMaterial, version, shader, baseColor, metallic, roughness, textures);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(class lMesh, mesh, material);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(class lModel, version, name, meshes);
// ----------------------------------------------------------------------------------------

namespace nlohmann {
	template <typename T>
	struct adl_serializer<std::shared_ptr<T>> {
		static void to_json(json& j, const std::shared_ptr<T>& ptr) {
			if (ptr) j = *ptr;
			else j = nullptr;
		}

		static void from_json(const json& j, std::shared_ptr<T>& ptr) {
			if (j.is_null()) ptr = nullptr;
			else ptr = std::make_shared<T>(j.get<T>());
		}
	};
}

using json = nlohmann::json;

class Json {
public:
	template<class T>
	static void Save(const char* path, T object);

	template<class T>
	static T Load(const char* path);

	static bool Exists(const char* path);
};

template<class T>
inline void Json::Save(const char* path, T object)
{
	json j = object;
	std::string s = j.dump();
	std::ofstream outFile;
	outFile.open(path, std::ofstream::trunc);
	outFile << s;
	outFile.close();
}

template<class T>
inline T Json::Load(const char* path)
{
	std::ifstream inFile;
	inFile.open(path, std::ofstream::in);
	if (!inFile.good() || inFile.fail()) return T();
	json js;
	inFile >> js;
	return js.get<T>();
}

inline bool Json::Exists(const char* path) {
	std::ifstream f(path);
	return f.good();
}