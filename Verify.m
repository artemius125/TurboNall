#include <time.h>
#define W (1080+2*PAD)
#define H (568+2*PAD)
static void put(Terminal*t,char*s){vterm_input_write(t->vt,s,strlen(s));}
int main(){
 NSAutoreleasePool *pool=[NSAutoreleasePool new];
 [NSApplication sharedApplication];
 NSString *path=[[[NSFileManager defaultManager]currentDirectoryPath]stringByAppendingPathComponent:@"Mono.ttf"];
 CTFontManagerRegisterFontsForURL((CFURLRef)[NSURL fileURLWithPath:path],kCTFontManagerScopeProcess,NULL);
 Terminal *t=[[Terminal alloc] initWithFrame:NSMakeRect(0,0,W,H)];[t start];
 if(t->cols!=120||t->rows!=27)return 1;
 unsigned char *pix=calloc(W*H,4);
 CGContextRef ctx=CGBitmapContextCreate(pix,W,H,8,W*4,CGColorSpaceCreateDeviceRGB(),kCGImageAlphaPremultipliedLast);
 [NSGraphicsContext setCurrentContext:[NSGraphicsContext graphicsContextWithGraphicsPort:ctx flipped:NO]];
 FILE *fp=fopen("oc.dat","rb");
 for(int mode=0;mode<7;mode++){
 if(mode==1){
 put(t,"\033[?1049l\033[?25l\033[48;2;10;10;10m\033[2J");
 for(int y=1;y<=27;y++){
 char s[400];snprintf(s,sizeof s,"\033[%d;4H\033[38;2;124;178;236m  %02d   \033[38;2;219;226;240mTurboNall   Привет, мир!    Build     ─────────   running   %%     0123456789",y,y);put(t,s);
 }}
 double times[2]={0,0};int bad=0,count=0;
 for(int k=0;k<(mode?16:1000);k++){
 NSAutoreleasePool *p=[NSAutoreleasePool new];char s[200];
 if(!mode){
 unsigned n;char buf[65536];if(!fp||!fread(&n,4,1,fp)||n>sizeof buf||!fread(buf,n,1,fp)){[p drain];break;}
 vterm_input_write(t->vt,buf,n);
 }else if(mode==6){
 snprintf(s,sizeof s,"\033[27;1H\r\nRow %d Status \033[1mПривет!\033[22m  漢字  é",k);put(t,s);
 }else for(int r=0;r<27;r++){
 if(mode==5){int n=snprintf(s,sizeof s,"\033[%d;1H",r+1);memset(s+n,(k&1)?65:66,120);s[n+120]=0;put(t,s);continue;}
 if(mode!=4&&r!=0&&r!=26)continue;
 snprintf(s,sizeof s,"\033[%d;99H%c",r+1,mode==1?'X':((k&1)?'A':'B'));put(t,s);
 if(mode==2)break;
 }
 vterm_screen_flush_damage(t->screen);
 clock_t begin=clock();
 NSRect rect=(mode==2&&k)?NSMakeRect(0,H-PAD-21,W,21):[t bounds];
 CGContextSaveGState(ctx);CGContextClipToRect(ctx,NSRectToCGRect(rect));[t original:rect];CGContextRestoreGState(ctx);CGContextFlush(ctx);
 clock_t middle=clock();
 [t refreshFrame];CGContextFlush(t->canvas.ctx);
 clock_t end=clock();
 if(!mode||k){count++;times[0]+=middle-begin;times[1]+=end-middle;}
 int differences=0;
 for(int y=0;y<567;y++){
 unsigned *old=(unsigned*)pix+(y+PAD)*W+PAD,*updated=(unsigned*)t->canvas.pixels+y*1080;
 if(memcmp(old,updated,1080*4))for(int x=0;x<1080;x++)if(old[x]!=updated[x]){
 if(!differences&&!bad)printf("mismatch mode %d frame %d at %d,%d %x %x\n",mode,k,x,y,old[x],updated[x]);
 differences++;
 }}
 if(differences)bad++;
 [p drain];
 }
 printf("mode %d frames %d original %.3f ms new %.3f ms mismatched frames %d\n",mode,count,times[0]*1000/CLOCKS_PER_SEC/count,times[1]*1000/CLOCKS_PER_SEC/count,bad);fflush(stdout);
 }
 return 0;
}
