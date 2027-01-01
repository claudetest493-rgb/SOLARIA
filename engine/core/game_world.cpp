#include "game_world.hpp"
#include <algorithm>
#include <cmath>

namespace solaria {
namespace {
float fract(float x) { return x-std::floor(x); }
float hash(float x,float z) {
    const float n=std::sin(x*127.1f+z*311.7f)*43758.5453f;
    return fract(n);
}
}
GameWorld::GameWorld() {
    crystals_ = {
        {{-4.0f, 0.7f, -3.0f}, false},
        {{ 2.0f, 0.7f, -6.0f}, false},
        {{ 5.0f, 0.7f,  2.0f}, false},
        {{-3.0f, 0.7f,  5.0f}, false}
    };
    for(int z=-5;z<=5;++z) for(int x=-6;x<=6;++x) {
        const float chance=hash(static_cast<float>(x),static_cast<float>(z));
        if(chance>.70f && std::abs(x)+std::abs(z)>3) {
            trees_.push_back({{x*2.25f,terrainHeight(x*2.25f,z*2.25f),z*2.25f},.75f+hash(z,x)*.65f});
        }
    }
    for(int i=0;i<9;++i) {
        const float a=static_cast<float>(i)*.6981317f;
        wisps_.push_back({{std::cos(a)*5.5f,1.0f+hash(a,2.0f),std::sin(a)*5.5f},a});
    }
}
float GameWorld::terrainHeight(float x,float z) const noexcept {
    return .28f*std::sin(x*.19f)*std::cos(z*.16f)+.12f*std::sin((x+z)*.31f);
}
void GameWorld::update(float dt) {
    if(dt<0.0f)return;
    elapsed_+=dt;
    dayPhase_=std::fmod(dayPhase_+dt*.006f,1.0f);
    for(auto& w:wisps_) {
        w.phase+=dt*.7f;
        w.position.y=1.05f+.22f*std::sin(w.phase*1.7f);
        w.position.x+=std::cos(w.phase)*dt*.12f;
        w.position.z+=std::sin(w.phase)*dt*.12f;
    }
    for(auto& c:crystals_) {
        const float dx=player_.position.x-c.position.x;
        const float dz=player_.position.z-c.position.z;
        if(dx*dx+dz*dz<.8f*.8f)c.collected=true;
    }
    quest_.complete=collectedCount()>=quest_.target;
}
void GameWorld::movePlayer(float forward,float right,float dt) {
    if(dt<=0.0f)return;
    const float length=std::sqrt(forward*forward+right*right);
    if(length>1.0f){forward/=length;right/=length;}
    player_.position.z-=forward*player_.speed*dt;
    player_.position.x+=right*player_.speed*dt;
    player_.position.x=std::clamp(player_.position.x,-24.0f,24.0f);
    player_.position.z=std::clamp(player_.position.z,-24.0f,24.0f);
    player_.position.y=terrainHeight(player_.position.x,player_.position.z);
    update(dt);
}
std::uint32_t GameWorld::collectedCount() const noexcept {
    std::uint32_t count=0;
    for(const auto& c:crystals_)if(c.collected)++count;
    return count;
}
}
