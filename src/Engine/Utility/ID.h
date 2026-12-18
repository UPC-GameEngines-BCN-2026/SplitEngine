#pragma once
#include <atomic>
#include <cstdint>

#define PCG_LITTLE_ENDIAN 1
#include "UUID/pcg_random.hpp"
#include <random>

using UID = uint64_t;

namespace Engine
{
	class ID
	{
	public:
		static inline UID GetID()
		{
			pcg64 rng(std::random_device{}());
			return rng();
		}
	};
}