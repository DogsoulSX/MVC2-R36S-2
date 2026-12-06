#include <SDL.h>
#include <stdio.h>
#include <GLES/gl.h>
#define LOAD(type,name,args) type (*name) args = (void*)SDL_GL_GetProcAddress(#name); if(!name){printf("missing %s\n",#name);return 4;}
int main(void){
 if(SDL_Init(SDL_INIT_VIDEO)<0){puts(SDL_GetError());return 1;}
 SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_ES);
 SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,1); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,1);
 SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE,16);
 SDL_Window *w=SDL_CreateWindow("MVC2 GLES1 test",0,0,640,480,SDL_WINDOW_OPENGL);
 if(!w){puts(SDL_GetError());return 2;} SDL_GLContext c=SDL_GL_CreateContext(w); if(!c){puts(SDL_GetError());return 3;}
 LOAD(const GLubyte*,glGetString,(GLenum)); LOAD(void,glGetIntegerv,(GLenum,GLint*)); LOAD(GLenum,glGetError,(void));
 LOAD(void,glViewport,(GLint,GLint,GLsizei,GLsizei)); LOAD(void,glClearColor,(GLfloat,GLfloat,GLfloat,GLfloat)); LOAD(void,glClear,(GLbitfield));
 LOAD(void,glMatrixMode,(GLenum)); LOAD(void,glLoadIdentity,(void)); LOAD(void,glEnableClientState,(GLenum)); LOAD(void,glVertexPointer,(GLint,GLenum,GLsizei,const void*)); LOAD(void,glColorPointer,(GLint,GLenum,GLsizei,const void*)); LOAD(void,glDrawArrays,(GLenum,GLint,GLsizei)); LOAD(void,glReadPixels,(GLint,GLint,GLsizei,GLsizei,GLenum,GLenum,void*));
 printf("vendor=%s\nrenderer=%s\nversion=%s\nextensions=%s\n",glGetString(GL_VENDOR),glGetString(GL_RENDERER),glGetString(GL_VERSION),glGetString(GL_EXTENSIONS));
 GLint units=0;glGetIntegerv(GL_MAX_TEXTURE_UNITS,&units);printf("texture units=%d\n",units);
 const char *names[]={"glClearDepthf","glTexEnvi","glTexEnvf","glTexEnvfv","glClientActiveTexture","glTexCoordPointer","glAlphaFunc","glDrawElements","glGenFramebuffersOES","glBindFramebufferOES","glFramebufferTexture2DOES","glGenRenderbuffersOES","glRenderbufferStorageOES","glFramebufferRenderbufferOES","glCheckFramebufferStatusOES"};
 for(unsigned i=0;i<sizeof names/sizeof *names;i++)printf("%s=%s\n",names[i],SDL_GL_GetProcAddress(names[i])?"present":"missing");
 GLfloat v[]={-1,-1,1,-1,0,1}; GLubyte colors[]={255,0,0,255,255,0,0,255,255,0,0,255}; GLubyte p[4]={0};
 int width,height;SDL_GL_GetDrawableSize(w,&width,&height);glViewport(0,0,width,height);glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT);glMatrixMode(GL_PROJECTION);glLoadIdentity();glMatrixMode(GL_MODELVIEW);glLoadIdentity();glEnableClientState(GL_VERTEX_ARRAY);glEnableClientState(GL_COLOR_ARRAY);glVertexPointer(2,GL_FLOAT,0,v);glColorPointer(4,GL_UNSIGNED_BYTE,0,colors);glDrawArrays(GL_TRIANGLES,0,3);glReadPixels(width/2,height/2,1,1,GL_RGBA,GL_UNSIGNED_BYTE,p);GLenum err=glGetError();printf("triangle pixel=%u,%u,%u,%u error=0x%x\n",p[0],p[1],p[2],p[3],err);SDL_GL_SwapWindow(w);SDL_Delay(1500);SDL_GL_DeleteContext(c);SDL_DestroyWindow(w);SDL_Quit();return err||p[0]<200||p[1]>30||p[2]>30?5:0;
}
