#include "ImportableFormat.h"

const std::unordered_map<std::string, std::string> ImportableFormat::formats{
    { ".fbx", ".sem" }, // sem: Split Engine Mesh
    { ".png", ".set" }, // set: Split Engine Texture
    { ".dds", ".set" }  // set: Split Engine Texture
};