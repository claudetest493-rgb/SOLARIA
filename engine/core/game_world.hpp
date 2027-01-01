#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace solaria {
struct Vec3 { float x{}, y{}, z{}; };
struct Crystal { Vec3 position; bool collected{false}; };
struct Player {
    Vec3 position{0.0f, 0.0f, 0.0f};
    float speed{5.0f};
};
class GameWorld {
public:
    GameWorld();
    void update(float deltaSeconds);
    void movePlayer(float forward, float right, float deltaSeconds);
    const Player& player() const noexcept { return player_; }
    const std::vector<Crystal>& crystals() const noexcept { return crystals_; }
    std::uint32_t collectedCount() const noexcept;
    const std::string& title() const noexcept { return title_; }
private:
    Player player_;
    std::vector<Crystal> crystals_;
    std::string title_{"SOLARIA"};
};
}
