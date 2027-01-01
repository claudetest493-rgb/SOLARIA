#include "game_world.hpp"
#include <cmath>

namespace solaria {
GameWorld::GameWorld() {
    crystals_ = {
        {{-4.0f, 0.7f, -3.0f}, false},
        {{ 2.0f, 0.7f, -6.0f}, false},
        {{ 5.0f, 0.7f,  2.0f}, false},
        {{-3.0f, 0.7f,  5.0f}, false}
    };
}
void GameWorld::update(float dt) {
    if (dt < 0.0f) return;
    for (auto& crystal : crystals_) {
        const float dx = player_.position.x - crystal.position.x;
        const float dz = player_.position.z - crystal.position.z;
        if (dx*dx + dz*dz < 0.8f*0.8f) crystal.collected = true;
    }
}
void GameWorld::movePlayer(float forward, float right, float dt) {
    if (dt <= 0.0f) return;
    const float length = std::sqrt(forward*forward + right*right);
    if (length > 1.0f) { forward /= length; right /= length; }
    player_.position.z -= forward * player_.speed * dt;
    player_.position.x += right * player_.speed * dt;
    update(dt);
}
std::uint32_t GameWorld::collectedCount() const noexcept {
    std::uint32_t count = 0;
    for (const auto& c : crystals_) if (c.collected) ++count;
    return count;
}
}
