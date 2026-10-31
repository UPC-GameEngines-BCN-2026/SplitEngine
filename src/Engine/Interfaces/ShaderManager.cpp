#include "ShaderManager.h"
#include <il.h>
#include <ilu.h>
#include <Utility/ShaderUtils.h>
/*Engine should not include Editor classes*/ #include <../Editor/Windows/Config.h>
#include <Utility/MainThread.h>
#include <Components/SubComponents/TextureManager.h>

void ShaderManager::Init()
{
    ilInit();
    iluInit();

    Config::shaderProgram = LoadShaderProgram("Assets/Shaders/Source.vert", "Assets/Shaders/Source.frag");
    Config::spriteShaderProgram = LoadShaderProgram("Assets/Shaders/Sprite.vert", "Assets/Shaders/Sprite.frag");
    Config::meshShaderProgram = LoadShaderProgram("Assets/Shaders/Mesh.vert", "Assets/Shaders/Mesh.frag");
    Config::normalsShaderProgram = LoadShaderProgram("Assets/Shaders/Normals.vert", "Assets/Shaders/Normals.frag", "Assets/Shaders/Normals.geom");
    Config::colorShaderProgram = LoadShaderProgram("Assets/Shaders/Color.vert", "Assets/Shaders/Color.frag");
    Config::gridShaderProgram = LoadShaderProgram("Assets/Shaders/Grid.vert", "Assets/Shaders/Grid.frag");
}

void ShaderManager::Destroy()
{
    // Clears all the tasks
    MainThread::ClearTasks();
    TextureManager::Clear();

    glDeleteProgram(Config::shaderProgram);
    glDeleteProgram(Config::spriteShaderProgram);
    glDeleteProgram(Config::meshShaderProgram);
    glDeleteProgram(Config::normalsShaderProgram);
    glDeleteProgram(Config::gridShaderProgram);
}
