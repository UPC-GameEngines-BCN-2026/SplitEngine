#pragma once

#include <memory>
#include <list>
#include <Input/Input.h>
#include <Utility/Timer.h>
#include <Utility/PerfTimer.h>
#include <Scene/SceneManager.h>

// Created but doesn't do anything yet
class Engine
{
public:

	// Public method to get the instance of the Singleton
	static Engine& GetInstance();

	//	
	void AddModule(std::shared_ptr<Module> module);

	// Called before render is available
	void Awake();

	// Called before the first frame
	void Start();

	// Called each loop iteration
	void Update();

	// Called before quitting
	void CleanUp();

	float GetDt() const { return dt; }

private:

	// Private constructor to prevent instantiation
	// Constructor
	Engine();

	// Delete copy constructor and assignment operator to prevent copying
	Engine(const Engine&) = delete;
	Engine& operator=(const Engine&) = delete;

	// Call modules before each loop iteration
	void PrepareUpdate();

	// Call modules before each loop iteration
	void FinishUpdate();

	// Call modules before each loop iteration
	void PreUpdate();

	// Call modules on each loop iteration
	void DoUpdate();

	// Call modules after each loop iteration
	void PostUpdate();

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

	int targetFrameRate = 60;

private:
	// Delta time
	float dt;

	//Frames since startup
	int frames;

	// Calculate timing measures
	// required variables are provided:
	Timer startupTime;
	PerfTimer frameTime;
	PerfTimer lastSecFrameTime;

	int frameCount = 0;
	int framesPerSecond = 0;
	int lastSecFrameCount = 0;

	float averageFps = 0.0f;
	int secondsSinceStartup = 0;
};