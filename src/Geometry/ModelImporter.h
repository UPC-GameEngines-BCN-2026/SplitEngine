#pragma once

#include <memory>
#include <string>

#include "Model.h"

class ModelImporter
{
public:
	static std::shared_ptr<Model> Load(const std::string& path);

private:

};