#ifndef UNISCOPE_EXAMPLE_GAME_SYSTEM_H
#define UNISCOPE_EXAMPLE_GAME_SYSTEM_H

namespace uniscope::game {

class World;
struct RenderContext;

// ECS 系统接口：World 按注册顺序驱动系统的 update() 与 render()。
class ISystem {
public:
    virtual ~ISystem() = default;

    virtual const char* name() const = 0;

    virtual void update(World& world, float deltaSeconds) {
        (void)world;
        (void)deltaSeconds;
    }

    virtual void render(World& world, const RenderContext& context) {
        (void)world;
        (void)context;
    }
};

} // namespace uniscope::game

#endif