#pragma once

#include <string>
#include <Utility/Json.h>
#include <random>

enum MetaType {
	GENERAL = 0,
	MODEL = 1,
	MATERIAL = 2
};

class Meta 
{
public:
	MetaType type = GENERAL;
	std::string guid = "";
	std::string libPath = "";
	int version = 1;
	uint64_t sourceSize = 0;   // Size of the fbx to import
	int64_t  sourceTime = 0;   // Date of the fbx to import
};

inline std::string GenerateGuid()
{
	static std::random_device rd;
	uint64_t v = (uint64_t(rd()) << 32) | rd();
	char buf[17];
	std::snprintf(buf, sizeof(buf), "%016llx", (unsigned long long)v);
	return buf;
}

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Meta, type, guid, libPath, version, sourceSize, sourceTime);