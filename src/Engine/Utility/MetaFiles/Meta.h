#pragma once

#include <string>
#include <Utility/Json.h>

class Meta {
public:
	std::string libPath = "";
	int version = 1;
};

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Meta, libPath);
