#pragma once

#include <chrono>
#include <string>

class ID {
public: 
	static uint64_t GetID() {
		using namespace std::chrono;
		milliseconds timestamp = duration_cast<milliseconds>(system_clock::now().time_since_epoch());
		return CombineIdAndTimestamp(++lastRuntimeId, timestamp.count());
	}

private:
	static uint64_t CombineIdAndTimestamp(uint64_t id, long long timestamp) {
		std::string combined = std::to_string(id) + std::to_string(timestamp);
		return std::stoull(combined);
	}

	static uint64_t lastRuntimeId;
};

uint64_t ID::lastRuntimeId = 0;