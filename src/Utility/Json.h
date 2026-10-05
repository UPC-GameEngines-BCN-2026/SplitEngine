#pragma once

#include <nlohmann/json.hpp>
#include <fstream>
#include <iostream>

/*
	Register the serializable classes here.
	For each serializable class call the macro NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT
	The first parameter should be the class name, and the rest of parameters should be the field names that should be serialized.
	For example:
	NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(class Person, name, age, eyeColor);
*/
// -------------------------------- Serialization registry --------------------------------
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(class Config, targetFrameRate);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(class RenderSettings, screenWidth, screenHeight);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(class EditorSettings, editorMode);
// ----------------------------------------------------------------------------------------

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