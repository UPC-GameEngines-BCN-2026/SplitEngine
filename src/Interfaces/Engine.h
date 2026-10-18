#pragma once

#include <memory>
#include <list>

#include <Interfaces/Module.h>
#include <Input/Input.h>

#include <Utility/SelectionManager.h>
#include <Utility/RenderSettings.h>
#include <Utility/EditorSettings.h>

#include <Windows/WindowsManagerSystem.h>
#include <Windows/SceneWindow.h>
#include <Windows/GameWindow.h>

#include <Scene/SceneManager.h>

// Created but doesn't do anything yet
class Engine
{
public:

	// Static method to get the instance of the Engine class, following the singleton pattern
	static Engine& Engine::Get() {
		static Engine instance; // Guaranteed to be destroyed and instantiated on first use
		return instance;
	}

	// Add a module to the list
	void AddModule(std::shared_ptr<Module> module);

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

private:

	// Private constructor to prevent instantiation
	// Constructor
	Engine();

	// Delete copy constructor and assignment operator to prevent copying
	Engine(const Engine&) = delete;
	Engine& operator=(const Engine&) = delete;

	// Call modules before each loop iteration
	bool PrepareUpdate();

	// Call modules before each loop iteration
	bool PreUpdate();

	// Call modules on each loop iteration
	void DoUpdate();

	// Call modules after each loop iteration
	void PostUpdate();

	// Call modules before each loop iteration
	void FinishUpdate();

	// Load config file
	bool LoadJSON();

	std::list<std::shared_ptr<Module>> moduleList;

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
	std::shared_ptr<Input> input;
	std::shared_ptr<SceneManager> sceneManager;
	std::shared_ptr<WindowsManagerSystem> windowsManagerSystem;

	int targetFrameRate = 60;

private:
	RenderSettings renderSettings;
	EditorSettings editorSettings;

	int SCREEN_WIDTH;
	int SCREEN_HEIGHT;
	bool EDITOR_MODE;

	//SceneWindow sceneWindow;
	GameWindow* gameWindow = nullptr;
	SDL_Window* window = nullptr;
	SDL_GLContext glContext;

	bool showDemoWindow = false;
};