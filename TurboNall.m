#include <sys/select.h>
#import <AppKit/NSPanel.h>
#import <AppKit/NSTextField.h>
#import <AppKit/NSApplication.h>
#import <AppKit/NSWindow.h>
#import <AppKit/NSView.h>
#import <AppKit/NSFont.h>
#import <AppKit/NSGraphicsContext.h>
#import <AppKit/NSMenu.h>
#import <AppKit/NSMenuItem.h>
#import <AppKit/NSPasteboard.h>
#import <AppKit/NSColor.h>
#import <AppKit/NSScreen.h>
#import <AppKit/NSEvent.h>
#import <AppKit/NSImage.h>
#import <AppKit/NSAlert.h>
#import <ApplicationServices/ApplicationServices.h>
#import <AppKit/NSAttributedString.h>
#import <AppKit/NSBezierPath.h>
#include <util.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <errno.h>
#include <math.h>
#include "vterm.h"

#include "Frame.h"
#include "Display.h"
#import <AppKit/NSOpenPanel.h>
#import <AppKit/NSWorkspace.h>
#import <AppKit/NSTabView.h>
#import <AppKit/NSTabViewItem.h>
#import <AppKit/NSSplitView.h>
#import <AppKit/NSStringDrawing.h>
#define Defaults [NSUserDefaults standardUserDefaults]
static unsigned backgrounds[]={0x10151e,0x002b36,0xfaf8ef};
static unsigned foregrounds[]={0xd7e2ee,0x93a1a1,0x263442};
static unsigned carets[]={0x8de4d2,0xffac55,0x497ddd,0xec5365};
static int theme,caretColor,caretShape,spacing;
#define BG backgrounds[theme]
#define FG foregrounds[theme]
static NSDictionary *launchProfile;
static void closeTerminal(id t);
static void updateCaption(id t);
#define PAD 4
static int historyLimit(void){
    int values[]={1000,4000,10000,20000};
    return values[[[NSUserDefaults standardUserDefaults] integerForKey:@"HistoryIndex"]&3];
}
#define HISTORY historyLimit()
static NSString *identity=nil,*directory=nil,*localTool=nil;
static BOOL fileTransfer=NO;
static NSString *face=@"JetBrainsMonoNLNFM-Regular";
static NSString *startProgram=nil,*remote=nil,*port=nil;
@interface Terminal : NSView <NSWindowDelegate> {
@public
    VTerm *vt;
    VTermScreen *screen;
    int fd,pid,cols,rows,px,cw,ch,offset,first,last,shape;
    BOOL cursor,mouse,alt,dragging,isSSH,highContrast;
    unsigned readable[256];
    NSMutableArray *tiles;
    NSMutableData *packet,*payload;
    NSMutableDictionary *params;
    NSMutableArray *history;
    NSMutableData *queue;
    NSMutableDictionary *cache;
    NSFont *font;
    Frame canvas;
    Presenter presenter;
    NSString *queryText;
    NSDictionary *session;
    NSWindow *owner;
    NSString *caption,*matchStatus;
    NSMutableIndexSet *marks;
    NSMutableData *matches;
    NSInteger matchIndex;
    NSTimer *blinkTimer;
    BOOL blinkOff;
    BOOL manualChange;
    int wake[2];
    BOOL monitoring;
    volatile int wantWrite;
    unsigned char tail[4];
    int tailCount;
}
-(void)start;
-(void)configureDisplay;
-(void)clearFind:(id)sender;
-(void)windowWillClose:(NSNotification*)n;
-(void)insertTextSafely:(NSString*)s;
-(void)showFind:(id)sender;
-(void)refreshFrame;
-(void)pollPTY:(id)sender;
-(void)flush;
-(void)send:(const char*)s length:(size_t)n;
@end
static void output(const char *s,size_t n,void *u){[(Terminal*)u send:s length:n];}
#include "Graphics.h"
static int prop(VTermProp p,VTermValue *v,void *u){
    Terminal *t=u;
    switch(p){
    case VTERM_PROP_CURSORVISIBLE:t->cursor=v->boolean;break;
    case VTERM_PROP_CURSORSHAPE:t->shape=v->number;break;
    case VTERM_PROP_ALTSCREEN:removeTiles(t,0);t->alt=v->boolean;t->offset=0;t->first=-1;break;
    case VTERM_PROP_MOUSE:t->mouse=v->number!=0;break;
    case VTERM_PROP_TITLE:
        if(v->string.final && v->string.initial && v->string.len<200){
            NSString *s=[[[NSString alloc] initWithBytes:v->string.str length:v->string.len encoding:NSUTF8StringEncoding] autorelease];
            if([s length]){[t->caption release];t->caption=[s copy];updateCaption(t);}
        }break;
    default:break;
    }return 1;
}
static int push(int n,const VTermScreenCell *c,void *u){
    Terminal *t=u;
    if(t->alt)return 0;
    t->canvas.scroll++;
    for(Tile *tile in t->tiles)tile->y--;
    [t->history addObject:[NSData dataWithBytes:c length:n*sizeof(*c)]];
    while([t->history count]>HISTORY)[t->history removeObjectAtIndex:0];
    if(t->offset)t->offset=MIN(t->offset+1,(int)[t->history count]);
    return 1;
}
static int clearHistory(void *u){Terminal *t=u;[t->history removeAllObjects];t->offset=0;return 1;}
static int osc(int cmd,VTermStringFragment f,void *u){
    if((cmd==10||cmd==11||cmd==12)&&f.len==1&&*f.str=='?'){
        unsigned c=cmd==11?BG:FG;
        char s[80];int n=snprintf(s,sizeof(s),"\033]%d;rgb:%04x/%04x/%04x\033\\",cmd,(c>>16)*257,((c>>8)&255)*257,(c&255)*257);
        output(s,n,u);return 1;
    }return 0;
}
static int damage(VTermRect r,void *u){
    Terminal *t=u;
    if(r.start_row==0&&r.end_row>=t->rows&&r.start_col==0&&r.end_col>=t->cols&&[t->tiles count])removeTiles(t,0);
    if(t->offset||[t->tiles count])[t setNeedsDisplay:YES];
    return 1;
}
static VTermScreenCallbacks callbacks={.damage=damage,.settermprop=prop,.sb_pushline=push,.sb_clear=clearHistory};
static int query(const char *leader,const long args[],int n,const char *intermed,char command,void *u){
    Terminal *t=u;
    if(command!='t'||n<1||leader||intermed)return 0;
    int a=args[0],x,y;
    if(a==14){x=t->cw*t->cols;y=t->ch*t->rows;}
    else if(a==16){x=t->cw;y=t->ch;}
    else if(a==18){x=t->cols;y=t->rows;}
    else return 0;
    char b[64];int l=snprintf(b,sizeof b,"\033[%d;%d;%dt",a-10,y,x);output(b,l,t);return 1;
}
static VTermStateFallbacks extra={.osc=osc,.apc=kitty,.dcs=sixel,.csi=query};
// Optional contrast correction is restricted to indexed ink on the default
// background. Keep RGB, application backgrounds and the VTerm palette intact.
static double linearComponent(unsigned value){
    double x=(value&255)/255.;
    return x<=.04045?x/12.92:pow((x+.055)/1.055,2.4);
}
static double luminance(unsigned x){
    return .2126*linearComponent(x>>16)+.7152*linearComponent(x>>8)+.0722*linearComponent(x);
}
static unsigned readableInk(unsigned fg,unsigned bg){
    double base=luminance(bg)+.05;
    unsigned end=base>.23?0:255;
    for(unsigned i=0;i<=32;i++){
        unsigned result=0;
        for(int shift=0;shift<=16;shift+=8)
            result|=((((fg>>shift)&255)*(32-i)+end*i)/32)<<shift;
        double inkLevel=luminance(result)+.05;
        if(inkLevel>=4.5*base||base>=4.5*inkLevel)return result;
    }
    return fg;
}
static VTermColor color(unsigned x){VTermColor c;vterm_color_rgb(&c,x>>16,x>>8,x);return c;}
static unsigned rgb(VTermScreen *s,VTermColor c){
    vterm_screen_convert_color_to_rgb(s,&c);
    return c.rgb.red*65536+c.rgb.green*256+c.rgb.blue;
}
static void ink(CGContextRef g,unsigned x){
    CGContextSetRGBFillColor(g,(x>>16)/255.,((x>>8)&255)/255.,(x&255)/255.,1);
}
// Single-line box drawing uses the same pixel center in all adjacent cells.
static BOOL frameGlyph(CGContextRef g,unsigned code,int x,int y,int w,int h){
    int mask=0;
    switch(code){
        case 0x2500:mask=3;break;case 0x2502:mask=12;break;
        case 0x250c:case 0x256d:mask=10;break;
        case 0x2510:case 0x256e:mask=9;break;
        case 0x2514:case 0x2570:mask=6;break;
        case 0x2518:case 0x256f:mask=5;break;
        case 0x251c:mask=14;break;case 0x2524:mask=13;break;
        case 0x252c:mask=11;break;case 0x2534:mask=7;break;
        case 0x253c:mask=15;break;
        default:return NO;
    }
    int mx=x+(w-1)/2,my=y+(h-1)/2;
    if(code>=0x256d){
        int dx=mask&1?-1:1,dy=mask&4?1:-1;
        int r=MIN(4,w/2-1);
        CGContextSaveGState(g);
        CGContextSetLineWidth(g,1);
        CGContextMoveToPoint(g,dx<0?x:x+w,my+.5);
        CGContextAddLineToPoint(g,mx+.5+dx*r,my+.5);
        CGContextAddQuadCurveToPoint(g,mx+.5,my+.5,mx+.5,my+.5+dy*r);
        CGContextAddLineToPoint(g,mx+.5,dy<0?y:y+h);
        CGContextStrokePath(g);CGContextRestoreGState(g);
        return YES;
    }
    if(mask&1)CGContextFillRect(g,CGRectMake(x,my,mx-x+1,1));
    if(mask&2)CGContextFillRect(g,CGRectMake(mx,my,x+w-mx,1));
    if(mask&4)CGContextFillRect(g,CGRectMake(mx,my,1,y+h-my));
    if(mask&8)CGContextFillRect(g,CGRectMake(mx,y,1,my-y+1));
    return YES;
}
static NSString *glyph(VTermScreenCell c){
    int n=0;while(n<VTERM_MAX_CHARS_PER_CELL&&c.chars[n]&&c.chars[n]!=UINT32_MAX)n++;
    if(!n)return @" ";
    return [[[NSString alloc] initWithBytes:c.chars length:n*4 encoding:NSUTF32LittleEndianStringEncoding] autorelease]?:@" ";
}
@implementation Terminal
-(BOOL)acceptsFirstResponder{return YES;}
-(BOOL)becomeFirstResponder{
    if(vt)vterm_state_focus_in(vterm_obtain_state(vt));
    blinkOff=NO;manualChange=YES;[self setNeedsDisplay:YES];return YES;
}
-(BOOL)resignFirstResponder{
    if(vt)vterm_state_focus_out(vterm_obtain_state(vt));
    manualChange=YES;[self setNeedsDisplay:YES];return YES;
}
-(void)metrics{
    font=[NSFont fontWithName:face size:px]?:[NSFont fontWithName:@"Menlo" size:px];
    [font retain];
    cw=ceil(px*.60);ch=ceil(px*1.35)+spacing;
    [cache removeAllObjects];
}
-(void)layoutGrid{
    if(cw<1||ch<1)return;
    NSSize size=[self bounds].size;
    int x=MAX(10,(int)(size.width-2*PAD)/cw),y=MAX(3,(int)(size.height-2*PAD)/ch);
    if(x==cols&&y==rows)return;
    if(matches)[self clearFind:nil];
    canvas.valid=NO;cols=x;rows=y;offset=0;first=-1;
    if(vt){
        vterm_set_size(vt,rows,cols);
        struct winsize ws={rows,cols,cols*cw,rows*ch};
        ioctl(fd,TIOCSWINSZ,&ws);
        [self setNeedsDisplay:YES];
    }
}
-(void)setFrameSize:(NSSize)size{
    [super setFrameSize:size];
    if(vt){[self layoutGrid];[self setNeedsDisplay:YES];}
}
-(void)viewWillMoveToWindow:(NSWindow*)w{
    if(!w)detachGL(&presenter);
    [super viewWillMoveToWindow:w];
}
-(void)tick:(NSTimer*)timer{
    if(![[self window] isKeyWindow]||[[self window]firstResponder]!=self||offset||!cursor)return;
    blinkOff=!blinkOff;manualChange=YES;[self setNeedsDisplay:YES];
}
-(void)configureDisplay{
    [blinkTimer invalidate];blinkTimer=nil;blinkOff=NO;
    if([Defaults boolForKey:@"Blink"])
        blinkTimer=[NSTimer scheduledTimerWithTimeInterval:0.6 target:self selector:@selector(tick:) userInfo:nil repeats:YES];
    VTermColor fg=color(FG),bg=color(BG);
    vterm_screen_set_default_colors(screen,&fg,&bg);
    unsigned dark[]={0x202632,0xf57886,0x83d8aa,0xecc582,0x75afff,0xcba6ff,0x66d4db,0xd7e2ee,0x758499,0xff99a5,0xa0eac0,0xffda98,0x9bc5ff,0xe1baff,0x95edf1,0xffffff};
    unsigned light[]={0x18202c,0xa52a38,0x20613a,0x875500,0x12488a,0x672099,0x00646a,0x546370,0x707070,0xc52c38,0x128734,0x936300,0x2659bb,0x893eb5,0x007788,0xffffff};
    for(int i=0;i<16;i++){VTermColor c=color(theme==2?light[i]:dark[i]);vterm_state_set_palette_color(vterm_obtain_state(vt),i,&c);}
    highContrast=[Defaults boolForKey:@"Contrast"];
    if(highContrast)for(int i=0;i<256;i++){
        VTermColor c;vterm_color_indexed(&c,i);readable[i]=readableInk(rgb(screen,c),BG);
    }
}
-(void)changeSize:(int)x{
    discardFrame(&canvas);[font release];px=MAX(10,MIN(x,36));[self metrics];[self layoutGrid];[self setNeedsDisplay:YES];
}
-(void)bigger:(id)s{[self changeSize:px+1];}
-(void)smaller:(id)s{[self changeSize:px-1];}
-(void)normal:(id)s{[self changeSize:(int)[[NSUserDefaults standardUserDefaults] integerForKey:@"Size"]?:15];}
-(void)start{
    fd=-1;px=(int)[[NSUserDefaults standardUserDefaults] integerForKey:@"Size"]?:15;cursor=YES;first=-1;
    tiles=[NSMutableArray new];params=[NSMutableDictionary new];
    packet=[NSMutableData new];payload=[NSMutableData new];
    history=[NSMutableArray new];queue=[NSMutableData new];cache=[NSMutableDictionary new];
    [self metrics];[self layoutGrid];
    vt=vterm_new(rows,cols);vterm_set_utf8(vt,1);
    screen=vterm_obtain_screen(vt);
    vterm_screen_enable_altscreen(screen,1);
    vterm_screen_set_damage_merge(screen,VTERM_DAMAGE_SCREEN);
    vterm_screen_set_callbacks(screen,&callbacks,self);
    vterm_screen_set_unrecognised_fallbacks(screen,&extra,self);
    vterm_output_set_callback(vt,output,self);
    vterm_screen_reset(screen,1);
    [self configureDisplay];
    session=[[NSDictionary alloc]initWithObjectsAndKeys:launchProfile?:[NSDictionary dictionary],@"Profile",
        [NSNumber numberWithBool:fileTransfer],@"SFTP",directory?:@"",@"Directory",nil];
    caption=[(remote?:@"Локальный") copy];
    struct winsize ws={rows,cols,cols*cw,rows*ch};
    const char *path=[startProgram fileSystemRepresentation];
    const char *dst=[remote UTF8String],*service=[port UTF8String];
    const char *key=[identity fileSystemRepresentation],*cwd=[directory fileSystemRepresentation],*program=[localTool fileSystemRepresentation];
    BOOL agent=[[NSUserDefaults standardUserDefaults] boolForKey:@"Agent"];
    isSSH=dst!=NULL;
    pid=forkpty(&fd,NULL,NULL,&ws);
    if(pid==0){
        signal(SIGCHLD,SIG_DFL);
        setenv("TERM","xterm-256color",1);setenv("COLORTERM","truecolor",1);
        setenv("TERM_PROGRAM","TurboNall",1);setenv("LANG","en_US.UTF-8",1);
        setenv("PATH","/opt/local/bin:/opt/local/sbin:/usr/local/bin:/usr/bin:/bin:/usr/sbin:/sbin",1);
        if(!cwd||chdir(cwd)<0)chdir(getenv("HOME"));
        setenv("PS1","\\[\033[38;5;80m\\]\\u@\\h\\[\033[0m\\]  \\[\033[38;5;111m\\]\\w\\[\033[0m\\]  \\$ ",1);
        if(dst){
            const char *args[16];int n=0;
            args[n++]=fileTransfer?"/opt/local/bin/sftp":"/opt/local/bin/ssh";
            if(service&&*service){args[n++]=fileTransfer?"-P":"-p";args[n++]=service;}
            if(key&&*key){args[n++]="-i";args[n++]=key;args[n++]="-o";args[n++]="IdentitiesOnly=yes";}
            if(agent){args[n++]="-o";args[n++]="AddKeysToAgent=yes";}
            args[n++]="--";args[n++]=dst;args[n]=NULL;
            execv(args[0],(char *const*)args);
            perror("ssh");sleep(3);
        }
        else if(program)execl(program,program,(char*)0);
        else if(path)execl(path,path,(char*)0);
        else execl("/bin/bash","bash","-i",(char*)0);
        _exit(127);
    }
    if(pid<0){NSRunAlertPanel(@"TurboNall",@"Не удалось запустить терминал",nil,nil,nil);return;}
    fcntl(fd,F_SETFL,O_NONBLOCK);fcntl(fd,F_SETFD,FD_CLOEXEC);
    if(pipe(wake)<0){NSRunAlertPanel(@"TurboNall",@"Не удалось запустить обработку ввода",nil,nil,nil);return;}
    for(int i=0;i<2;i++){fcntl(wake[i],F_SETFD,FD_CLOEXEC);fcntl(wake[i],F_SETFL,O_NONBLOCK);}
    int copy=dup(fd);
    if(copy<0||copy>=FD_SETSIZE||wake[0]>=FD_SETSIZE){
        if(copy>=0)close(copy);close(wake[0]);close(wake[1]);
        NSRunAlertPanel(@"TurboNall",@"Слишком много открытых файлов",nil,nil,nil);return;
    }
    fcntl(copy,F_SETFD,FD_CLOEXEC);
    monitoring=YES;
    [NSThread detachNewThreadSelector:@selector(monitor:) toTarget:self withObject:[NSNumber numberWithInt:copy]];
}
// Old Darwin PTYs can miss kqueue edges. Block in level-triggered select
// on a duplicate descriptor, and let the main thread own libvterm and AppKit.
-(void)monitor:(NSNumber*)number{
    NSAutoreleasePool *pool=[NSAutoreleasePool new];
    pid_t child=pid;
    int p=[number intValue],control=wake[0];fcntl(p,F_SETFD,FD_CLOEXEC);
    while(p>=0){
        fd_set readset,writeset;FD_ZERO(&readset);FD_ZERO(&writeset);
        FD_SET(control,&readset);FD_SET(p,&readset);
        if(wantWrite)FD_SET(p,&writeset);
        int n=select(MAX(p,control)+1,&readset,&writeset,NULL,NULL);
        if(n<0){if(errno==EINTR)continue;break;}
        if(FD_ISSET(control,&readset)){
            char msg[16];ssize_t count=read(control,msg,sizeof msg);
            if(!count)break;
            if(count>0&&memchr(msg,'X',count))break;
        }
        if(FD_ISSET(p,&readset)||FD_ISSET(p,&writeset)){
            NSAutoreleasePool *inner=[NSAutoreleasePool new];
            [self performSelectorOnMainThread:@selector(pollPTY:) withObject:nil waitUntilDone:YES];
            [inner drain];
        }
    }
    close(p);close(control);if(child>0)while(waitpid(child,NULL,0)<0&&errno==EINTR){}
    [pool drain];
}
-(void)stopIO{
    if(monitoring){monitoring=NO;write(wake[1],"X",1);close(wake[1]);}
}
-(void)flush{
    while(fd>=0&&[queue length]){
        ssize_t n=write(fd,[queue bytes],[queue length]);
        if(n<0&&errno==EINTR)continue;
        if(n<=0){if(monitoring&&!wantWrite&&errno==EAGAIN){wantWrite=1;write(wake[1],"W",1);}break;}
        [queue replaceBytesInRange:NSMakeRange(0,n) withBytes:NULL length:0];
    }
    if(![queue length])wantWrite=0;
}
-(void)send:(const char*)s length:(size_t)n{
    if(fd<0)return;
    [queue appendBytes:s length:n];[self flush];
}
-(void)pollPTY:(id)tm{
    if(fd<0||!monitoring)return;
    [self flush];unsigned char buf[16388];BOOL changed=NO;
    for(int k=0;k<16;k++){
        memcpy(buf,tail,tailCount);
        ssize_t n=read(fd,buf+tailCount,16384);
        if(n>0){
            n+=tailCount;tailCount=0;
            // Keep incomplete UTF-8 at PTY boundaries until its continuation arrives.
            ssize_t start=n-1;
            while(start>0&&n-start<4&&(buf[start]&0xc0)==0x80)start--;
            unsigned b=buf[start];
            int need=(b>=0xf0&&b<=0xf4)?4:(b>=0xe0&&b<0xf0)?3:(b>=0xc2&&b<0xe0)?2:1;
            if(n-start<need){tailCount=n-start;memcpy(tail,buf+start,tailCount);n=start;}
            if(n>0){vterm_input_write(vt,(const char*)buf,n);changed=YES;}
        }
        else if(n<0&&(errno==EAGAIN||errno==EINTR))break;
        else {
            if(pid>0 && isSSH){
                [self stopIO];close(fd);fd=-1;pid=0;
                const char *msg="\r\n\033[0m[Сеанс завершён. ⌘W — закрыть, ⌘R — переподключиться.]\r\n";
                if(matches)[self clearFind:nil];
                vterm_input_write(vt,msg,strlen(msg));vterm_screen_flush_damage(screen);
                cursor=NO;[self refreshFrame];
                [self setNeedsDisplay:YES];return;
            }
            closeTerminal(self);return;
        }
    }
    if(changed){
        if(matches)[self clearFind:nil];
        vterm_screen_flush_damage(screen);
        [self refreshFrame];
    }
}
-(void)windowDidBecomeKey:(NSNotification*)n{if(vt)vterm_state_focus_in(vterm_obtain_state(vt));}
-(void)windowDidResignKey:(NSNotification*)n{if(vt)vterm_state_focus_out(vterm_obtain_state(vt));}
-(void)windowWillClose:(NSNotification*)n{
    [blinkTimer invalidate];blinkTimer=nil;
    detachGL(&presenter);
    [self stopIO];
    if(fd>=0){close(fd);fd=-1;}
    if(pid>0){if(waitpid(pid,NULL,WNOHANG)==0)kill(pid,SIGHUP);pid=0;}
}
-(void)dealloc{
    detachGL(&presenter);[self stopIO];discardFrame(&canvas);
    if(vt)vterm_free(vt);
    [tiles release];[params release];[packet release];[payload release];
    [session release];[caption release];[matchStatus release];[marks release];[matches release];
    [queryText release];[history release];[queue release];[cache release];[font release];[super dealloc];
}
-(VTermScreenCell)cell:(int)r col:(int)c{
    VTermScreenCell x={0};x.width=1;x.bg=color(BG);x.fg=color(FG);
    r-=offset;
    if(r>=0)vterm_screen_get_cell(screen,(VTermPos){r,c},&x);
    else if(-r<=[history count]){
        NSData *d=[history objectAtIndex:[history count]+r];
        if((c+1)*sizeof(x)<=[d length])x=((VTermScreenCell*)[d bytes])[c];
    }return x;
}
-(void)paint:(PixelCell*)d context:(CGContextRef)g at:(int)x bottom:(int)y{
    if([cache count]>8192)[cache removeAllObjects];
    VTermScreenCell a=d->cell;
    int w=MAX(1,a.width)*cw;
    unsigned fg=d->fg,shapeHere=d->caret;
            unsigned code=a.chars[0];
            if(code>32&&!a.attrs.conceal){
                ink(g,fg);
                if(code>=0x256d&&code<=0x2570)CGContextSetRGBStrokeColor(g,(fg>>16)/255.,((fg>>8)&255)/255.,(fg&255)/255.,1);
                if(frameGlyph(g,code,x,y,w,ch)){}
                else if(code>=0x2589&&code<=0x258f){
                    CGContextFillRect(g,CGRectMake(x,y,round(w*(0x2590-code)/8.),ch));
                }else if(code==0x2590||code==0x2595){
                    int j=round(w*(code==0x2590?.5:.125));CGContextFillRect(g,CGRectMake(x+w-j,y,j,ch));
                }else if(code==0x2502||code==0x2503){
                    int j=code==0x2502?1:3;CGContextFillRect(g,CGRectMake(x+(w-j)/2,y,j,ch));
                }else if(code==0x2500||code==0x2501){
                    int j=code==0x2500?1:3;CGContextFillRect(g,CGRectMake(x,y+(ch-j)/2,w,j));
                }else if(code>=0x2581&&code<=0x2588){
                    CGContextFillRect(g,CGRectMake(x,y,w,round(ch*(code-0x2580)/8.)));
                }else if(code==0x2580){
                    CGContextFillRect(g,CGRectMake(x,y+round(ch*.5),w,ch-round(ch*.5)));
                }else{
                    NSString *s=glyph(a);
                    CTLineRef line=(CTLineRef)[cache objectForKey:s];
                    if(!line){
                        NSDictionary *attrs=[NSDictionary dictionaryWithObjectsAndKeys:font,(id)kCTFontAttributeName,[NSNumber numberWithBool:YES],(id)kCTForegroundColorFromContextAttributeName,nil];
                        NSAttributedString *str=[[NSAttributedString alloc] initWithString:s attributes:attrs];
                        line=CTLineCreateWithAttributedString((CFAttributedStringRef)str);
                        [cache setObject:(id)line forKey:s];CFRelease(line);[str release];
                    }
                    CGFloat width=CTLineGetTypographicBounds(line,NULL,NULL,NULL);
                    CGContextSetTextMatrix(g,CGAffineTransformMake(width>w+.25?w/width:1,0,a.attrs.italic?.18:0,1,0,0));
                    int baseline=y+round((ch-px)*.5+px*.26);
                    CGContextSetTextPosition(g,x,baseline);CTLineDraw(line,g);
                    if(a.attrs.bold){CGContextSetTextPosition(g,x+.55,baseline);CTLineDraw(line,g);}
                }
            }
            ink(g,fg);
            if(a.attrs.underline)CGContextFillRect(g,CGRectMake(x,y+1,w,1));
            if(a.attrs.strike)CGContextFillRect(g,CGRectMake(x,y+ch/2,w,1));
            if(shapeHere>=2){ink(g,carets[caretColor]);CGContextFillRect(g,CGRectMake(x,y,shapeHere==2?w:2,shapeHere==2?2:ch));}
}
#include "Render.h"
#include "Search.h"
-(void)scroll:(int)d{
    offset=MAX(0,MIN((int)[history count],offset+d));first=-1;manualChange=YES;[self setNeedsDisplay:YES];
}
-(void)keyDown:(NSEvent*)e{
    NSString *s=[e charactersIgnoringModifiers];if(![s length])return;
    unsigned u=[s characterAtIndex:0],f=[e modifierFlags];
    if(matches&&u==27){[self clearFind:nil];return;}
    if(f&NSCommandKeyMask){[super keyDown:e];return;}
    int m=((f&NSControlKeyMask)?4:0)|((f&NSAlternateKeyMask)?2:0)|((f&NSShiftKeyMask)?1:0);
    // Ctrl shortcuts in a Cyrillic layout use their physical ANSI positions.
    if((m&4)&&u>=0x400&&u<=0x52f){
        static const char keys[51]={[0]='a',[1]='s',[2]='d',[3]='f',[4]='h',[5]='g',[6]='z',[7]='x',[8]='c',[9]='v',[11]='b',[12]='q',[13]='w',[14]='e',[15]='r',[16]='y',[17]='t',[30]=']',[31]='o',[32]='u',[33]='[',[34]='i',[35]='p',[37]='l',[38]='j',[40]='k',[42]=92,[45]='n',[46]='m'};
        unsigned short key=[e keyCode];
        if(key<sizeof keys&&keys[key])u=keys[key];
    }
    if((m&1)&&(u==NSPageUpFunctionKey||u==NSPageDownFunctionKey)&&!alt){[self scroll:u==NSPageUpFunctionKey?rows:-rows];return;}
    if(offset||first>=0)[self scroll:-offset];
    int k=0;
    switch(u){
    case 13:case 3:k=VTERM_KEY_ENTER;break;
    case 25:case 9:k=VTERM_KEY_TAB;break;
    case 127:case 8:k=VTERM_KEY_BACKSPACE;break;
    case 27:k=VTERM_KEY_ESCAPE;break;
    case NSUpArrowFunctionKey:k=VTERM_KEY_UP;break;
    case NSDownArrowFunctionKey:k=VTERM_KEY_DOWN;break;
    case NSLeftArrowFunctionKey:k=VTERM_KEY_LEFT;break;
    case NSRightArrowFunctionKey:k=VTERM_KEY_RIGHT;break;
    case NSHomeFunctionKey:k=VTERM_KEY_HOME;break;
    case NSEndFunctionKey:k=VTERM_KEY_END;break;
    case NSDeleteFunctionKey:k=VTERM_KEY_DEL;break;
    case NSInsertFunctionKey:k=VTERM_KEY_INS;break;
    case NSPageUpFunctionKey:k=VTERM_KEY_PAGEUP;break;
    case NSPageDownFunctionKey:k=VTERM_KEY_PAGEDOWN;break;
    }
    if(u>=NSF1FunctionKey&&u<=NSF20FunctionKey)k=VTERM_KEY_FUNCTION(u-NSF1FunctionKey+1);
    if(k)vterm_keyboard_key(vt,k,m);
    else if((m&4)&&((u>='a'&&u<='z')||(u>='@'&&u<='_')||u==' ')){
        char bytes[]={27,u&31};[self send:bytes+((m&2)?0:1) length:(m&2)?2:1];
    }
    else if(m&6)vterm_keyboard_unichar(vt,u,m&6);
    else {const char *b=[[e characters] UTF8String];if(b)[self send:b length:strlen(b)];}
}
-(void)paste:(id)sender{
    NSString *s=[[NSPasteboard generalPasteboard] stringForType:NSStringPboardType];
    [self insertTextSafely:s];
}
-(void)insertTextSafely:(NSString*)s{
    if(![s length]||fd<0)return;
    if([s rangeOfCharacterFromSet:[NSCharacterSet newlineCharacterSet]].location!=NSNotFound){
        NSAlert *alert=[[[NSAlert alloc]init]autorelease];
        [alert setMessageText:@"Вставить текст с переносами строк?"];
        [alert setInformativeText:[@"Оболочка может сразу выполнить команды.\n" stringByAppendingString:[s substringToIndex:MIN(400,[s length])]]];
        [alert addButtonWithTitle:@"Отменить"];[alert addButtonWithTitle:@"Вставить"];
        if([alert runModal]!=NSAlertSecondButtonReturn||fd<0)return;
    }
    [self scroll:-offset];
    s=[s stringByReplacingOccurrencesOfString:@"\033" withString:@""];
    vterm_keyboard_start_paste(vt);[self send:[s UTF8String] length:[s lengthOfBytesUsingEncoding:NSUTF8StringEncoding]];vterm_keyboard_end_paste(vt);
}
-(void)copy:(id)sender{
    if(first<0)return;
    NSMutableString *s=[NSMutableString string];
    int begin=MIN(first,last),end=MAX(first,last);
    for(int i=begin;i<=end;i++){
        VTermScreenCell a=[self cell:i/cols col:i%cols];
        if(a.chars[0]!=UINT32_MAX)[s appendString:glyph(a)];
        if(i%cols==cols-1||i==end){
            while([s hasSuffix:@" "])[s deleteCharactersInRange:NSMakeRange([s length]-1,1)];
            if(i<end)[s appendString:@"\n"];
        }
    }
    NSPasteboard *p=[NSPasteboard generalPasteboard];[p declareTypes:[NSArray arrayWithObject:NSStringPboardType] owner:nil];[p setString:s forType:NSStringPboardType];
}
-(int)point:(NSEvent*)e report:(BOOL)b{
    NSPoint p=[self convertPoint:[e locationInWindow] fromView:nil];
    int r=MAX(0,MIN(rows-1,(int)([self bounds].size.height-PAD-p.y)/ch));
    int c=MAX(0,MIN(cols-1,((int)p.x-PAD)/cw));
    if(b)vterm_mouse_move(vt,r,c,0);
    return r*cols+c;
}
-(void)mouseDown:(NSEvent*)e{
    [[self window]makeFirstResponder:self];updateCaption(self);
    dragging=!mouse||([e modifierFlags]&NSShiftKeyMask);
    int i=[self point:e report:!dragging];
    if(dragging){first=last=i;manualChange=YES;[self setNeedsDisplay:YES];}
    else vterm_mouse_button(vt,1,1,0);
}
-(void)mouseDragged:(NSEvent*)e{last=[self point:e report:!dragging];if(dragging){manualChange=YES;[self setNeedsDisplay:YES];}}
-(void)mouseUp:(NSEvent*)e{if(!dragging)vterm_mouse_button(vt,1,0,0);else if(first==last){first=-1;manualChange=YES;[self setNeedsDisplay:YES];}}
-(void)mouseMoved:(NSEvent*)e{if(mouse)[self point:e report:YES];}
-(void)scrollWheel:(NSEvent*)e{
    CGFloat d=[e deltaY];if(!d)return;
    int n=MIN(8,MAX(1,(int)ceil(fabs(d))));
    if(mouse&&!([e modifierFlags]&NSShiftKeyMask)){
        [self point:e report:YES];
        while(n--){vterm_mouse_button(vt,d>0?4:5,1,0);vterm_mouse_button(vt,d>0?4:5,0,0);}
    }else if(alt){while(n--)vterm_keyboard_key(vt,d>0?VTERM_KEY_UP:VTERM_KEY_DOWN,0);}
    else [self scroll:d>0?n:-n];
}
@end
#include "Workspace.h"
#include "Controls.h"
#include "Files.h"
static NSMenu *menu(NSString *name){
    NSMenu *m=[[[NSMenu alloc] initWithTitle:name] autorelease];
    NSMenuItem *item=[[NSApp mainMenu] addItemWithTitle:name action:NULL keyEquivalent:@""];
    [item setSubmenu:m];return m;
}
@implementation App
#include "Settings.h"
#include "Library.h"
#include "Profiles.h"
-(void)installRecent:(NSMenu*)m{
    recent=[[NSMenu alloc] initWithTitle:@"Недавние подключения"];
    [[m addItemWithTitle:@"Недавние подключения" action:NULL keyEquivalent:@""] setSubmenu:recent];
}
-(void)openDirectory:(id)sender{
    NSOpenPanel *p=[NSOpenPanel openPanel];[p setCanChooseDirectories:YES];[p setCanChooseFiles:NO];
    [p setAllowsMultipleSelection:NO];[p setPrompt:@"Открыть"];
    if([p runModal]==NSOKButton){directory=[p filename];[self newWindow:nil];}
}
-(void)openTool:(id)sender{
    localTool=[sender representedObject];[self newWindow:nil];
}
-(void)openFolder:(NSPasteboard*)pb userData:(NSString*)data error:(NSString**)error{
    NSArray *paths=[pb propertyListForType:NSFilenamesPboardType];
    if(![paths count])return;
    NSString *path=[paths objectAtIndex:0];BOOL dir=NO;
    if([[NSFileManager defaultManager]fileExistsAtPath:path isDirectory:&dir]){
        directory=dir?path:[path stringByDeletingLastPathComponent];[self newWindow:nil];[NSApp activateIgnoringOtherApps:YES];
    }
}
-(void)openConfig:(id)sender{
    NSString *d=[@"~/.ssh" stringByExpandingTildeInPath];
    if([[NSFileManager defaultManager]fileExistsAtPath:d])[[NSWorkspace sharedWorkspace]openFile:d];
    else NSRunAlertPanel(@"Папка ~/.ssh ещё не создана",@"Здесь можно хранить конфигурацию OpenSSH и ключи.",nil,nil,nil);
}
-(void)newWindow:(id)sender{
    Workspace *w=newWorkspace();
    [w addSession:NO];[w makeKeyAndOrderFront:nil];
}
-(void)newTab:(id)sender{
    Workspace *w=currentWorkspace();
    if(w)[w addSession:NO];else [self newWindow:nil];
}
-(void)menuNeedsUpdate:(NSMenu*)m{
    [m removeAllItems];
    Workspace *w=currentWorkspace();
    if(!w){[m addItemWithTitle:@"Нет открытых вкладок" action:NULL keyEquivalent:@""];return;}
    for(NSTabViewItem *item in [w->tabs tabViewItems]){
        NSMenuItem *entry=[m addItemWithTitle:([w->fullLabels objectForKey:[item identifier]]?:[item label]) action:@selector(selectListedTab:) keyEquivalent:@""];
        [entry setTarget:w];[entry setRepresentedObject:[item identifier]];
        if(item==[w->tabs selectedTabViewItem])[entry setState:NSOnState];
    }
}
-(void)closeActive:(id)sender{
    Workspace *w=currentWorkspace();
    if(w)[w closePane:nil];else [[NSApp keyWindow]performClose:nil];
}
-(NSApplicationTerminateReply)applicationShouldTerminate:(NSApplication*)app{
    if(![self allowDiscard])return NSTerminateCancel;
    saveWindows();return NSTerminateNow;
}
-(void)connectSSH:(id)sender{
    NSAlert *a=[[[NSAlert alloc] init] autorelease];
    [a setMessageText:@"Подключение по SSH"];
    [a setInformativeText:@"Введите user@host или псевдоним из настроек SSH. По умолчанию порт берётся из настроек SSH."];
    [a addButtonWithTitle:@"Подключиться"];[a addButtonWithTitle:@"Отменить"];
    NSView *box=[[[NSView alloc] initWithFrame:NSMakeRect(0,0,360,26)] autorelease];
    NSTextField *h=[[[NSTextField alloc] initWithFrame:NSMakeRect(0,2,280,22)] autorelease];
    NSTextField *p=[[[NSTextField alloc] initWithFrame:NSMakeRect(288,2,72,22)] autorelease];
    [[h cell] setPlaceholderString:@"user@host"];[[p cell] setPlaceholderString:@"Порт"];
    NSUserDefaults *defaults=[NSUserDefaults standardUserDefaults];
    [h setStringValue:[defaults stringForKey:@"Host"]?:@""];
    [p setStringValue:[defaults stringForKey:@"Port"]?:@""];
    [box addSubview:h];[box addSubview:p];[a setAccessoryView:box];
    [h setNextKeyView:p];[a layout];[[a window] setInitialFirstResponder:h];[[a window]makeFirstResponder:h];[h selectText:nil];
    while([a runModal]==NSAlertFirstButtonReturn){
        NSString *host=[[h stringValue] stringByTrimmingCharactersInSet:[NSCharacterSet whitespaceAndNewlineCharacterSet]];
        NSString *num=[p stringValue];
        if(!addressOK(host,num)){
            BOOL badPort=!addressOK(@"host",num);
            [a setInformativeText:badPort?@"Введите порт от 1 до 65535 или оставьте поле пустым.":@"Проверьте адрес сервера."];
            NSTextField *invalid=badPort?p:h;
            [[a window]setInitialFirstResponder:invalid];[invalid selectText:nil];continue;
        }
        [defaults setObject:host forKey:@"Host"];[defaults setObject:num forKey:@"Port"];
        [self openProfile:[NSDictionary dictionaryWithObjectsAndKeys:host,@"Name",host,@"Host",num,@"Port",nil] sftp:NO];break;
    }
}
-(void)applicationDidFinishLaunching:(NSNotification*)n{
    loadStyle();
    hosts=[[NSMutableArray alloc]initWithArray:[Defaults arrayForKey:@"Servers"]?:[NSArray array]];
    NSString *last=[Defaults stringForKey:@"Host"];
    if(![Defaults objectForKey:@"Servers"]&&[last length]){
        [hosts addObject:[NSDictionary dictionaryWithObjectsAndKeys:last,@"Name",last,@"Host",[Defaults stringForKey:@"Port"]?:@"",@"Port",nil]];
        [self persist];
    }
    [self rebuildRecent];[NSApp setServicesProvider:self];
    BOOL restored=!startProgram&&[Defaults boolForKey:@"Restore"]&&restoreWindows();
    if(!startProgram&&[Defaults boolForKey:@"StartBook"])[self showBook:nil];else if(!restored)[self newWindow:nil];
    [NSApp activateIgnoringOtherApps:YES];
}
-(BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication*)app{return YES;}
-(BOOL)applicationShouldHandleReopen:(NSApplication*)app hasVisibleWindows:(BOOL)b{if(!b)[self newWindow:nil];return YES;}
@end
int main(int argc,char **argv){
    NSAutoreleasePool *pool=[NSAutoreleasePool new];

    [NSApplication sharedApplication];
    [Defaults registerDefaults:[NSDictionary dictionaryWithObjectsAndKeys:[NSNumber numberWithInt:15],@"Size",[NSNumber numberWithInt:1],@"HistoryIndex",[NSArray array],@"Recent",nil]];
    acPower=onMains();
    CFRunLoopSourceRef power=IOPSNotificationCreateRunLoopSource(powerChanged,NULL);
    if(power){CFRunLoopAddSource(CFRunLoopGetMain(),power,kCFRunLoopCommonModes);CFRelease(power);}
    if(argc==3&&!strcmp(argv[1],"-e")&&argv[2][0]=='/')startProgram=[NSString stringWithUTF8String:argv[2]];
    NSString *file=[[NSBundle mainBundle] pathForResource:@"Mono" ofType:@"ttf"];
    if(file)CTFontManagerRegisterFontsForURL((CFURLRef)[NSURL fileURLWithPath:file],kCTFontManagerScopeProcess,NULL);
    App *app=[App new];[NSApp setDelegate:app];[NSApp setMainMenu:[[[NSMenu alloc] initWithTitle:@""] autorelease]];
    NSMenu *m=menu(@"TurboNall");
    [m addItemWithTitle:@"О программе TurboNall" action:@selector(orderFrontStandardAboutPanel:) keyEquivalent:@""];
    [m addItem:[NSMenuItem separatorItem]];
    [[m addItemWithTitle:@"Настройки…" action:@selector(preferences:) keyEquivalent:@","]setTarget:app];
    [m addItem:[NSMenuItem separatorItem]];
    [m addItemWithTitle:@"Скрыть TurboNall" action:@selector(hide:) keyEquivalent:@"h"];
    [m addItemWithTitle:@"Завершить TurboNall" action:@selector(terminate:) keyEquivalent:@"q"];
    m=menu(@"Терминал");
    [[m addItemWithTitle:@"Новое окно" action:@selector(newWindow:) keyEquivalent:@"n"]setTarget:app];
    [[m addItemWithTitle:@"Новая вкладка" action:@selector(newTab:) keyEquivalent:@"t"]setTarget:app];
    [[m addItemWithTitle:@"Открыть папку…" action:@selector(openDirectory:) keyEquivalent:@"o"]setTarget:app];
    [m addItemWithTitle:@"Разделить вкладку" action:@selector(splitPane:) keyEquivalent:@"d"];
    [m addItem:[NSMenuItem separatorItem]];
    [m addItemWithTitle:@"Предыдущая вкладка" action:@selector(previousTab:) keyEquivalent:@"["];
    [m addItemWithTitle:@"Следующая вкладка" action:@selector(nextTab:) keyEquivalent:@"]"];
    NSMenu *tabList=[[[NSMenu alloc]initWithTitle:@"Все вкладки"]autorelease];
    [tabList setDelegate:(id)app];
    [[m addItemWithTitle:@"Все вкладки" action:NULL keyEquivalent:@""]setSubmenu:tabList];
    [[m addItemWithTitle:@"Скрыть вкладки" action:@selector(toggleStrip:) keyEquivalent:@"t"]setKeyEquivalentModifierMask:NSCommandKeyMask|NSShiftKeyMask];
    [m addItem:[NSMenuItem separatorItem]];
    [[m addItemWithTitle:@"Закрыть панель или вкладку" action:@selector(closeActive:) keyEquivalent:@"w"]setTarget:app];
    [[m addItemWithTitle:@"Закрыть окно" action:@selector(performClose:) keyEquivalent:@"w"]setKeyEquivalentModifierMask:NSCommandKeyMask|NSShiftKeyMask];
    m=menu(@"Сеанс");
    [[m addItemWithTitle:@"Серверы…" action:@selector(showBook:) keyEquivalent:@"b"]setTarget:app];
    [[m addItemWithTitle:@"Подключиться по SSH…" action:@selector(connectSSH:) keyEquivalent:@"k"] setTarget:app];
    [m addItemWithTitle:@"Переподключиться" action:@selector(reconnect:) keyEquivalent:@"r"];
    [app installRecent:m];
    [[m addItemWithTitle:@"Показать ~/.ssh в Finder" action:@selector(openConfig:) keyEquivalent:@""]setTarget:app];
    m=menu(@"Правка");[m addItemWithTitle:@"Скопировать" action:@selector(copy:) keyEquivalent:@"c"];
    [m addItemWithTitle:@"Вставить" action:@selector(paste:) keyEquivalent:@"v"];
    [m addItem:[NSMenuItem separatorItem]];
    [m addItemWithTitle:@"Найти…" action:@selector(showFind:) keyEquivalent:@"f"];
    [m addItemWithTitle:@"Найти ещё" action:@selector(findNext:) keyEquivalent:@"g"];
    [m addItemWithTitle:@"Завершить поиск" action:@selector(clearFind:) keyEquivalent:@""];
    [[m addItemWithTitle:@"Избранные команды…" action:@selector(snippets:) keyEquivalent:@"j"]setTarget:app];
    [m addItemWithTitle:@"Очистить историю прокрутки" action:@selector(clearScrollback:) keyEquivalent:@""];
    m=menu(@"Вид");[m addItemWithTitle:@"Увеличить шрифт" action:@selector(bigger:) keyEquivalent:@"="];
    [m addItemWithTitle:@"Уменьшить шрифт" action:@selector(smaller:) keyEquivalent:@"-"];
    [m addItemWithTitle:@"Исходный размер" action:@selector(normal:) keyEquivalent:@"0"];
    m=menu(@"Инструменты");
    for(NSString *path in [NSArray arrayWithObjects:@"/usr/bin/top",@"/usr/bin/vim",@"/usr/bin/nano",@"/usr/bin/screen",@"/opt/local/bin/python3.12",@"/opt/local/bin/htop",@"/opt/local/bin/tmux",@"/opt/local/bin/mc",@"/opt/local/bin/nvim",nil]){
        if(![[NSFileManager defaultManager]isExecutableFileAtPath:path])continue;
        NSMenuItem *item=[m addItemWithTitle:[path lastPathComponent] action:@selector(openTool:) keyEquivalent:@""];
        [item setTarget:app];[item setRepresentedObject:path];[item setToolTip:@"Запустить в новом окне терминала"];
    }
    m=menu(@"Окно");[NSApp setWindowsMenu:m];
    [m addItemWithTitle:@"Свернуть" action:@selector(performMiniaturize:) keyEquivalent:@"m"];
    [m addItemWithTitle:@"Изменить масштаб" action:@selector(performZoom:) keyEquivalent:@""];
    [NSApp run];[pool drain];return 0;
}
