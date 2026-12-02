#pragma once

#include <memory>
#include <list>

#include <Interfaces/Module.h>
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

// Created but doesn't do anything yet
class Engine
{
public:

	// Static method to get the instance of the Engine class, following the singleton pattern
	static Engine& Get()
	{
		static Engine instance;
		return instance;
	}

	// Add a module to the list
	template<typename T, typename... Args>
	std::shared_ptr<T> AddModule(Args&&... args)
	{
		auto module = std::make_shared<T>(std::forward<Args>(args)...);
		moduleList.push_back(module);
		return module;
	}

	// Called to set up the engine
	bool Create();

	// Called before render is available
	bool Awake();

	// Called before the first frame
	bool Start();

	// Called each loop iteration
	bool Update();

	// Called before quitting
	bool CleanUp();

	void QuitEngine() { quitEngine = true; }
	bool GetEditorMode() const { return EDITOR_MODE; }

	int GetEngineVersion() const { return ENGINE_VERSION; }

private:
	// Private constructor to prevent instantiation
	Engine();
	Engine(const Engine&) = delete;
	Engine& operator=(const Engine&) = delete;

	// Call modules before each loop iteration
	void PrepareUpdate();

	// Call modules before each loop iteration
	void PreUpdate();

	// Call modules on each loop iteration
	void DoUpdate();

	// Call modules after each loop iteration
	void PostUpdate();

	// Call modules 
	void EndFrame();

	// Call modules before each loop iteration
	void FinishUpdate();

	// Load settings file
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

	// Modules
	std::shared_ptr<WindowModule> windowModule;
	std::shared_ptr<Input> input;
	std::shared_ptr<ResourceModule> resourceModule;
	std::shared_ptr<EditorModule> editorModule;
	std::shared_ptr<SceneManager> sceneManager;
	std::shared_ptr<WindowsManagerSystem> windowsManagerSystem;
	std::shared_ptr<ResourceManager> resourceManagerSystem;

	int targetFrameRate = 60;

private:
	std::list<std::shared_ptr<Module>> moduleList;

	RenderSettings renderSettings;
	EditorSettings editorSettings;

	int SCREEN_WIDTH;
	int SCREEN_HEIGHT;
	bool EDITOR_MODE;

	const int ENGINE_VERSION = 001;

	//SceneWindow sceneWindow;
	GameWindow* gameWindow = nullptr;
	SDL_Window* window = nullptr;
	SDL_GLContext glContext;

	bool showDemoWindow = false;

	bool quitEngine = false;
};