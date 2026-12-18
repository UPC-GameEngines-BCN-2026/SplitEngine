#pragma once

#include <cstdint>
#include <map>
#include <string>
#include <vector>
#include <algorithm>
#include <utility>

#include "Utility/ID.h"

namespace Engine
{
    class TagManager
    {
    public:
        static constexpr uint64_t NoneID = 0;

        static TagManager& Get()
        {
            static TagManager instance;
            return instance;
        }

        uint64_t AddTag(const std::string& tag)
        {
            uint64_t id;
            do { id = ID::GetID(); } while (tags.find(id) != tags.end());
            tags[id] = tag;
            order.push_back(id);
            return id;
        }

        std::string* GetTag(uint64_t id)
        {
            auto it = tags.find(id);
            return it != tags.end() ? &it->second : nullptr;
        }

        std::string GetTag(uint64_t id) const
        {
            auto it = tags.find(id);
            return it != tags.end() ? it->second : "";
        }

        uint64_t GetTagId(const std::string& name) const
        {
            for (const auto& [id, tag] : tags)
                if (tag == name)
                    return id;

            return -1;
        }

        std::map<uint64_t, std::string>& GetTags()
        {
            return tags;
        }

        const std::map<uint64_t, std::string>& GetTags() const
        {
            return tags;
        }

        const std::vector<uint64_t>& GetOrder() const
        {
            return order;
        }

        void MoveTagUp(uint64_t id)
        {
            auto it = std::find(order.begin(), order.end(), id);
            if (it == order.end() || it == order.begin()) return;
            std::iter_swap(it, it - 1);
        }

        void MoveTagDown(uint64_t id)
        {
            auto it = std::find(order.begin(), order.end(), id);
            if (it == order.end() || it + 1 == order.end()) return;
            std::iter_swap(it, it + 1);
        }

        void RemoveTag(uint64_t id)
        {
            tags.erase(id);
            order.erase(std::remove(order.begin(), order.end(), id), order.end());
        }

        bool IsDefault(uint64_t id) const
        {
            return id == NoneID;
        }

    private:
        TagManager() {
            tags[NoneID] = "None";
            order.push_back(NoneID);
        }

        std::map<uint64_t, std::string> tags;
        std::vector<uint64_t> order;
    };
}