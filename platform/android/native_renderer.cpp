#include <jni.h>
#include <GLES3/gl3.h>
#include <algorithm>
#include <cmath>
#include "game_world.hpp"

namespace {
solaria::GameWorld world;
GLuint program=0, vao=0, vbo=0;
GLint colorLoc=-1;
const char* vs="#version 300 es\nlayout(location=0) in vec3 p; uniform float uTime; void main(){ vec3 q=p; q.y += 0.025*sin(uTime+p.x*2.0); gl_Position=vec4(q,1.0); }";
const char* fs="#version 300 es\nprecision mediump float; uniform vec4 uColor; out vec4 frag; void main(){ frag=uColor; }";
GLuint shader(GLenum type,const char* src){ GLuint s=glCreateShader(type); glShaderSource(s,1,&src,nullptr); glCompileShader(s); return s; }
float elapsed=0;
}
extern "C" JNIEXPORT void JNICALL Java_com_solaria_game_MainActivity_nativeInit(JNIEnv*,jobject){
 GLuint v=shader(GL_VERTEX_SHADER,vs), f=shader(GL_FRAGMENT_SHADER,fs); program=glCreateProgram(); glAttachShader(program,v); glAttachShader(program,f); glLinkProgram(program); glDeleteShader(v); glDeleteShader(f);
 const GLfloat verts[]={-1,-.2f,0, 1,-.2f,0, 1,-1,0, -1,-.2f,0, 1,-1,0, -1,-1,0, -1,-.2f,0, -.4f,.55f,0, .25f,-.2f,0, .25f,-.2f,0, .8f,.45f,0, 1,-.2f,0};
 glGenVertexArrays(1,&vao); glGenBuffers(1,&vbo); glBindVertexArray(vao); glBindBuffer(GL_ARRAY_BUFFER,vbo); glBufferData(GL_ARRAY_BUFFER,sizeof(verts),verts,GL_STATIC_DRAW); glEnableVertexAttribArray(0); glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,3*sizeof(float),nullptr); colorLoc=glGetUniformLocation(program,"uColor"); glEnable(GL_DEPTH_TEST);
}
extern "C" JNIEXPORT void JNICALL Java_com_solaria_game_MainActivity_nativeResize(JNIEnv*,jobject,jint w,jint h){ glViewport(0,0,w,h); }
extern "C" JNIEXPORT void JNICALL Java_com_solaria_game_MainActivity_nativeFrame(JNIEnv*,jobject,jfloat dt){ elapsed+=dt; world.update(dt); glClearColor(.38f,.68f,.88f,1); glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT); glUseProgram(program); glUniform1f(glGetUniformLocation(program,"uTime"),elapsed); glBindVertexArray(vao); glUniform4f(colorLoc,.18f,.48f,.24f,1); glDrawArrays(GL_TRIANGLES,0,6); glUniform4f(colorLoc,.28f,.58f,.3f,1); glDrawArrays(GL_TRIANGLES,6,6); }
