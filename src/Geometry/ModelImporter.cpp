#include "ModelImporter.h"
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

Assimp::Importer importer;

std::shared_ptr<Model> ModelImporter::Load(const std::string& path)
{
    return std::shared_ptr<Model>();
}
