#include <SDL.h>
#include <GLES2/gl2.h>
#include <stdio.h>
#include <stdlib.h>
#define STEP(s) puts(s)
#define LOAD(ret,n,args) ret (*n) args = (ret (*) args) SDL_GL_GetProcAddress(#n); if(!n){puts("Missing " #n);return 4;}
#define CHECK(s) do { GLenum e=glGetError(); printf("%s error=0x%x\n",s,e); if(e)return 5; }while(0)
int main(void){
 setvbuf(stdout,NULL,_IONBF,0); setvbuf(stderr,NULL,_IONBF,0);
 STEP("SDL init"); if(SDL_Init(SDL_INIT_VIDEO)) {puts(SDL_GetError());return 1;}
 SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_ES);
 SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,2); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,0);
 SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE,16);
 STEP("Window"); SDL_Window *w=SDL_CreateWindow("MVC2 GLES2",0,0,640,480,SDL_WINDOW_OPENGL); if(!w){puts(SDL_GetError());return 2;}
 STEP("Context"); SDL_GLContext c=SDL_GL_CreateContext(w); if(!c){puts(SDL_GetError());return 3;}
 STEP("Load functions");
 LOAD(const GLubyte*,glGetString,(GLenum)); LOAD(GLenum,glGetError,(void));
 LOAD(GLuint,glCreateShader,(GLenum)); LOAD(void,glShaderSource,(GLuint,GLsizei,const GLchar *const*,const GLint*)); LOAD(void,glCompileShader,(GLuint)); LOAD(void,glGetShaderiv,(GLuint,GLenum,GLint*)); LOAD(void,glGetShaderInfoLog,(GLuint,GLsizei,GLsizei*,GLchar*));
 LOAD(GLuint,glCreateProgram,(void)); LOAD(void,glAttachShader,(GLuint,GLuint)); LOAD(void,glBindAttribLocation,(GLuint,GLuint,const GLchar*)); LOAD(void,glLinkProgram,(GLuint)); LOAD(void,glGetProgramiv,(GLuint,GLenum,GLint*)); LOAD(void,glGetProgramInfoLog,(GLuint,GLsizei,GLsizei*,GLchar*)); LOAD(void,glUseProgram,(GLuint));
 LOAD(void,glViewport,(GLint,GLint,GLsizei,GLsizei)); LOAD(void,glClearColor,(GLfloat,GLfloat,GLfloat,GLfloat)); LOAD(void,glClear,(GLbitfield)); LOAD(void,glEnable,(GLenum)); LOAD(void,glDisable,(GLenum)); LOAD(void,glBlendFunc,(GLenum,GLenum)); LOAD(void,glDepthFunc,(GLenum));
 LOAD(void,glGenTextures,(GLsizei,GLuint*)); LOAD(void,glBindTexture,(GLenum,GLuint)); LOAD(void,glTexParameteri,(GLenum,GLenum,GLint)); LOAD(void,glTexImage2D,(GLenum,GLint,GLint,GLsizei,GLsizei,GLint,GLenum,GLenum,const void*));
 LOAD(void,glGenBuffers,(GLsizei,GLuint*)); LOAD(void,glBindBuffer,(GLenum,GLuint)); LOAD(void,glBufferData,(GLenum,GLsizeiptr,const void*,GLenum)); LOAD(void,glVertexAttribPointer,(GLuint,GLint,GLenum,GLboolean,GLsizei,const void*)); LOAD(void,glEnableVertexAttribArray,(GLuint)); LOAD(void,glDrawArrays,(GLenum,GLint,GLsizei)); LOAD(void,glReadPixels,(GLint,GLint,GLsizei,GLsizei,GLenum,GLenum,void*));
 LOAD(GLint,glGetUniformLocation,(GLuint,const GLchar*)); LOAD(void,glUniform1i,(GLint,GLint)); LOAD(void,glUniform1f,(GLint,GLfloat));
 printf("Vendor=%s Renderer=%s Version=%s\n",glGetString(GL_VENDOR),glGetString(GL_RENDERER),glGetString(GL_VERSION));
 const char *src[]={"attribute vec2 pos; uniform float z; void main(){gl_Position=vec4(pos,z,1.0);}","precision mediump float; uniform sampler2D tex; uniform float alpha; void main(){gl_FragColor=vec4(texture2D(tex,vec2(0.5)).rgb,alpha);}"};
 GLuint p=glCreateProgram(); for(int i=0;i<2;i++){STEP(i?"Fragment shader":"Vertex shader"); GLuint s=glCreateShader(i?GL_FRAGMENT_SHADER:GL_VERTEX_SHADER); glShaderSource(s,1,&src[i],NULL);glCompileShader(s); GLint ok=0;glGetShaderiv(s,GL_COMPILE_STATUS,&ok);if(!ok){char log[2048]={0};glGetShaderInfoLog(s,sizeof log,NULL,log);puts(log);return 6;}glAttachShader(p,s);}
 STEP("Link");glBindAttribLocation(p,0,"pos");glLinkProgram(p);GLint ok=0;glGetProgramiv(p,GL_LINK_STATUS,&ok);if(!ok){char log[2048]={0};glGetProgramInfoLog(p,sizeof log,NULL,log);puts(log);return 7;}glUseProgram(p);CHECK("Shaders");
 int width,height;SDL_GL_GetDrawableSize(w,&width,&height);if(width<2||height<2)return 8;glViewport(0,0,width,height);
 STEP("Texture and VBO");GLuint t,b;unsigned char red[]={255,0,0,255},green[]={0,255,0,255};float v[]={-1,-1,1,-1,0,1};glGenTextures(1,&t);glBindTexture(GL_TEXTURE_2D,t);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,1,1,0,GL_RGBA,GL_UNSIGNED_BYTE,red);glGenBuffers(1,&b);glBindBuffer(GL_ARRAY_BUFFER,b);glBufferData(GL_ARRAY_BUFFER,sizeof v,v,GL_STATIC_DRAW);glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,0,0);glEnableVertexAttribArray(0);glUniform1i(glGetUniformLocation(p,"tex"),0);GLint z=glGetUniformLocation(p,"z"),a=glGetUniformLocation(p,"alpha");CHECK("Texture/VBO");
 unsigned char px[4];
 STEP("Textured triangle");glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LESS);glUniform1f(z,0);glUniform1f(a,1);glDrawArrays(GL_TRIANGLES,0,3);glReadPixels(width/2,height/2,1,1,GL_RGBA,GL_UNSIGNED_BYTE,px);CHECK("Triangle");printf("Triangle pixel=%u,%u,%u\n",px[0],px[1],px[2]);if(px[0]<220||px[1]>30)return 9;
 STEP("Depth rejection");glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,1,1,0,GL_RGBA,GL_UNSIGNED_BYTE,green);glUniform1f(z,0.5f);glDrawArrays(GL_TRIANGLES,0,3);glReadPixels(width/2,height/2,1,1,GL_RGBA,GL_UNSIGNED_BYTE,px);CHECK("Depth");printf("Depth pixel=%u,%u,%u\n",px[0],px[1],px[2]);if(px[0]<220||px[1]>30)return 10;
 STEP("Alpha blending");glDisable(GL_DEPTH_TEST);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glUniform1f(a,0.5f);glDrawArrays(GL_TRIANGLES,0,3);glReadPixels(width/2,height/2,1,1,GL_RGBA,GL_UNSIGNED_BYTE,px);CHECK("Blend");printf("Blend pixel=%u,%u,%u\n",px[0],px[1],px[2]);if(px[0]<100||px[0]>155||px[1]<100||px[1]>155)return 11;
 STEP("Swap");SDL_GL_SwapWindow(w);STEP("Cleanup");SDL_GL_DeleteContext(c);SDL_DestroyWindow(w);SDL_Quit();STEP("PASS GLES2");return 0;
}
