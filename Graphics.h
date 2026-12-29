// Inline graphics. Accept only in-band data, never server-specified file paths.
#include <zlib.h>
#define LIMIT (8*1024*1024)
@interface Tile : NSObject {
@public
    CGImageRef image;
    int x,y,w,h,ident;
}
@end
@implementation Tile
-(void)dealloc{CGImageRelease(image);[super dealloc];}
@end

static void removeTiles(Terminal *t,int ident){
    for(int i=(int)[t->tiles count]-1;i>=0;i--){
        Tile *a=[t->tiles objectAtIndex:i];
        if(!ident||ident==a->ident)[t->tiles removeObjectAtIndex:i];
    }
    [t setNeedsDisplay:YES];
}
static void place(Terminal *t,NSData *pixels,int w,int h,int bits,int cols,int rows,int ident){
    if(w<1||h<1||w>4096||h>4096||[pixels length]!=(size_t)w*h*(bits/8))return;
    CGColorSpaceRef space=CGColorSpaceCreateDeviceRGB();
    CGDataProviderRef data=CGDataProviderCreateWithCFData((CFDataRef)pixels);
    CGImageRef pic=CGImageCreate(w,h,8,bits,w*(bits/8),space,bits==24?kCGImageAlphaNone:kCGImageAlphaLast,data,NULL,false,kCGRenderingIntentDefault);
    CGDataProviderRelease(data);CGColorSpaceRelease(space);
    if(!pic)return;
    vterm_screen_flush_damage(t->screen);
    VTermPos p;vterm_state_get_cursorpos(vterm_obtain_state(t->vt),&p);
    Tile *a=[Tile new];a->image=pic;a->ident=ident;
    a->x=p.col;a->y=p.row;
    a->w=cols?cols*t->cw:w;a->h=rows?rows*t->ch:h;
    if(cols&&!rows)a->h=(int)((double)a->w*h/w);
    if(rows&&!cols)a->w=(int)((double)a->h*w/h);
    if(ident)removeTiles(t,ident);
    if([t->tiles count]>=8)[t->tiles removeObjectAtIndex:0];
    [t->tiles addObject:a];[a release];[t setNeedsDisplay:YES];
}
static BOOL gather(Terminal *t,VTermStringFragment f){
    if(f.initial)[t->packet setLength:0];
    if([t->packet length]+f.len>LIMIT){[t->packet setLength:LIMIT+1];return NO;}
    if(f.len)[t->packet appendBytes:f.str length:f.len];
    return f.final;
}
static NSData *unbase(NSData *data){
    NSMutableData *out=[NSMutableData dataWithLength:[data length]*3/4+3];
    unsigned v=0,n=0,k=0;unsigned char *dst=[out mutableBytes];const unsigned char *src=[data bytes];
    for(unsigned i=0;i<[data length];i++){
        unsigned ch=src[i];if(ch=='=')break;
        int b=ch>='A'&&ch<='Z'?ch-'A':ch>='a'&&ch<='z'?ch-'a'+26:ch>='0'&&ch<='9'?ch-'0'+52:ch=='+'?62:ch=='/'?63:-1;
        if(b<0)return nil;
        v=(v<<6)|b;n+=6;if(n>=8){n-=8;dst[k++]=v>>n;}
    }
    [out setLength:k];return out;
}
static int kitty(VTermStringFragment f,void *u){
    Terminal *t=u;if(!gather(t,f))return 1;
    const char *b=[t->packet bytes];size_t len=[t->packet length];
    if(!len||b[0]!='G')return 0;
    const char *sep=memchr(b,';',len);
    size_t hl=sep?(size_t)(sep-b):len;
    if(hl>512)return 1;
    NSString *head=[[[NSString alloc] initWithBytes:b+1 length:hl-1 encoding:NSASCIIStringEncoding] autorelease];
    int more=0;
    if(![t->payload length])[t->params removeAllObjects];
    for(NSString *pair in [head componentsSeparatedByString:@","]){
        if([pair length]<3||[pair characterAtIndex:1]!='=')continue;
        NSString *key=[pair substringToIndex:1],*val=[pair substringFromIndex:2];
        if([key isEqual:@"m"])more=[val intValue];
        else [t->params setObject:val forKey:key];
    }
    if(sep&&len>hl+1)[t->payload appendBytes:sep+1 length:len-hl-1];
    if([t->payload length]>LIMIT){[t->payload setLength:0];return 1;}
    if(more)return 1;
    NSDictionary *d=t->params;
    int ident=MAX(0,[[d objectForKey:@"i"] intValue]);
    NSString *a=[d objectForKey:@"a"];
    int bits=[[d objectForKey:@"f"] intValue]?:32;
    int w=[[d objectForKey:@"s"] intValue],h=[[d objectForKey:@"v"] intValue];
    int c=[[d objectForKey:@"c"] intValue],r=[[d objectForKey:@"r"] intValue];
    BOOL ok=NO;
    if([a isEqual:@"d"]){removeTiles(t,ident);ok=YES;}
    else if((![d objectForKey:@"t"]||[[d objectForKey:@"t"] isEqual:@"d"])&&(bits==24||bits==32)&&w>0&&h>0&&w<=4096&&h<=4096&&w*h*(bits/8)<=LIMIT&&c>=0&&c<=512&&r>=0&&r<=512){
        NSData *bytes=unbase(t->payload);uLong size=w*h*(bits/8);
        if([[d objectForKey:@"o"] isEqual:@"z"]){
            NSMutableData *raw=[NSMutableData dataWithLength:size];
            if(uncompress([raw mutableBytes],&size,[bytes bytes],[bytes length])==Z_OK)bytes=raw;else bytes=nil;
        }
        ok=[bytes length]==(size_t)w*h*(bits/8);
        if(ok&&[a isEqual:@"T"])place(t,bytes,w,h,bits,c,r,ident);
    }
    int quiet=[[d objectForKey:@"q"] intValue];
    if(ident&&quiet<2&&(!ok||!quiet)){
        char reply[96];int n=snprintf(reply,sizeof reply,"\033_Gi=%d;%s\033\\",ident,ok?"OK":"EINVAL:unsupported format");
        output(reply,n,t);
    }
    [t->payload setLength:0];return 1;
}
static int num(const unsigned char **p,const unsigned char *end){
    int n=0;
    while(*p<end&&**p>='0'&&**p<='9'){n=MIN(65535,n*10+**p-'0');(*p)++;}
    return n;
}
static int sixel(const char *cmd,size_t len,VTermStringFragment f,void *u){
    if(!len||cmd[len-1]!='q')return 0;
    // XTGETTCAP (+q) and DECRQSS ($q) are not sixel graphics.
    for(size_t i=0;i+1<len;i++)if(cmd[i]!=';'&&(cmd[i]<'0'||cmd[i]>'9'))return 0;
    Terminal *t=u;if(!gather(t,f)||![t->packet length])return 1;
    const unsigned char *p=[t->packet bytes],*end=p+[t->packet length];
    unsigned pal[256]={0,0x4444ff,0xff4444,0x44ff44,0xff44ff,0x44ffff,0xffff44,0xffffff};
    int x=0,y=0,w=0,h=0,repeat=1,idx=7,fuel=4000000;
    unsigned char *buf=calloc(2048*1024,4);if(!buf)return 1;
    while(p<end&&y<1024&&fuel>0){
        int b=*p++;
        if(b=='$')x=0;
        else if(b=='-'){x=0;y+=6;}
        else if(b=='!')repeat=MIN(2048,num(&p,end));
        else if(b=='#'||b=='"'){
            int a[5]={0},n=1;a[0]=num(&p,end);
            while(n<5&&p<end&&*p==';'){p++;a[n++]=num(&p,end);}
            if(b=='#'){
                idx=a[0]&255;
                if(n==5&&a[1]==2)pal[idx]=((MIN(100,a[2])*255/100)<<16)|((MIN(100,a[3])*255/100)<<8)|(MIN(100,a[4])*255/100);
            }else if(n>=4){w=MIN(2048,a[2]);h=MIN(1024,a[3]);}
        }else if(b>=63&&b<=126){
            while(repeat-->0&&x<2048&&fuel-->0){
                for(int k=0;k<6&&y+k<1024;k++)if((b-63)&(1<<k)){
                    unsigned char *q=buf+4*((y+k)*2048+x);
                    q[0]=pal[idx]>>16;q[1]=pal[idx]>>8;q[2]=pal[idx];q[3]=255;
                    h=MAX(h,y+k+1);
                }
                x++;w=MAX(w,x);
            }
            repeat=1;
        }
    }
    if(w&&h){
        for(int i=1;i<h;i++)memmove(buf+4*i*w,buf+4*i*2048,4*w);
        place(t,[NSData dataWithBytes:buf length:w*h*4],w,h,32,0,0,0);
    }
    free(buf);return 1;
}
