#include "AssetModule.h"
#include <Utility/MainThread.h>
#include <Components/SubComponents/TextureManager.h>
#include <il.h>
#include <ilu.h>

void AssetModule::Init()
{
	ilInit();
	iluInit();
}

void AssetModule::Destroy()
{
	MainThread::ClearTasks();
	TextureManager::Clear();
}
