#include "raylib.h"
#include "raymath.h"
#include <cmath>
#include <vector>
#include <algorithm>
#include <cstdio>

struct Tree { Vector3 p; float s; };
struct Crystal { Vector3 p; bool taken=false; };
struct Wisp { Vector3 p; float phase; bool awake=true; };

static float groundHeight(float x,float z) {
    return 0.22f*sinf(x*0.12f)*cosf(z*0.10f)+0.10f*sinf(z*0.22f);
}
static Vector3 groundPoint(float x,float z,float y=0.0f) {
    return {x,groundHeight(x,z)+y,z};
}
static void drawTree(const Tree& t,float time) {
    float sway=sinf(time*1.35f+t.p.x*0.17f+t.p.z*0.11f)*0.09f*t.s;
    DrawCylinder({t.p.x,t.p.y+0.9f*t.s,t.p.z},0.22f*t.s,0.30f*t.s,1.8f*t.s,8,Color{128,79,48,255});
    DrawSphere({t.p.x+sway,t.p.y+2.15f*t.s,t.p.z},1.05f*t.s,Color{41,145,83,255});
    DrawSphere({t.p.x-0.42f*t.s+sway,t.p.y+2.35f*t.s,t.p.z+0.12f*t.s},0.62f*t.s,Color{75,183,104,255});
    DrawSphere({t.p.x+0.42f*t.s+sway,t.p.y+2.30f*t.s,t.p.z-0.10f*t.s},0.58f*t.s,Color{54,164,91,255});
}
int main() {
    SetConfigFlags(FLAG_MSAA_4X_HINT|FLAG_WINDOW_RESIZABLE);
    InitWindow(1280,720,"SOLARIA - The Lost Colors");
    SetTargetFPS(60);
    Camera3D camera{};
    camera.position={0,5,9}; camera.target={0,1,0}; camera.up={0,1,0};
    camera.fovy=55; camera.projection=CAMERA_PERSPECTIVE;

    Vector3 player={0,groundHeight(0,0)+0.9f,0};
    float yaw=0,cameraAngle=0,cameraDistance=8.2f,worldClock=0,attackFlash=0,questToast=0,walkPhase=0;
    int collected=0, wispsFreed=0;
    bool ending=false,paused=false;
    std::vector<int> previousTouchIds;
    std::vector<Vector2> previousTouchPositions;
    std::vector<Tree> trees;
    for(int z=-9;z<=9;++z) for(int x=-9;x<=9;++x) {
        if(x*x+z*z<10 || ((x*17+z*31)%3!=0)) continue;
        float px=x*4.5f,pz=z*4.5f;
        trees.push_back({groundPoint(px,pz),0.78f+float((x*x+z*z)%5)*0.09f});
    }
    std::vector<Crystal> crystals={
        {{4,0,2}},{{-5,0,-3}},{{8,0,-8}},{{-9,0,7}},{{1,0,-12}},{{13,0,5}},{{-14,0,-8}},{{16,0,14}}
    };
    std::vector<Wisp> wisps={
        {groundPoint(7,4,0.85f),0.0f,true},
        {groundPoint(-10,-6,0.85f),2.0f,true},
        {groundPoint(14,-12,0.85f),4.0f,true},
        {groundPoint(-16,12,0.85f),1.0f,true}
    };
    int crystalMask=0,wispMask=0;
    if(FileExists("solaria_save.txt")) {
        char *saved=LoadFileText("solaria_save.txt");
        if(saved) { std::sscanf(saved,"%d %d",&crystalMask,&wispMask); UnloadFileText(saved); }
    }
    for(size_t i=0;i<crystals.size();++i) {
        crystals[i].taken=(crystalMask&(1<<i))!=0;
        if(crystals[i].taken) ++collected;
    }
    for(size_t i=0;i<wisps.size();++i) {
        wisps[i].awake=(wispMask&(1<<i))==0;
        if(!wisps[i].awake) ++wispsFreed;
    }
    auto saveProgress=[&]() {
        int cm=0,wm=0;
        for(size_t i=0;i<crystals.size();++i) if(crystals[i].taken) cm|=(1<<i);
        for(size_t i=0;i<wisps.size();++i) if(!wisps[i].awake) wm|=(1<<i);
        char data[64]; std::snprintf(data,sizeof(data),"%d %d",cm,wm);
        SaveFileText("solaria_save.txt",data);
    };

    while(!WindowShouldClose()) {
        if(IsKeyPressed(KEY_ESCAPE)) paused=!paused;
        float dt=paused?0.0f:GetFrameTime();
        worldClock+=dt*0.035f;
        attackFlash=std::max(0.0f,attackFlash-dt*2.8f);
        questToast=std::max(0.0f,questToast-dt);
        Vector3 move={0,0,0};
        if(IsKeyDown(KEY_W)||IsKeyDown(KEY_UP)) move.z-=1;
        if(IsKeyDown(KEY_S)||IsKeyDown(KEY_DOWN)) move.z+=1;
        if(IsKeyDown(KEY_A)||IsKeyDown(KEY_LEFT)) move.x-=1;
        if(IsKeyDown(KEY_D)||IsKeyDown(KEY_RIGHT)) move.x+=1;
        // Android virtual joystick and edge-triggered magic button.
        bool touchMagicPressed=false;
        std::vector<int> currentTouchIds;
        std::vector<Vector2> currentTouchPositions;
        for(int touch=0; touch<GetTouchPointCount(); ++touch) {
            Vector2 finger=GetTouchPosition(touch);
            int touchId=GetTouchPointId(touch);
            currentTouchIds.push_back(touchId);
            currentTouchPositions.push_back(finger);
            bool newTouch=std::find(previousTouchIds.begin(),previousTouchIds.end(),touchId)==previousTouchIds.end();
            if(newTouch && finger.x>GetScreenWidth()*0.70f && finger.y>GetScreenHeight()*0.60f) touchMagicPressed=true;
            if(!newTouch && touch<(int)previousTouchPositions.size() && finger.x>GetScreenWidth()*0.50f && finger.y<GetScreenHeight()*0.68f) cameraAngle-=(finger.x-previousTouchPositions[touch].x)*0.006f;
            if(finger.x<GetScreenWidth()*0.48f && finger.y>GetScreenHeight()*0.42f) {
                Vector2 stick={GetScreenWidth()*0.16f,GetScreenHeight()*0.78f};
                Vector2 delta=Vector2Subtract(finger,stick);
                float length=Vector2Length(delta);
                if(length>18.0f) {
                    float strength=std::min(1.0f,(length-18.0f)/75.0f);
                    move.x+=(delta.x/length)*strength;
                    move.z+=(delta.y/length)*strength;
                }
            }
        }
        previousTouchIds=currentTouchIds;
        previousTouchPositions=currentTouchPositions;
        if(IsMouseButtonDown(MOUSE_BUTTON_RIGHT)) cameraAngle-=GetMouseDelta().x*0.004f;
        cameraDistance=Clamp(cameraDistance-GetMouseWheelMove()*0.7f,5.0f,13.0f);
        bool isMoving=Vector3Length(move)>0.01f;
        if(isMoving) walkPhase+=dt*10.5f;
        if(isMoving) {
            move=Vector3Normalize(move);
            float speed=IsKeyDown(KEY_LEFT_SHIFT)?8.0f:5.2f;
            player.x=Clamp(player.x+move.x*speed*dt,-72.0f,72.0f);
            player.z=Clamp(player.z+move.z*speed*dt,-72.0f,72.0f);
            yaw=atan2f(move.x,move.z);
        }
        player.y=groundHeight(player.x,player.z)+0.9f;
        // The old meadow gate only opens after every crystal and wisp is restored.
        bool meadowRestored=(collected==(int)crystals.size() && wispsFreed==(int)wisps.size());
        if(meadowRestored && Vector3Distance(player,{0,groundHeight(0,-20.0f)+0.8f,-20.0f})<2.6f) ending=true;
        if(!paused && (IsKeyPressed(KEY_SPACE)||IsMouseButtonPressed(MOUSE_BUTTON_LEFT)||touchMagicPressed)) {
            attackFlash=1.0f;
            for(auto &w:wisps) if(w.awake && Vector3Distance(player,w.p)<3.2f) {
                w.awake=false; ++wispsFreed; questToast=2.2f; saveProgress();
            }
        }
        for(auto &c:crystals) {
            c.p.y=groundHeight(c.p.x,c.p.z)+0.95f;
            if(!c.taken && Vector3Distance(player,c.p)<1.5f) {
                c.taken=true; ++collected; questToast=1.8f; saveProgress();
            }
        }
        for(auto &w:wisps) {
            w.p.y=groundHeight(w.p.x,w.p.z)+0.9f+sinf((float)GetTime()*2.2f+w.phase)*0.22f;
            float d=Vector3Distance(player,w.p);
            if(w.awake && d<7.0f && d>1.8f) {
                Vector3 dir=Vector3Normalize({player.x-w.p.x,0,player.z-w.p.z});
                w.p.x+=dir.x*0.65f*dt; w.p.z+=dir.z*0.65f*dt;
            }
        }
        Vector3 target={player.x,player.y+0.25f,player.z};
        camera.target=Vector3Lerp(camera.target,target,0.09f);
        camera.position=Vector3Lerp(camera.position,{player.x-sinf(cameraAngle)*cameraDistance,player.y+cameraDistance*0.55f,player.z-cosf(cameraAngle)*cameraDistance},0.07f);

        float daylight=0.58f+0.35f*sinf(worldClock);
        Color sky={ (unsigned char)(75+80*daylight),(unsigned char)(112+95*daylight),(unsigned char)(155+90*daylight),255 };
        BeginDrawing();
        ClearBackground(sky);
        BeginMode3D(camera);
        DrawPlane({0,-0.20f,0},{240,240},Color{91,177,99,255});
        // Larger terrain patches reduce draw calls for mobile GPUs.
        for(int z=-8;z<8;++z) for(int x=-8;x<8;++x) {
            float px=x*10.0f,pz=z*10.0f,h=groundHeight(px,pz);
            Color turf=((x+z)&1)?Color{103,187,103,255}:Color{92,177,99,255};
            DrawCube({px,h-0.12f,pz},10.0f,0.35f,10.0f,turf);
            if((x*13+z*7)%7==0) {
                DrawSphere({px+2.0f,h+0.12f,pz-1.6f},0.18f,Color{255,211,104,255});
                DrawSphere({px+2.2f,h+0.12f,pz-1.6f},0.10f,Color{255,129,170,255});
            }
        }
        for(int i=0;i<18;++i) {
            float a=i*PI/9.0f;
            DrawSphere({sinf(a)*52.0f,2.8f,cosf(a)*52.0f},7.5f,Color{91,157,190,255});
        }
        // Floating islands and a distant village silhouette.
        for(int i=0;i<3;++i) {
            float x=-22.0f+i*22.0f,z=-28.0f-i*2.0f;
            DrawCube({x,12.0f,z},9,2.0f,8,Color{119,151,111,255});
            DrawSphere({x,14.2f,z},3.0f,Color{76,171,111,255});
            DrawCylinder({x,7.0f,z},0.8f,0.08f,8.0f,8,Color{119,151,111,255});
        }
        // Ancient gate: dormant until the meadow's lost colors return.
        Vector3 gate={0,groundHeight(0,-20.0f)+1.15f,-20.0f};
        DrawCylinderWires(gate,1.35f,1.35f,0.22f,24,Color{125,181,215,255});
        DrawSphereWires(gate,1.55f,12,16,Color{133,207,244,210});
        DrawSphere({gate.x,gate.y+0.15f,gate.z},0.38f,meadowRestored?Color{255,229,128,255}:Color{91,110,135,255});
        if(meadowRestored) DrawSphereWires(gate,1.9f,12,16,Fade(Color{255,225,130,255},0.65f));
        for(const auto&t:trees) drawTree(t,(float)GetTime());
        // Soft drifting clouds and butterflies bring motion to the meadow.
        float ambientTime=(float)GetTime();
        for(int i=0;i<6;++i) {
            float cx=fmodf(i*25.0f+ambientTime*1.15f,150.0f)-75.0f;
            float cz=-42.0f+(i%3)*24.0f;
            float cy=18.0f+sinf(ambientTime*0.45f+i)*0.7f;
            DrawSphere({cx,cy,cz},3.0f,Color{231,244,249,225});
            DrawSphere({cx+2.1f,cy+0.5f,cz},2.2f,Color{238,248,251,225});
            DrawSphere({cx-2.0f,cy+0.25f,cz+0.3f},2.0f,Color{238,248,251,225});
        }
        for(int i=0;i<12;++i) {
            float phase=ambientTime*1.35f+i*1.7f;
            float bx=sinf(phase*0.72f+i)*18.0f+(i%4)*7.0f-10.0f;
            float bz=cosf(phase*0.58f+i*0.4f)*17.0f+(i%3)*6.0f-8.0f;
            float by=groundHeight(bx,bz)+1.2f+sinf(phase*2.1f)*0.28f;
            Color wing=(i%2)?Color{255,190,117,245}:Color{255,151,190,245};
            DrawSphere({bx,by,bz},0.07f,Color{65,54,73,255});
            DrawSphere({bx-0.12f,by+0.035f,bz},0.12f,wing);
            DrawSphere({bx+0.12f,by+0.035f,bz},0.12f,wing);
        }
        // Small meadow details make the forest floor feel less empty.
        for(int i=0;i<54;++i) {
            float x=fmodf(i*13.71f,112.0f)-56.0f;
            float z=fmodf(i*23.17f,112.0f)-56.0f;
            float y=groundHeight(x,z);
            if(i%3==0) {
                DrawCylinder({x,y+0.16f,z},0.10f,0.08f,0.32f,7,Color{239,220,177,255});
                DrawSphere({x,y+0.34f,z},0.22f,Color{244,111,129,255});
                DrawSphere({x+0.12f,y+0.39f,z},0.10f,Color{255,221,158,255});
            } else {
                DrawSphere({x,y+0.10f,z},0.18f,Color{119,128,119,255});
                DrawSphere({x+0.12f,y+0.12f,z-0.08f},0.12f,Color{145,151,135,255});
            }
        }
        // A clear little pond near the starting meadow.
        DrawCylinder({-4.0f,groundHeight(-4.0f,10.0f)-0.12f,10.0f},5.0f,5.0f,0.10f,32,Color{72,171,207,220});
        DrawCylinderWires({-4.0f,groundHeight(-4.0f,10.0f)-0.05f,10.0f},5.0f,5.0f,0.10f,32,Color{177,233,240,255});
        DrawCircle3D({-4.0f,groundHeight(-4.0f,10.0f)+0.015f,10.0f},2.1f+0.12f*sinf(ambientTime*1.8f),{1,0,0},90.0f,Fade(Color{208,246,249,255},0.55f));
        for(const auto&c:crystals) if(!c.taken) {
            DrawCube({c.p.x,c.p.y,c.p.z},0.62f,1.05f,0.62f,Color{95,229,255,255});
            DrawCubeWires({c.p.x,c.p.y,c.p.z},0.72f,1.15f,0.72f,Color{221,252,255,255});
            DrawSphere({c.p.x,c.p.y+0.7f,c.p.z},0.36f,Fade(Color{155,245,255,255},0.35f));
        }
        for(const auto&w:wisps) if(w.awake) {
            DrawSphere(w.p,0.48f,Color{185,133,255,255});
            DrawSphere({w.p.x,w.p.y+0.15f,w.p.z+0.36f},0.12f,WHITE);
            DrawSphere({w.p.x,w.p.y+0.15f,w.p.z+0.45f},0.055f,Color{45,52,83,255});
            DrawSphereWires(w.p,0.62f,8,8,Fade(Color{226,204,255,255},0.65f));
        }
        // Little hero with a soft idle bounce and swinging limbs.
        float bob=isMoving ? fabsf(sinf(walkPhase))*0.10f : sinf((float)GetTime()*2.0f)*0.025f;
        float heroY=player.y+bob;
        DrawCylinder({player.x,heroY-0.48f,player.z},0.40f,0.34f,0.95f,10,Color{244,126,61,255});
        DrawSphere({player.x,heroY+0.28f,player.z},0.37f,Color{255,207,151,255});
        DrawSphere({player.x-0.13f,heroY+0.36f,player.z+0.28f},0.07f,Color{40,54,73,255});
        DrawSphere({player.x+0.13f,heroY+0.36f,player.z+0.28f},0.07f,Color{40,54,73,255});
        DrawCube({player.x,heroY+0.82f,player.z},0.20f,0.16f,0.18f,Color{255,221,104,255});
        float armSwing=isMoving ? sinf(walkPhase)*0.22f : 0.0f;
        DrawCylinderEx({player.x-0.30f,heroY+0.02f,player.z},{player.x-0.48f,heroY-0.34f+armSwing,player.z+0.05f},0.12f,0.08f,8,Color{255,207,151,255});
        DrawCylinderEx({player.x+0.30f,heroY+0.02f,player.z},{player.x+0.48f,heroY-0.34f-armSwing,player.z+0.05f},0.12f,0.08f,8,Color{255,207,151,255});
        DrawCylinderEx({player.x-0.16f,heroY-0.72f,player.z},{player.x-0.16f,heroY-0.98f+fabsf(armSwing),player.z},0.15f,0.12f,8,Color{67,87,129,255});
        DrawCylinderEx({player.x+0.16f,heroY-0.72f,player.z},{player.x+0.16f,heroY-0.98f+fabsf(armSwing),player.z},0.15f,0.12f,8,Color{67,87,129,255});
        if(attackFlash>0) {
            Vector3 arc={player.x+sinf(yaw)*1.25f,player.y+0.35f,player.z+cosf(yaw)*1.25f};
            DrawSphereWires(arc,1.15f,12,12,Fade(Color{255,238,135,255},attackFlash));
        }
        EndMode3D();

        DrawRectangle(16,16,320,104,Fade(Color{20,38,55,255},0.84f));
        DrawText("SOLARIA",32,25,29,Color{255,224,125,255});
        DrawText("THE LOST COLORS",34,59,14,RAYWHITE);
        DrawText(TextFormat("CRYSTALS  %02i/%02i",collected,(int)crystals.size()),34,82,16,Color{145,239,255,255});
        DrawText(TextFormat("WISPS FREED  %i/4",wispsFreed),184,82,15,Color{222,190,255,255});
        if(questToast>0) {
            DrawRectangle(GetScreenWidth()/2-190,24,380,42,Fade(Color{30,47,67,255},0.88f));
            DrawText("A LITTLE MORE COLOR RETURNS!",GetScreenWidth()/2-165,36,18,Color{255,231,151,255});
        }
        DrawRectangle(16,GetScreenHeight()-58,GetScreenWidth()-32,42,Fade(Color{20,38,55,255},0.82f));
        DrawText("WASD: MOVE  SHIFT: RUN  RIGHT-DRAG: LOOK  SPACE: MAGIC  |  AUTO-SAVE",28,GetScreenHeight()-45,15,RAYWHITE);
        // Touch hints are also useful when the same build runs on Android.
        DrawCircle(GetScreenWidth()*0.16f,GetScreenHeight()*0.78f,58,Fade(Color{31,55,79,255},0.42f));
        DrawCircleLines((int)(GetScreenWidth()*0.16f),(int)(GetScreenHeight()*0.78f),58,Fade(RAYWHITE,0.55f));
        DrawCircle(GetScreenWidth()*0.86f,GetScreenHeight()*0.80f,43,Fade(Color{255,196,89,255},0.50f));
        DrawCircleLines((int)(GetScreenWidth()*0.86f),(int)(GetScreenHeight()*0.80f),43,Fade(WHITE,0.75f));
        DrawText("MAGIC",GetScreenWidth()*0.86f-27,GetScreenHeight()*0.80f-7,15,WHITE);
        if(meadowRestored) {
            DrawRectangle(GetScreenWidth()/2-210,GetScreenHeight()-112,420,38,Fade(Color{34,65,73,255},0.92f));
            DrawText("THE ANCIENT GATE IS OPEN - RETURN TO THE GATE!",GetScreenWidth()/2-190,GetScreenHeight()-101,16,Color{255,232,154,255});
        }
        if(ending) {
            DrawRectangle(0,0,GetScreenWidth(),GetScreenHeight(),Fade(Color{16,31,48,255},0.72f));
            DrawText("THE MEADOW REMEMBERS",GetScreenWidth()/2-250,GetScreenHeight()/2-40,34,Color{255,226,139,255});
            DrawText("YOU BROUGHT THE COLORS HOME",GetScreenWidth()/2-210,GetScreenHeight()/2+12,20,RAYWHITE);
        }
        if(paused) {
            DrawRectangle(0,0,GetScreenWidth(),GetScreenHeight(),Fade(Color{13,25,43,255},0.78f));
            DrawText("PAUSED",GetScreenWidth()/2-92,GetScreenHeight()/2-42,42,Color{255,226,142,255});
            DrawText("PRESS ESC TO CONTINUE",GetScreenWidth()/2-142,GetScreenHeight()/2+14,20,RAYWHITE);
        }
        DrawText("DAYLIGHT",GetScreenWidth()-115,28,14,WHITE);
        EndDrawing();
    }
    CloseWindow();
    return 0;
}
