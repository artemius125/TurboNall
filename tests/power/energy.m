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
#import <ApplicationServices/ApplicationServices.h>
#import <Foundation/Foundation.h>
#include <mach/mach_time.h>
#include <time.h>
enum {C=148,R=34,W=C*9,H=R*21,A=1024,B=128,T=3553,F=0x8d40};
static U atlas[B][A],cpu[H][W],gpu[H][W],ref[H][W],tiles[384][21][9];
static CTLineRef lines[96];
static U colors[]={0xd7e2ee,0x71dacc,0xffbb60,0xb998ff};
CGContextRef bitmap(void*data,int w,int h){
CGContextRef g=CGBitmapContextCreate(data,w,h,8,w*4,CGColorSpaceCreateDeviceRGB(),kCGImageAlphaPremultipliedLast);
CGContextSetShouldSmoothFonts(g,0);CGContextSetRGBFillColor(g,16/255.,21/255.,30/255.,1);CGContextFillRect(g,CGRectMake(0,0,w,h));return g;}
void glyph(CGContextRef g,int t,int x,int y){
U fg=colors[t/96];CTLineRef l=lines[t%96];
CGContextSetRGBFillColor(g,(fg>>16)/255.,((fg>>8)&255)/255.,(fg&255)/255.,1);
double w=CTLineGetTypographicBounds(l,NULL,NULL,NULL);
CGContextSetTextMatrix(g,CGAffineTransformMake(w>9.25?9/w:1,0,0,1,0,0));
CGContextSetTextPosition(g,x,y+7);CTLineDraw(l,g);}
CGContextRef ctx;
void makeAtlas(){
NSURL *url=[NSURL fileURLWithPath:@"Mono.ttf"];
CTFontManagerRegisterFontsForURL((CFURLRef)url,kCTFontManagerScopeProcess,NULL);
CTFontRef font=CTFontCreateWithName(CFSTR("JetBrainsMonoNLNFM-Regular"),15,NULL);
NSLog(@"font %@",CTFontCopyPostScriptName(font));
NSDictionary *attrs=[NSDictionary dictionaryWithObjectsAndKeys:(id)font,(id)kCTFontAttributeName,[NSNumber numberWithBool:YES],(id)kCTForegroundColorFromContextAttributeName,nil];
CGContextRef g=bitmap(atlas,A,B);ctx=bitmap(ref,W,H);
for(int i=0;i<96;i++){
NSString *s=i==95?@"Я":[NSString stringWithFormat:@"%c",i+32];
lines[i]=CTLineCreateWithAttributedString(CFAttributedStringCreate(NULL,(CFStringRef)s,(CFDictionaryRef)attrs));}
for(int t=0;t<384;t++){
int x=t%96*9,y=t/96*21;
CGContextSaveGState(g);CGContextClipToRect(g,CGRectMake(x,B-y-21,9,21));
glyph(g,t,x,B-y-21);CGContextRestoreGState(g);}
CGContextFlush(g);
for(int t=0;t<384;t++)for(int k=0;k<21;k++)memcpy(tiles[t][k],&atlas[t/96*21+k][t%96*9],36);
}
typedef struct {short x,y;float u,v;} Vertex;
Vertex vert[C*R*4];
void texture(U id,int w,int h,void *data){
glBindTexture(T,id);glTexParameteri(T,10241,9728);glTexParameteri(T,10240,9728);
glTexImage2D(T,0,0x8058,w,h,0,6408,5121,data);}
void setup(){
initGL();U tex[2],fb;glGenTextures(2,tex);texture(tex[0],W,H,NULL);
glGenFramebuffersEXT(1,&fb);glBindFramebufferEXT(F,fb);glFramebufferTexture2DEXT(F,0x8ce0,T,tex[0],0);
U st=glCheckFramebufferStatusEXT(F);printf("FBO %x\n",st);if(st!=0x8cd5)exit(4);
texture(tex[1],A,B,atlas);glEnable(T);glViewport(0,0,W,H);glOrtho(0,W,0,H,-1,1);
glEnableClientState(32884);glEnableClientState(32888);
glVertexPointer(2,5122,sizeof(Vertex),vert);glTexCoordPointer(2,5126,sizeof(Vertex),&vert[0].u);}
int cells[R+128][C];
void populate(){
const char *s="guest@mac ~/src $ clang -O2 main.c && ./demo  |  [OK]  0123456789  ~!@#$%^&*()_+-={}[]:;<>?/  ";
for(int r=0;r<R+128;r++)for(int c=0;c<C;c++)
cells[r][c]=96*((r+c/12)%4)+(c==0?95:(r%3==0?((c*17+r)%95):s[c%strlen(s)]-32));}
void draw(int mode,int rows,int frame){
Vertex *p=vert;
if(mode==1){
for(int r=0;r<rows;r++)for(int k=0;k<21;k++)for(int c=0;c<C;c++){
int t=cells[r+frame%128][c];memcpy(&cpu[r*21+k][c*9],tiles[t][k],36);}
return;}
if(mode==0){CGContextSetRGBFillColor(ctx,16/255.,21/255.,30/255.,1);CGContextFillRect(ctx,CGRectMake(0,H-rows*21,W,rows*21));}
for(int r=0;r<rows;r++)for(int c=0;c<C;c++){
int t=cells[r+frame%128][c],x=c*9,y=r*21;
if(mode==0){if(t%96)glyph(ctx,t,x,H-y-21);}

else{
float u=t%96*9./A,v=t/96*21./B,a=u+9./A,b=v+21./B;
*p++=(Vertex){x,y,u,v};*p++=(Vertex){x+9,y,a,v};*p++=(Vertex){x+9,y+21,a,b};*p++=(Vertex){x,y+21,u,b};}}
if(mode==0)CGContextFlush(ctx);
if(mode==2){glDrawArrays(7,0,p-vert);glFinish();}}
double ms(){mach_timebase_info_data_t t;mach_timebase_info(&t);return mach_absolute_time()*(double)t.numer/t.denom/1e6;}
void verifyPixels(){
glReadPixels(0,0,W,H,6408,5121,gpu);
int hist[9]={0};int d=0,f=0,n=0;for(int y=0;y<H;y++)for(int x=0;x<W;x++){d+=gpu[y][x]!=cpu[y][x];if(gpu[y][x]!=ref[y][x]){f++;hist[x%9]++;}n+=gpu[y][x]!=0xff1e1510;}
printf("error=%x diffCPU=%d diffCT=%d ink=%d\n",glGetError(),d,f,n);
for(int i=0;i<9;i++)printf("%d ",hist[i]);puts("");FILE *o=fopen("out.rgba","wb");fwrite(gpu,1,sizeof gpu,o);fclose(o);}
#include <unistd.h>
int main(int argc,char **argv){
 NSAutoreleasePool *pool=[NSAutoreleasePool new];makeAtlas();int m=atoi(argv[1]),r=atoi(argv[2]);
 if(m==2)setup();populate();
 double start=ms();clock_t before=clock();
 for(int k=0;k<240;k++){
 if(m)draw(m,r,k);
 double left=start+1000.*(k+1)/30-ms();if(left>0)usleep((int)(left*1000));
 }
 printf("done %d %d %.1f %.2f %u\n",m,r,ms()-start,1000.*(clock()-before)/CLOCKS_PER_SEC,cpu[0][0]);
 [pool drain];return 0;
}
