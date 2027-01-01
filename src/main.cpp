#include "raylib.h"
#include "raymath.h"
#include <cmath>
#include <vector>
#include <string>

struct Tree { Vector3 p; float s; };
struct Crystal { Vector3 p; bool taken=false; };

static float groundHeight(float x, float z) {
    return 0.22f*sinf(x*0.12f)*cosf(z*0.10f) + 0.10f*sinf(z*0.22f);
}

int main() {
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_WINDOW_RESIZABLE);
    InitWindow(1280, 720, "SOLARIA - The Lost Colors");
    SetTargetFPS(60);
    Camera3D camera{};
    camera.position = {0.0f, 5.0f, 9.0f};
    camera.target = {0.0f, 1.2f, 0.0f};
    camera.up = {0.0f, 1.0f, 0.0f};
    camera.fovy = 55.0f;
    camera.projection = CAMERA_PERSPECTIVE;

    Vector3 player = {0, 0.9f, 0};
    float yaw = 0.0f;
    int collected = 0;
    std::vector<Tree> trees;
    for (int z=-8; z<=8; ++z) for (int x=-9; x<=9; ++x) {
        if ((x*x + z*z < 12) || ((x*17+z*31)%5==0)) continue;
        float px=x*3.2f, pz=z*3.2f;
        trees.push_back({{px,groundHeight(px,pz),pz}, 0.8f+float((x*x+z*z)%5)*0.09f});
    }
    std::vector<Crystal> crystals = {
        {{4,0,2}}, {{-5,0,-3}}, {{8,0,-8}}, {{-9,0,7}}, {{1,0,-12}}, {{13,0,5}}
    };

    while (!WindowShouldClose()) {
        float dt=GetFrameTime();
        Vector3 move={0,0,0};
        if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP)) move.z-=1;
        if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN)) move.z+=1;
        if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) move.x-=1;
        if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) move.x+=1;
        if (Vector3Length(move)>0) {
            move=Vector3Normalize(move);
            player.x += move.x*5.0f*dt;
            player.z += move.z*5.0f*dt;
            yaw=atan2f(move.x,move.z);
        }
        player.y=groundHeight(player.x,player.z)+0.9f;
        camera.target=Vector3Lerp(camera.target,{player.x,player.y+0.2f,player.z},0.08f);
        camera.position=Vector3Lerp(camera.position,{player.x-sinf(yaw)*8.0f,player.y+4.4f,player.z-cosf(yaw)*8.0f},0.06f);

        for (auto &c: crystals) {
            c.p.y=groundHeight(c.p.x,c.p.z)+1.0f;
            if (!c.taken && Vector3Distance(player,c.p)<1.45f) { c.taken=true; ++collected; }
        }

        BeginDrawing();
        ClearBackground(Color{115,190,245,255});
        BeginMode3D(camera);
        DrawPlane({0,-0.18f,0},{220,220},Color{83,174,104,255});
        // Rolling, colorful meadow tiles add readable stylized terrain depth.
        for (int z=-12; z<12; ++z) for (int x=-12; x<12; ++x) {
            float px=x*5.0f, pz=z*5.0f;
            float h=groundHeight(px,pz);
            Color c=((x+z)&1)?Color{105,190,105,255}:Color{94,180,99,255};
            DrawCube({px,h-0.12f,pz},5.0f,0.35f,5.0f,c);
        }
        // Distant candy-colored hills.
        for (int i=0;i<16;++i) {
            float a=(float)i*PI/8.0f;
            Vector3 p={sinf(a)*48.0f,2.5f,cosf(a)*48.0f};
            DrawSphere(p,7.0f,Color{91,157,190,255});
        }
        for (const auto &t:trees) {
            Vector3 p=t.p;
            DrawCylinder({p.x,p.y+1.0f,p.z},0.24f*t.s,0.32f*t.s,2.0f*t.s,8,Color{119,76,48,255});
            DrawSphere({p.x,p.y+2.55f*t.s,p.z},1.18f*t.s,Color{45,151,91,255});
            DrawSphere({p.x-0.48f*t.s,p.y+2.75f*t.s,p.z+0.15f*t.s},0.66f*t.s,Color{72,184,105,255});
        }
        for (const auto &c: crystals) if(!c.taken) {
            DrawModel(LoadModelFromMesh(GenMeshCube(0.72f,1.2f,0.72f)), c.p, 1.0f, Color{105,238,255,255});
            DrawSphere({c.p.x,c.p.y+0.9f,c.p.z},0.42f,Color{178,250,255,110});
        }
        // Hero: bright explorer with a readable silhouette.
        DrawCylinder({player.x,player.y-0.48f,player.z},0.42f,0.34f,0.95f,10,Color{245,133,66,255});
        DrawSphere({player.x,player.y+0.28f,player.z},0.38f,Color{255,207,151,255});
        DrawSphere({player.x,player.y+0.36f,player.z+0.28f},0.10f,Color{40,54,73,255});
        DrawSphere({player.x-0.13f,player.y+0.36f,player.z+0.28f},0.07f,Color{40,54,73,255});
        DrawCube({player.x,player.y+0.86f,player.z},0.20f,0.16f,0.18f,Color{255,221,104,255});
        EndMode3D();

        DrawRectangle(18,18,310,94,Fade(Color{20,38,55,255},0.82f));
        DrawText("SOLARIA",34,28,28,Color{255,224,125,255});
        DrawText("THE LOST COLORS",36,61,14,RAYWHITE);
        DrawText(TextFormat("CRYSTALS  %02i / %02i",collected,(int)crystals.size()),36,83,16,Color{145,239,255,255});
        DrawRectangle(18,GetScreenHeight()-58,GetScreenWidth()-36,40,Fade(Color{20,38,55,255},0.78f));
        DrawText("WASD / ARROWS  -  EXPLORE THE MEADOW  -  COLLECT THE GLOWING CRYSTALS",32,GetScreenHeight()-47,16,RAYWHITE);
        DrawText("A new world is waking...",GetScreenWidth()-250,28,18,WHITE);
        EndDrawing();
    }
    CloseWindow();
    return 0;
}
