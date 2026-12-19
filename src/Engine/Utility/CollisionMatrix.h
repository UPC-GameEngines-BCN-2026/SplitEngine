#pragma once

#include <vector>
#include <unordered_map>
#include <cstdint>

namespace Engine
{
    class CollisionMatrix {
    public:
        static CollisionMatrix& Get()
        {
            static CollisionMatrix instance;
            return instance;
        }

        void AddLayer(uint64_t id) {
            uint32_t slot;
            if (!freeSlots.empty()) {
                slot = freeSlots.back();
                freeSlots.pop_back();
            }
            else {
                slot = capacity++;
                Grow();
            }
            slotOf[id] = slot;

            for (auto& [otherId, otherSlot] : slotOf) {
                Set(slot, otherSlot, true);
            }
        }

        void RemoveLayer(uint64_t id) {
            auto it = slotOf.find(id);
            if (it == slotOf.end()) return;
            uint32_t slot = it->second;
            for (uint32_t i = 0; i < capacity; ++i) Set(slot, i, false);
            freeSlots.push_back(slot);
            slotOf.erase(it);
        }

        bool CanCollide(uint64_t idA, uint64_t idB) const {
            auto ia = slotOf.find(idA);
            auto ib = slotOf.find(idB);
            if (ia == slotOf.end() || ib == slotOf.end()) return false;
            return bits[ia->second * capacity + ib->second];
        }

        void SetCollide(uint64_t idA, uint64_t idB, bool canCollide) {
            auto ia = slotOf.find(idA);
            auto ib = slotOf.find(idB);
            if (ia == slotOf.end() || ib == slotOf.end()) return;
            Set(ia->second, ib->second, canCollide);
        }

        void SetAllCollisions(bool canCollide) {
            for (int i = 0; i < bits.size(); ++i) bits[i] = canCollide;
        }

    private:
        void Set(uint32_t i, uint32_t j, bool canCollide) {
            bits[i * capacity + j] = canCollide;
            bits[j * capacity + i] = canCollide;
        }

        void Grow() {
            uint32_t oldCap = capacity - 1;
            std::vector<bool> newBits(capacity * capacity, 0);
            for (uint32_t i = 0; i < oldCap; ++i)
                for (uint32_t j = 0; j < oldCap; ++j)
                    newBits[i * capacity + j] = bits[i * oldCap + j];
            bits = std::move(newBits);
        }

        std::unordered_map<uint64_t, uint32_t> slotOf;
        std::vector<uint32_t> freeSlots;
        std::vector<bool> bits;
        uint32_t capacity = 0;
    };
}