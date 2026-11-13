#pragma once

#include <string>
#include <Utility/Json.h>

enum MetaType {
	GENERAL = 0,
	MODEL = 1,
	MATERIAL = 2
};

class Meta {
public:
	MetaType type = GENERAL;
	std::string libPath = "";
	int version = 1;
};

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Meta, type, libPath, version);
