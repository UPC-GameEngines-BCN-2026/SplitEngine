#include "ImportableFormat.h"

namespace Engine
{
    const std::unordered_map<std::string, std::string> ImportableFormat::formats{
        { ".fbx", ".model" }
    };
}