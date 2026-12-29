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
if(mode==2){glDrawArrays(7,0,p-vert);glReadPixels(0,0,W,rows*21,6408,5121,gpu);glFinish();}}
double ms(){mach_timebase_info_data_t t;mach_timebase_info(&t);return mach_absolute_time()*(double)t.numer/t.denom/1e6;}
void verifyPixels(){
glReadPixels(0,0,W,H,6408,5121,gpu);
int hist[9]={0};int d=0,f=0,n=0;for(int y=0;y<H;y++)for(int x=0;x<W;x++){d+=gpu[y][x]!=cpu[y][x];if(gpu[y][x]!=ref[y][x]){f++;hist[x%9]++;}n+=gpu[y][x]!=0xff1e1510;}
printf("error=%x diffCPU=%d diffCT=%d ink=%d\n",glGetError(),d,f,n);
for(int i=0;i<9;i++)printf("%d ",hist[i]);puts("");FILE *o=fopen("out.rgba","wb");fwrite(gpu,1,sizeof gpu,o);fclose(o);}
int main(){
setbuf(stdout,NULL);NSAutoreleasePool *pool=[NSAutoreleasePool new];makeAtlas();puts("atlas");setup();puts("setup");populate();
for(int i=0;i<3;i++){printf("draw %d\n",i);draw(i,R,1);}verifyPixels();
for(int i=0;i<3;i++)draw(i,1,2);verifyPixels();
int sizes[]={1,8,R};
for(int j=0;j<3;j++)for(int pass=0;pass<9;pass++){
int m=2,r=sizes[j],count=m==0?210/r:40;
double start=ms();clock_t ct=clock();
for(int k=0;k<count;k++)draw(m,r,k+pass);
printf("%d %d %d %.5f %.5f\n",r,m,pass,(ms()-start)/count,1000.*(clock()-ct)/CLOCKS_PER_SEC/count);fflush(stdout);}
printf("end error %x\n",glGetError());[pool drain];return 0;}
