#ifndef UNISCOPE_EXAMPLE_GAME_ECS_COMPONENT_H
#define UNISCOPE_EXAMPLE_GAME_ECS_COMPONENT_H

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

namespace uniscope::game::ecs {

using ComponentTypeId = std::uint32_t;

// Returns a process-wide unique id for a component type. Implemented in
// World.cpp; the templated wrapper below caches one id per component type.
ComponentTypeId allocateComponentTypeId() noexcept;

template<typename T>
ComponentTypeId componentTypeId() noexcept {
    static const ComponentTypeId id = allocateComponentTypeId();
    return id;
}

// Type-erased view of a component store so World can remove an entity's
// components without knowing their concrete types.
class IComponentPool {
public:
    virtual ~IComponentPool() = default;

    virtual bool contains(std::uint32_t entityIndex) const = 0;
    virtual bool remove(std::uint32_t entityIndex) = 0;
    virtual void clear() = 0;
    virtual std::size_t size() const = 0;
};

// Dense component storage with an O(1) sparse index (sparse-set layout).
//
// Memory per stored entity: 4 bytes in the sparse array, 4 bytes in the dense
// entity list and sizeof(T) in the dense component array. That keeps a
// 1,000,000-tile world compact and makes iteration a linear walk over a
// contiguous array.
template<typename T>
class ComponentPool final : public IComponentPool {
public:
    static constexpr std::uint32_t kNone = 0xFFFFFFFFu;

    void reserve(std::size_t count) {
        denseEntityIndices_.reserve(count);
        denseComponents_.reserve(count);
    }

    // Makes the sparse index able to address `entityCapacity` entities up
    // front, so building a large world does not repeatedly reallocate it.
    void reserveEntityCapacity(std::size_t entityCapacity) {
        if (sparse_.size() < entityCapacity) {
            sparse_.resize(entityCapacity, kNone);
        }
    }

    bool contains(std::uint32_t entityIndex) const override {
        return entityIndex < sparse_.size() && sparse_[entityIndex] != kNone;
    }

    template<typename... Args>
    T& emplace(std::uint32_t entityIndex, Args&&... args) {
        ensureSparse(entityIndex);
        const std::uint32_t existing = sparse_[entityIndex];
        if (existing != kNone) {
            denseComponents_[existing] = T(std::forward<Args>(args)...);
            return denseComponents_[existing];
        }
        const auto denseIndex = static_cast<std::uint32_t>(denseEntityIndices_.size());
        denseEntityIndices_.push_back(entityIndex);
        denseComponents_.emplace_back(std::forward<Args>(args)...);
        sparse_[entityIndex] = denseIndex;
        return denseComponents_.back();
    }

    bool remove(std::uint32_t entityIndex) override {
        if (!contains(entityIndex)) {
            return false;
        }
        const std::uint32_t denseIndex = sparse_[entityIndex];
        const std::uint32_t lastIndex = static_cast<std::uint32_t>(denseEntityIndices_.size() - 1);
        if (denseIndex != lastIndex) {
            const std::uint32_t movedEntity = denseEntityIndices_[lastIndex];
            denseEntityIndices_[denseIndex] = movedEntity;
            denseComponents_[denseIndex] = std::move(denseComponents_[lastIndex]);
            sparse_[movedEntity] = denseIndex;
        }
        denseEntityIndices_.pop_back();
        denseComponents_.pop_back();
        sparse_[entityIndex] = kNone;
        return true;
    }

    T* find(std::uint32_t entityIndex) {
        if (!contains(entityIndex)) {
            return nullptr;
        }
        return &denseComponents_[sparse_[entityIndex]];
    }

    const T* find(std::uint32_t entityIndex) const {
        if (!contains(entityIndex)) {
            return nullptr;
        }
        return &denseComponents_[sparse_[entityIndex]];
    }

    void clear() override {
        denseEntityIndices_.clear();
        denseComponents_.clear();
        std::fill(sparse_.begin(), sparse_.end(), kNone);
    }

    std::size_t size() const override {
        return denseComponents_.size();
    }

    // Entity indices (not handles) in dense order, parallel to components().
    const std::vector<std::uint32_t>& entityIndices() const {
        return denseEntityIndices_;
    }

    std::vector<T>& components() {
        return denseComponents_;
    }

    const std::vector<T>& components() const {
        return denseComponents_;
    }

private:
    void ensureSparse(std::uint32_t entityIndex) {
        if (entityIndex < sparse_.size()) {
            return;
        }
        const std::size_t grown = static_cast<std::size_t>(entityIndex) + 1;
        if (grown > sparse_.capacity()) {
            sparse_.reserve(grown * 2);
        }
        sparse_.resize(grown, kNone);
    }

    std::vector<std::uint32_t> sparse_;
    std::vector<std::uint32_t> denseEntityIndices_;
    std::vector<T> denseComponents_;
};

} // namespace uniscope::game::ecs

#endif