#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef unsigned U;
extern int CGLChoosePixelFormat(int*,void**,int*),CGLCreateContext(void*,void*,void**),CGLSetCurrentContext(void*),CGLDescribePixelFormat(void*,int,int,int*);
extern const char*glGetString(U);
extern U glGetError(void),glCheckFramebufferStatusEXT(U);
extern void glGenFramebuffersEXT(int,U*),glBindFramebufferEXT(U,U),glFramebufferTexture2DEXT(U,U,U,U,int),glGenTextures(int,U*),glBindTexture(U,U),glTexParameteri(U,U,int),glTexImage2D(U,int,int,int,int,int,U,U,const void*),glReadPixels(int,int,int,int,U,U,void*),glViewport(int,int,int,int),glOrtho(double,double,double,double,double,double),glEnable(U),glEnableClientState(U),glVertexPointer(int,U,int,const void*),glTexCoordPointer(int,U,int,const void*),glDrawArrays(U,int,int),glFinish(void);
void initGL(void){
int a[]={73,8,24,0},n=0,acc=0;void *p=0,*c=0;
int e=CGLChoosePixelFormat(a,&p,&n);printf("pixelFormat %d n %d\n",e,n);if(!p)exit(1);
CGLDescribePixelFormat(p,0,73,&acc);
if(CGLCreateContext(p,NULL,&c)||CGLSetCurrentContext(c))exit(2);
printf("accelerated=%d %s %s %s\n",acc,glGetString(0x1f00),glGetString(0x1f01),glGetString(0x1f02));
}
