#include "ShaderManager.h"
#include <Utility/MainThread.h>
#include <Components/SubComponents/TextureManager.h>

namespace Engine
{
	void ShaderManager::Init()
	{
	}

	void ShaderManager::Destroy()
	{
		MainThread::ClearTasks();
		TextureManager::Clear();
	}
}
