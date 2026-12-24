#ifndef UNISCOPE_EXAMPLE_GAME_WORLD_H
#define UNISCOPE_EXAMPLE_GAME_WORLD_H

#include "game/RenderContext.h"
#include "game/System.h"
#include "game/WorldComponents.h"
#include "game/ecs/Component.h"
#include "game/ecs/Entity.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <utility>
#include <vector>

namespace uniscope::game {

using ecs::ComponentPool;
using ecs::Entity;

namespace detail {
template<typename T>
const ComponentPool<T>& emptyComponentPool() {
    static const ComponentPool<T> empty;
    return empty;
}
} // namespace detail

// 游戏世界（Scene -> World 中的 World）：ECS 架构的权威容器。
//
// 拥有实体槽位、按类型划分的组件池（稀疏集）与有序系统列表。
// 本类只认识数据与系统，不认识窗口、平台或 UI；Scene 负责创建它并驱动
// update()/render()。世界坐标标准度量见 GameMetric.h。
class World {
public:
    World();
    ~World();

    World(const World&) = delete;
    World& operator=(const World&) = delete;

    // ---- 实体 ----
    Entity createEntity();
    void destroyEntity(Entity entity);
    bool alive(Entity entity) const;
    std::size_t entityCount() const { return aliveCount_; }
    void reserveEntities(std::size_t count);
    // 销毁全部实体并清空所有组件池（保留已注册的系统）。
    void clearEntities();

    // ---- 组件 ----
    template<typename T, typename... Args>
    T& addComponent(Entity entity, Args&&... args);
    template<typename T>
    T* getComponent(Entity entity);
    template<typename T>
    const T* getComponent(Entity entity) const;
    template<typename T>
    bool hasComponent(Entity entity) const;
    template<typename T>
    bool removeComponent(Entity entity);
    template<typename T>
    ComponentPool<T>& pool();
    template<typename T>
    const ComponentPool<T>& pool() const;
    // 预留组件池容量；entityCapacity > 0 时同时预留稀疏索引空间。
    template<typename T>
    void reserveComponent(std::size_t componentCount, std::size_t entityCapacity = 0);

    // ---- 系统 ----
    template<typename T, typename... Args>
    T& addSystem(Args&&... args);
    template<typename T>
    T* getSystem();
    template<typename T>
    const T* getSystem() const;
    void update(float deltaSeconds);
    void render(const RenderContext& context);
    std::size_t systemCount() const { return systems_.size(); }

    // ---- 地图数据（TileMapComponent 挂在唯一的地图实体上） ----
    void setMapEntity(Entity entity) { mapEntity_ = entity; }
    Entity mapEntity() const { return mapEntity_; }
    TileMapComponent* mapComponent();
    const TileMapComponent* mapComponent() const;
    Entity tileEntityAt(int cellX, int cellY) const;
    const TileComponent* tileAt(int cellX, int cellY) const;
    // 地图在世界坐标（米）中的范围，以及中心点。
    d2::Rect mapBoundsWorld() const;
    d2::Vec2 mapCenterWorld() const;

private:
    struct EntitySlot {
        std::uint32_t generation = 0;
        bool alive = false;
    };

    bool aliveIndex(std::uint32_t index) const;

    std::vector<EntitySlot> slots_;
    std::vector<std::uint32_t> freeIndices_;
    std::size_t aliveCount_ = 0;
    std::vector<std::unique_ptr<ecs::IComponentPool>> pools_;
    std::vector<std::unique_ptr<ISystem>> systems_;
    Entity mapEntity_{};
};

template<typename T>
ComponentPool<T>& World::pool() {
    const ecs::ComponentTypeId id = ecs::componentTypeId<T>();
    if (id >= pools_.size()) {
        pools_.resize(static_cast<std::size_t>(id) + 1);
    }
    if (pools_[id] == nullptr) {
        pools_[id] = std::make_unique<ComponentPool<T>>();
    }
    return static_cast<ComponentPool<T>&>(*pools_[id]);
}

template<typename T>
const ComponentPool<T>& World::pool() const {
    const ecs::ComponentTypeId id = ecs::componentTypeId<T>();
    if (id >= pools_.size() || pools_[id] == nullptr) {
        return detail::emptyComponentPool<T>();
    }
    return static_cast<const ComponentPool<T>&>(*pools_[id]);
}

template<typename T, typename... Args>
T& World::addComponent(Entity entity, Args&&... args) {
    // 前置条件：alive(entity)。对已销毁的实体添加组件属于调用方错误。
    return pool<T>().emplace(entity.index, std::forward<Args>(args)...);
}

template<typename T>
T* World::getComponent(Entity entity) {
    if (!alive(entity)) {
        return nullptr;
    }
    const ecs::ComponentTypeId id = ecs::componentTypeId<T>();
    if (id >= pools_.size() || pools_[id] == nullptr) {
        return nullptr;
    }
    return static_cast<ComponentPool<T>&>(*pools_[id]).find(entity.index);
}

template<typename T>
const T* World::getComponent(Entity entity) const {
    if (!alive(entity)) {
        return nullptr;
    }
    const ecs::ComponentTypeId id = ecs::componentTypeId<T>();
    if (id >= pools_.size() || pools_[id] == nullptr) {
        return nullptr;
    }
    return static_cast<const ComponentPool<T>&>(*pools_[id]).find(entity.index);
}

template<typename T>
bool World::hasComponent(Entity entity) const {
    return getComponent<T>(entity) != nullptr;
}

template<typename T>
bool World::removeComponent(Entity entity) {
    if (!alive(entity)) {
        return false;
    }
    const ecs::ComponentTypeId id = ecs::componentTypeId<T>();
    if (id >= pools_.size() || pools_[id] == nullptr) {
        return false;
    }
    return pools_[id]->remove(entity.index);
}

template<typename T>
void World::reserveComponent(std::size_t componentCount, std::size_t entityCapacity) {
    ComponentPool<T>& target = pool<T>();
    target.reserve(componentCount);
    if (entityCapacity > 0) {
        target.reserveEntityCapacity(entityCapacity);
    }
}

template<typename T, typename... Args>
T& World::addSystem(Args&&... args) {
    auto system = std::make_unique<T>(std::forward<Args>(args)...);
    T& reference = *system;
    systems_.push_back(std::move(system));
    return reference;
}

template<typename T>
T* World::getSystem() {
    for (const std::unique_ptr<ISystem>& system : systems_) {
        if (auto* typed = dynamic_cast<T*>(system.get())) {
            return typed;
        }
    }
    return nullptr;
}

template<typename T>
const T* World::getSystem() const {
    for (const std::unique_ptr<ISystem>& system : systems_) {
        if (const auto* typed = dynamic_cast<const T*>(system.get())) {
            return typed;
        }
    }
    return nullptr;
}

} // namespace uniscope::game

#endif