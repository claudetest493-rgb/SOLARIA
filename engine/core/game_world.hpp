#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace solaria {
struct Vec3 { float x{}, y{}, z{}; };
struct Crystal { Vec3 position; bool collected{false}; };
struct Tree { Vec3 position; float scale{1.0f}; };
struct Wisp { Vec3 position; float phase{}; };
struct Player { Vec3 position{0.0f, 0.0f, 0.0f}; float speed{5.0f}; };
struct Quest { std::string title; std::string description; std::uint32_t target{4}; bool complete{false}; };
class GameWorld {
public:
    GameWorld();
    void update(float deltaSeconds);
    void movePlayer(float forward, float right, float deltaSeconds);
    float terrainHeight(float x, float z) const noexcept;
    float dayPhase() const noexcept { return dayPhase_; }
    const Player& player() const noexcept { return player_; }
    const std::vector<Crystal>& crystals() const noexcept { return crystals_; }
    const std::vector<Tree>& trees() const noexcept { return trees_; }
    const std::vector<Wisp>& wisps() const noexcept { return wisps_; }
    const Quest& quest() const noexcept { return quest_; }
    std::uint32_t collectedCount() const noexcept;
    const std::string& title() const noexcept { return title_; }
private:
    Player player_;
    std::vector<Crystal> crystals_;
    std::vector<Tree> trees_;
    std::vector<Wisp> wisps_;
    Quest quest_{"The Meadow's Light","Find the four lost sun crystals.",4,false};
    float dayPhase_{0.18f};
    float elapsed_{0.0f};
    std::string title_{"SOLARIA"};
};
}
