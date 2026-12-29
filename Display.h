// AppKit 10.6 ABI declarations for systems without the optional OpenGL headers.
#import <IOKit/ps/IOPowerSources.h>
#import <IOKit/ps/IOPSKeys.h>
@interface NSOpenGLPixelFormat : NSObject
-(id)initWithAttributes:(const unsigned *)attrs;
@end
@interface NSOpenGLContext : NSObject
-(id)initWithFormat:(NSOpenGLPixelFormat*)format shareContext:(NSOpenGLContext*)other;
-(void)setView:(NSView*)v;
-(void)clearDrawable;
-(void)update;
-(void)flushBuffer;
-(void)makeCurrentContext;
+(void)clearCurrentContext;
-(void)setValues:(const int *)value forParameter:(int)param;
@end
extern void glViewport(int,int,int,int),glMatrixMode(unsigned),glLoadIdentity(void);
extern void glOrtho(double,double,double,double,double,double);
extern void glClearColor(float,float,float,float),glClear(unsigned),glEnable(unsigned);
extern void glGenTextures(int,unsigned*),glDeleteTextures(int,const unsigned*),glBindTexture(unsigned,unsigned);
extern void glTexParameteri(unsigned,unsigned,int),glTexImage2D(unsigned,int,int,int,int,int,unsigned,unsigned,const void*);
extern void glTexSubImage2D(unsigned,int,int,int,int,int,unsigned,unsigned,const void*);
extern void glBegin(unsigned),glEnd(void),glTexCoord2i(int,int),glVertex2i(int,int);
extern unsigned glGetError(void);
extern void glScissor(int,int,int,int),glDisable(unsigned);
static BOOL onMains(void){
    CFTypeRef info=IOPSCopyPowerSourcesInfo();
    if(!info)return NO;
    CFArrayRef sources=IOPSCopyPowerSourcesList(info);
    BOOL result=NO;
    if(sources){
        for(CFIndex i=0;i<CFArrayGetCount(sources);i++){
            CFDictionaryRef data=IOPSGetPowerSourceDescription(info,CFArrayGetValueAtIndex(sources,i));
            CFStringRef s=data?CFDictionaryGetValue(data,CFSTR(kIOPSPowerSourceStateKey)):NULL;
            if(s&&CFEqual(s,CFSTR(kIOPSACPowerValue)))result=YES;
        }
        CFRelease(sources);
    }
    CFRelease(info);return result;
}
static BOOL acPower;
static int rendererMode(void){return (int)[[NSUserDefaults standardUserDefaults] integerForKey:@"Renderer"];}
static BOOL wantsGPU(void){int m=rendererMode();return m==2||(m==0&&acPower);}
typedef struct {
    NSOpenGLContext *gl;
    unsigned texture;
    int w,h;
    BOOL failed;
} Presenter;
static void detachGL(Presenter *p){
    if(!p->gl)return;
    [p->gl makeCurrentContext];
    if(p->texture)glDeleteTextures(1,&p->texture);
    [NSOpenGLContext clearCurrentContext];[p->gl clearDrawable];[p->gl release];
    memset(p,0,sizeof(*p));
}
// Keep the identical Core Text raster in both modes. GPU mode presents it
// directly into the window, without a framebuffer readback.
static BOOL present(Presenter *p,NSView *view,Frame *f,int left,int top,unsigned bg,int edge,unsigned accent){
    if(p->failed||!f->valid)return NO;
    const unsigned textureRect=0x84f5;
    if(!p->gl){
        unsigned attrs[]={73,5,8,24,0};
        NSOpenGLPixelFormat *fmt=[[NSOpenGLPixelFormat alloc] initWithAttributes:attrs];
        if(fmt)p->gl=[[NSOpenGLContext alloc] initWithFormat:fmt shareContext:nil];
        [fmt release];
        if(!p->gl){p->failed=YES;return NO;}
        [p->gl setView:view];[p->gl makeCurrentContext];
        int interval=1;[p->gl setValues:&interval forParameter:222];
        glGenTextures(1,&p->texture);glBindTexture(textureRect,p->texture);
        glTexParameteri(textureRect,10241,9728);glTexParameteri(textureRect,10240,9728);
        glEnable(textureRect);
    }
    [p->gl makeCurrentContext];[p->gl update];
    int w=f->width,h=f->height;
    if(p->w!=w||p->h!=h){
        glTexImage2D(textureRect,0,0x8058,w,h,0,6408,5121,f->pixels);
        p->w=w;p->h=h;
    }else if(f->bottom>f->top){
        glTexSubImage2D(textureRect,0,0,f->top,w,f->bottom-f->top,6408,5121,f->pixels+4*w*f->top);
    }
    f->bottom=0;f->top=h;
    int vw=[view bounds].size.width,vh=[view bounds].size.height;
    glViewport(0,0,vw,vh);glMatrixMode(5889);glLoadIdentity();glOrtho(0,vw,0,vh,-1,1);
    glMatrixMode(5888);glLoadIdentity();
    glClearColor((bg>>16)/255.f,((bg>>8)&255)/255.f,(bg&255)/255.f,1);glClear(16384);
    if(edge>=0){
        glEnable(0x0c11);glScissor(edge,top-28,2,28);
        glClearColor((accent>>16)/255.f,((accent>>8)&255)/255.f,(accent&255)/255.f,1);
        glClear(16384);glDisable(0x0c11);
    }
    glBegin(7);
    glTexCoord2i(0,0);glVertex2i(left,top);
    glTexCoord2i(w,0);glVertex2i(left+w,top);
    glTexCoord2i(w,h);glVertex2i(left+w,top-h);
    glTexCoord2i(0,h);glVertex2i(left,top-h);
    glEnd();
    if(glGetError()){detachGL(p);p->failed=YES;return NO;}
    [p->gl flushBuffer];[NSOpenGLContext clearCurrentContext];return YES;
}
