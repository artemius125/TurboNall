-(void)original:(NSRect)dirty{
    CGContextRef g=[[NSGraphicsContext currentContext] graphicsPort];
    CGContextSetShouldSmoothFonts(g,false);
    ink(g,BG);CGContextFillRect(g,NSRectToCGRect([self bounds]));
    if(!vt)return;
    VTermPos pos;vterm_state_get_cursorpos(vterm_obtain_state(vt),&pos);
    int top=[self bounds].size.height-PAD;
    if([cache count]>8192)[cache removeAllObjects];
    for(int r=0;r<rows;r++){
        int y=top-(r+1)*ch;
        if(!NSIntersectsRect(dirty,NSMakeRect(0,y,[self bounds].size.width,ch)))continue;
        for(int c=0;c<cols;c++){
            VTermScreenCell a=[self cell:r col:c];
            if(a.chars[0]==UINT32_MAX)continue;
            int x=PAD+c*cw,w=MAX(1,a.width)*cw,i=r*cols+c;
            unsigned fg=rgb(screen,a.fg),bg=rgb(screen,a.bg);
            BOOL here=!offset&&cursor&&pos.row==r&&pos.col==c;
            if(a.attrs.reverse){unsigned tmp=fg;fg=bg;bg=tmp;}
            if(first>=0&&i>=MIN(first,last)&&i<=MAX(first,last)){bg=0x34537e;fg=0xffffff;}
            if(here&&shape<2){bg=0x8de4d2;fg=BG;}
            if(bg!=BG){ink(g,bg);CGContextFillRect(g,CGRectMake(x,y,w,ch));}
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
            if(here&&shape>=2){ink(g,0x8de4d2);CGContextFillRect(g,CGRectMake(x,y,shape==2?w:2,shape==2?2:ch));}
        }
    }
    if(!offset)for(Tile *a in tiles){
        CGContextDrawImage(g,CGRectMake(PAD+a->x*cw,top-a->y*ch-a->h,a->w,a->h),a->image);
    }
    if(offset){ink(g,0x71dacc);CGContextFillRect(g,CGRectMake([self bounds].size.width-5,PAD+(rows*ch-36)*offset/MAX(1,[history count]),3,36));}
}
