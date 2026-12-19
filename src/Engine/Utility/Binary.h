#pragma once

#include <fstream>
#include <type_traits>
#include <cstdint>
#include <cstring>

namespace Engine
{
    class Binary
    {
    public:

        template<typename T>
        static bool Write(std::ofstream& file, const T& value) {
            file.write(reinterpret_cast<const char*>(&value), sizeof(T));
            return file.good();
        }

        template<typename T>
        static bool Read(std::ifstream& file, T& value) {
            file.read(reinterpret_cast<char*>(&value), sizeof(T));
            return file.good();
        }

        template<typename T>
        static bool WriteArray(std::ofstream& file, const T* data, size_t count) {
            if (count == 0) return true;
            if (!data) return false;
            file.write(reinterpret_cast<const char*>(data), sizeof(T) * count);
            return file.good();
        }

        template<typename T>
        static bool ReadArray(std::ifstream& file, T* data, size_t count) {
            if (count == 0) return true;
            if (!data) return false;
            file.read(reinterpret_cast<char*>(data), sizeof(T) * count);
            return file.good();
        }
    };
}