#include "ShaderManager.h"
#include <Utility/MainThread.h>
#include <Components/SubComponents/TextureManager.h>
#include <il.h>
#include <ilu.h>

namespace Engine
{
	void ShaderManager::Init()
	{
		ilInit();
		iluInit();
	}

	void ShaderManager::Destroy()
	{
		MainThread::ClearTasks();
		TextureManager::Clear();
	}
}
