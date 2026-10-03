#pragma once

#include <cstdint>
#include <map>
#include <string>
#include <vector>
#include <algorithm>
#include <utility>

#include "Utility/ID.h"

class LayerManager
{
public:
    static constexpr uint64_t DefaultID = 0;
    static constexpr uint64_t CameraID = 1;
    static constexpr uint64_t UIID = 2;

    static LayerManager& Get()
    {
        static LayerManager instance;
        return instance;
    }

    uint64_t AddLayer(const std::string& layer)
    {
        uint64_t id;
        do { id = ID::GetID(); } while (layers.find(id) != layers.end());
        layers[id] = layer;
        order.push_back(id);
        return id;
    }

    std::string* GetLayer(uint64_t id)
    {
        auto it = layers.find(id);
        return it != layers.end() ? &it->second : nullptr;
    }

    std::string GetLayer(uint64_t id) const
    {
        auto it = layers.find(id);
        return it != layers.end() ? it->second : "";
    }

    uint64_t GetLayerId(const std::string& name) const
    {
        for (const auto& [id, layer] : layers)
            if (layer == name)
                return id;

        return 0;
    }

    std::map<uint64_t, std::string>& GetLayers()
    {
        return layers;
    }

    const std::map<uint64_t, std::string>& GetLayers() const
    {
        return layers;
    }

    const std::vector<uint64_t>& GetOrder() const
    {
        return order;
    }

    void MoveLayerUp(uint64_t id)
    {
        auto it = std::find(order.begin(), order.end(), id);
        if (it == order.end() || it == order.begin()) return;
        std::iter_swap(it, it - 1);
    }

    void MoveLayerDown(uint64_t id)
    {
        auto it = std::find(order.begin(), order.end(), id);
        if (it == order.end() || it + 1 == order.end()) return;
        std::iter_swap(it, it + 1);
    }

    void RemoveLayer(uint64_t id)
    {
        layers.erase(id);
        order.erase(std::remove(order.begin(), order.end(), id), order.end());
    }

    bool IsDefault(uint64_t id) const
    {
        return id == DefaultID || id == CameraID || id == UIID;
    }

private:
    LayerManager() {
        layers[DefaultID] = "Default";
        layers[CameraID] = "Camera";
        layers[UIID] = "UI";

        order.push_back(DefaultID);
        order.push_back(CameraID);
        order.push_back(UIID);
    }

    std::map<uint64_t, std::string> layers;
    std::vector<uint64_t> order;
};