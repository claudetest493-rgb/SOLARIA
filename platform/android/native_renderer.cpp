#include <jni.h>
#include <GLES3/gl3.h>
#include <algorithm>
#include <cmath>
#include <vector>
#include "game_world.hpp"

namespace {
solaria::GameWorld world;
GLuint program=0, vao=0, vbo=0;
GLint colorLoc=-1, offsetLoc=-1, timeLoc=-1;
float elapsed=0.0f;
const char* vs="#version 300 es\nlayout(location=0) in vec3 p; uniform float uTime; uniform vec2 uOffset; void main(){ vec3 q=p; q.x += uOffset.x; q.y += 0.018*sin(uTime+p.x*3.0); q.y += uOffset.y; gl_Position=vec4(q,1.0); }";
const char* fs="#version 300 es\nprecision mediump float; uniform vec4 uColor; out vec4 frag; void main(){ frag=uColor; }";
GLuint makeShader(GLenum type,const char* source){ GLuint s=glCreateShader(type); glShaderSource(s,1,&source,nullptr); glCompileShader(s); return s; }
void draw(const std::vector<float>& vertices, GLenum mode, float r,float g,float b,float a=1.0f){
 glBindBuffer(GL_ARRAY_BUFFER,vbo); glBufferData(GL_ARRAY_BUFFER,vertices.size()*sizeof(float),vertices.data(),GL_DYNAMIC_DRAW);
 glUniform4f(colorLoc,r,g,b,a); glDrawArrays(mode,0,(GLsizei)(vertices.size()/3));
}
std::vector<float> tri(float ax,float ay,float bx,float by,float cx,float cy){
 return {ax,ay,0,bx,by,0,cx,cy,0};
}
}
extern "C" JNIEXPORT void JNICALL Java_com_solaria_game_MainActivity_nativeInit(JNIEnv*,jobject){
 GLuint v=makeShader(GL_VERTEX_SHADER,vs), f=makeShader(GL_FRAGMENT_SHADER,fs);
 program=glCreateProgram(); glAttachShader(program,v); glAttachShader(program,f); glLinkProgram(program); glDeleteShader(v); glDeleteShader(f);
 glGenVertexArrays(1,&vao); glGenBuffers(1,&vbo); glBindVertexArray(vao); glBindBuffer(GL_ARRAY_BUFFER,vbo);
 glEnableVertexAttribArray(0); glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,3*sizeof(float),nullptr);
 colorLoc=glGetUniformLocation(program,"uColor"); offsetLoc=glGetUniformLocation(program,"uOffset"); timeLoc=glGetUniformLocation(program,"uTime");
 glDisable(GL_DEPTH_TEST); glClearColor(.42f,.72f,.91f,1.0f);
}
extern "C" JNIEXPORT void JNICALL Java_com_solaria_game_MainActivity_nativeResize(JNIEnv*,jobject,jint w,jint h){ glViewport(0,0,w,h); }
extern "C" JNIEXPORT void JNICALL Java_com_solaria_game_MainActivity_nativeMove(JNIEnv*,jobject,jfloat forward,jfloat right,jfloat dt){
 world.movePlayer(forward,right,std::max(0.0f,dt));
}
extern "C" JNIEXPORT void JNICALL Java_com_solaria_game_MainActivity_nativeFrame(JNIEnv*,jobject,jfloat dt){
 elapsed+=dt; world.update(dt);
 const float sun=.5f+.5f*std::sin(world.dayPhase()*6.28318f); glClearColor(.10f+.30f*sun,.22f+.42f*sun,.35f+.52f*sun,1.0f); glClear(GL_COLOR_BUFFER_BIT); glUseProgram(program); glBindVertexArray(vao);
 const auto& p=world.player().position;
 glUniform2f(offsetLoc,std::clamp(-p.x*.045f,-.48f,.48f),std::clamp(-p.z*.035f,-.30f,.30f));
 glUniform1f(timeLoc,elapsed);
 draw({-1,-.22f,0, 1,-.22f,0, 1,-1,0, -1,-.22f,0, 1,-1,0, -1,-1,0},GL_TRIANGLES,.20f,.55f,.28f);
 draw(tri(-1,-.22f,-.45f,.62f,.18f,-.22f),GL_TRIANGLES,.32f,.68f,.36f);
 draw(tri(-.05f,-.22f,.55f,.72f,1,-.22f),GL_TRIANGLES,.27f,.61f,.32f);
 // winding trunks
 draw({-.78f,-.22f,0,-.70f,-.22f,0,-.70f,.10f,0,-.78f,-.22f,0,-.70f,.10f,0,-.78f,.10f,0},GL_TRIANGLES,.38f,.22f,.12f);
 draw(tri(-.96f,.05f,-.74f,.48f,-.52f,.05f),GL_TRIANGLES,.08f,.39f,.20f);
 draw({.66f,-.22f,0,.75f,-.22f,0,.75f,.13f,0,.66f,-.22f,0,.75f,.13f,0,.66f,.13f,0},GL_TRIANGLES,.38f,.22f,.12f);
 draw(tri(.48f,.10f,.71f,.55f,.94f,.10f),GL_TRIANGLES,.07f,.36f,.18f);
 // Procedural trees scattered through the meadow\n for(const auto& tree:world.trees()){ float x=std::clamp(tree.position.x*.055f,-.92f,.92f); float y=std::clamp(.20f-tree.position.z*.025f,-.05f,.65f); float s=std::clamp(tree.scale*.055f,.035f,.085f); draw({x-s*.18f,y-s*2.2f,0,x+s*.18f,y-s*2.2f,0,x+s*.18f,y,0,x-s*.18f,y-s*2.2f,0,x+s*.18f,y,0,x-s*.18f,y,0},GL_TRIANGLES,.38f,.22f,.12f); draw(tri(x-s*1.7f,y,x,y+s*2.8f,x+s*1.7f,y),GL_TRIANGLES,.06f,.32f,.15f); }\n // floating collectible crystals
 for(int i=0;i<4;i++){
   float x=-.66f+i*.43f; float bob=.035f*std::sin(elapsed*2.0f+i);
   const auto& c=world.crystals()[i];
   if(c.collected) continue;
   float y=.02f+bob;
   draw({x,y+.13f,0,x+.085f,y,0,x,y-.13f,0,x,y+.13f,0,x,y-.13f,0,x-.085f,y,0},GL_TRIANGLES,.20f,.88f,1.0f);
 }
 // wandering light wisps\n for(const auto& w:world.wisps()){ float x=std::clamp(w.position.x*.10f,-.90f,.90f); float y=std::clamp(.20f-w.position.z*.045f+w.position.y*.10f,-.10f,.72f); draw({x,y+.035f,0,x+.022f,y,0,x,y-.035f,0,x,y+.035f,0,x,y-.035f,0,x-.022f,y,0},GL_TRIANGLES,.60f,.95f,1.0f); }\n // player avatar, centered in the world view
 draw({-.055f,-.20f,0,.055f,-.20f,0,.045f,-.02f,0,-.055f,-.20f,0,.045f,-.02f,0,-.045f,-.02f,0},GL_TRIANGLES,.18f,.25f,.72f);
 draw(tri(-.045f,-.015f,.045f,-.015f,0,.10f),GL_TRIANGLES,1.0f,.76f,.52f);
}
