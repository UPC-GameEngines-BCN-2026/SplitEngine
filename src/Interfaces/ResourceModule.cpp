#include <il.h>
#include <ilu.h>
#include "ResourceModule.h"
#include <Windows/Config.h>
#include <Utility/ShaderUtils.h>
#include <Utility/MainThread.h>
#include <Components/SubComponents/TextureManager.h>

bool ResourceModule::Init()
{
    ilInit();
    iluInit();

    Config::shaderProgram = LoadShaderProgram("Assets/Shaders/Source.vert", "Assets/Shaders/Source.frag");
    Config::spriteShaderProgram = LoadShaderProgram("Assets/Shaders/Sprite.vert", "Assets/Shaders/Sprite.frag");
    Config::meshShaderProgram = LoadShaderProgram("Assets/Shaders/Mesh.vert", "Assets/Shaders/Mesh.frag");
    Config::normalsShaderProgram = LoadShaderProgram("Assets/Shaders/Normals.vert", "Assets/Shaders/Normals.frag", "Assets/Shaders/Normals.geom");

    return true;
}

void ResourceModule::Destroy()
{
    // Clears all the tasks
    MainThread::ClearTasks();
    TextureManager::Clear();

    glDeleteProgram(Config::shaderProgram);
    glDeleteProgram(Config::spriteShaderProgram);
    glDeleteProgram(Config::meshShaderProgram);
    glDeleteProgram(Config::normalsShaderProgram);
}
