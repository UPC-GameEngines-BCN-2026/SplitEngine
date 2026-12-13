#pragma once

#include <memory>
#include <list>

#include <Modules/Module.h>
#include <Input/Input.h>

#include <Utility/SelectionManager.h>
#include <Utility/RenderSettings.h>
#include <Utility/EditorSettings.h>

/*Engine should not include Editor classes*/ #include <../Editor/Windows/WindowsManagerSystem.h>
/*Engine should not include Editor classes*/ #include <../Editor/Windows/SceneWindow.h>
/*Engine should not include Editor classes*/ #include <../Editor/Windows/GameWindow.h>

#include <Scene/SceneManager.h>
#include "WindowModule.h"
#include "ResourceModule.h"
#include "EditorModule.h"
#include <Resources/ResourceManager.h>
#include "RenderModule.h"
#include "ScriptModule.h"
#include <Utility/BackgroundTask.h>

class Engine
{
public:

	static Engine& Get()
	{
		static Engine instance;
		return instance;
	}

	template<typename T, typename... Args>
	std::shared_ptr<T> AddModule(Args&&... args)
	{
		auto module = std::make_shared<T>(std::forward<Args>(args)...);
		moduleList.push_back(module);
		return module;
	}

	bool Create();
	bool Awake();
	bool Start();
	bool Update();
	bool CleanUp();

	void QuitEngine() { quitEngine = true; }
	bool GetEditorMode() const { return EDITOR_MODE; }
	void SaveEditorSettings() const;

	int GetEngineVersion() const { return ENGINE_VERSION; }

private:
	// Private constructor to prevent instantiation
	Engine();
	Engine(const Engine&) = delete;
	Engine& operator=(const Engine&) = delete;

	void PrepareUpdate();
	void PreUpdate();
	void DoUpdate();
	void PostUpdate();
	void EndFrame();
	void FinishUpdate();

	bool LoadSettings();

	void SetupFileSystem();
	void SyncLibrary();

public:

	enum EngineState
	{
		CREATE = 1,
		AWAKE,
		START,
		LOOP,
		CLEAN,
		FAIL,
		EXIT
	};

	std::shared_ptr<WindowModule> windowModule;
	std::shared_ptr<RenderModule> renderModule;
	std::shared_ptr<Input> input;
	std::shared_ptr<ResourceModule> resourceModule;
	std::shared_ptr<EditorModule> editorModule;
	std::shared_ptr<ScriptModule> scriptModule;
	std::shared_ptr<SceneManager> sceneManager;
	std::shared_ptr<WindowsManagerSystem> windowsManagerSystem;
	std::shared_ptr<ResourceManager> resourceManagerSystem;

	int targetFrameRate = 60;
	RenderSettings renderSettings;
	EditorSettings editorSettings;

private:
	std::list<std::shared_ptr<Module>> moduleList;

	int SCREEN_WIDTH;
	int SCREEN_HEIGHT;
	bool EDITOR_MODE;

	const int ENGINE_VERSION = 001;

	GameWindow* gameWindow = nullptr;
	SDL_Window* window = nullptr;
	SDL_GLContext glContext;

	bool showDemoWindow = false;

	bool quitEngine = false;

	BackgroundTask syncTask;

};