#pragma once
#include <vector>

class Time
{
public:
	Time();

	static void Init();
	static void BeginFrame();
	static void EndFrame();

public:
	static inline float deltaTime = 0.0f;
	static inline float unscaledDeltaTime = 0.0f;
	static inline float timeScale = 1.0f;
	static inline float time = 0.0f;
	static inline float unscaledTime = 0.0f;
	static inline uint64_t frameCount = 0;

	static inline int targetFrameRate = 60;
	static inline int fps = 0;
	static inline float maxDeltaTime = 0.1f;

	static inline std::vector<float> fps_log;
	static inline std::vector<float> ms_log;
	static constexpr size_t LOG_SIZE = 120;

private:
	static inline uint64_t lastCounter = 0;
	static inline uint64_t frameStart = 0;
};