#pragma once
#include <atomic>
#include <cstdint>

class ID 
{
public:
	static inline uint64_t GetID() { return Counter()++; }

	// Call this for every id written from the json
	static inline void Reserve(uint64_t loadedId)
	{
		if (loadedId >= Counter()) Counter() = loadedId + 1;
	}

private:
	static inline std::atomic<uint64_t>& Counter()
	{
		static std::atomic<uint64_t> next{ 1 }; // Use atomic to ensure no more next id is generated than the one that was loaded from the json
		return next;
	}
};