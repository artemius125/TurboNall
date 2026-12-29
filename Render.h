// Compose into a persistent, opaque device-RGB surface. Keep AppKit's
// window backing store for exposure and overlay graphics independently.
-(BOOL)isOpaque{return YES;}
-(void)refreshFrame{
    if(!vt||!cw||!ch)return;
    Frame *f=&canvas;
    int width=cols*cw,height=rows*ch;
    if(f->cols!=cols||f->rows!=rows||f->cw!=cw||f->ch!=ch){
        discardFrame(f);
        f->width=width;f->height=height;f->cols=cols;f->rows=rows;f->cw=cw;f->ch=ch;
        f->front=calloc(rows*cols,sizeof(PixelCell));f->next=calloc(rows*cols,sizeof(PixelCell));
        f->pixels=calloc(width*height,4);
        CGColorSpaceRef space=CGColorSpaceCreateDeviceRGB();
        f->ctx=CGBitmapContextCreate(f->pixels,width,height,8,width*4,space,kCGImageAlphaPremultipliedLast);
        CGColorSpaceRelease(space);
        if(!f->front||!f->next||!f->pixels||!f->ctx){discardFrame(f);return;}
        CGContextSetShouldSmoothFonts(f->ctx,false);
    }
    VTermPos pos;vterm_state_get_cursorpos(vterm_obtain_state(vt),&pos);
    int top=[self bounds].size.height-PAD;
    BOOL active=!owner||[owner firstResponder]==self;
    memset(f->next,0,rows*cols*sizeof(PixelCell));
    for(int i=0;i<rows*cols;i++){
        int r=i/cols,c=i%cols;
        PixelCell *d=f->next+i;
        if(!offset)vterm_screen_get_cell(screen,(VTermPos){r,c},&d->cell);
        else d->cell=[self cell:r col:c];
        VTermScreenCell *a=&d->cell;
        d->fg=VTERM_COLOR_IS_DEFAULT_FG(&a->fg)?FG:rgb(screen,a->fg);
        d->bg=VTERM_COLOR_IS_DEFAULT_BG(&a->bg)?BG:rgb(screen,a->bg);
        if(highContrast&&!a->attrs.reverse&&VTERM_COLOR_IS_DEFAULT_BG(&a->bg)&&
           VTERM_COLOR_IS_INDEXED(&a->fg)&&!VTERM_COLOR_IS_DEFAULT_FG(&a->fg))
            d->fg=readable[a->fg.indexed.idx];
        if(a->attrs.reverse){unsigned tmp=d->fg;d->fg=d->bg;d->bg=tmp;}
        if(marks&&[marks containsIndex:([history count]-offset)*cols+i]){d->bg=0xf5c764;d->fg=0x141414;}
        if(first>=0&&i>=MIN(first,last)&&i<=MAX(first,last)){d->bg=0x34537e;d->fg=0xffffff;}
        if(active&&!offset&&!blinkOff&&cursor&&pos.row==r&&pos.col==c){
            d->caret=caretShape?:shape?:1;
            if(d->caret==1){d->bg=carets[caretColor];d->fg=BG;}
        }
    }
    // Move existing rows only when the scrollback callback signals a full scroll.
    // The following comparison also repairs partial scroll regions.
    if(f->valid&&f->scroll>0&&f->scroll<rows&&!offset){
        int d=f->scroll;
        f->top=0;f->bottom=height;
        memmove(f->front,f->front+d*cols,(rows-d)*cols*sizeof(PixelCell));
        memmove(f->pixels,f->pixels+d*ch*width*4,(rows-d)*ch*width*4);
        [self setNeedsDisplay:YES];
    }
    f->scroll=0;
    for(int r=0;r<rows;r++){
        PixelCell *a=f->next+r*cols,*old=f->front+r*cols;
        if(f->valid&&!memcmp(a,old,sizeof(PixelCell)*cols))continue;
        int y=height-(r+1)*ch;
        f->top=MIN(f->top,r*ch);f->bottom=MAX(f->bottom,(r+1)*ch);
        for(int c=0;c<cols;){
            if(f->valid&&!memcmp(a+c,old+c,sizeof(PixelCell))){c++;continue;}
            int l=MAX(0,c-1),end=c+1;
            while(end<cols&&(!f->valid||memcmp(a+end,old+end,sizeof(PixelCell))))end++;
            if(l&&a[l].cell.chars[0]==UINT32_MAX)l--;
            int h=MIN(cols,end+1);
            if(h<cols&&a[h].cell.chars[0]==UINT32_MAX)h++;
            CGContextSaveGState(f->ctx);
            CGContextClipToRect(f->ctx,CGRectMake(l*cw,y,(h-l)*cw,ch));
            // Consecutive cells of the same colour share a background fill.
            for(int j=l;j<h;){
                int b=j++;while(j<h&&(a[j].bg==a[b].bg||a[j].cell.chars[0]==UINT32_MAX))j++;
                ink(f->ctx,a[b].bg);CGContextFillRect(f->ctx,CGRectMake(b*cw,y,(j-b)*cw,ch));
            }
            for(int j=l;j<h;j++){
                PixelCell *d=a+j;
                unsigned code=d->cell.chars[0];
                if(code==UINT32_MAX)continue;
                if(code<=32&&!d->cell.attrs.underline&&!d->cell.attrs.strike&&d->caret<2)continue;
                // Only cache fixed-width single glyphs. Wide and composed glyphs
                // keep the full Core Text path, with neighbouring cells redrawn.
                BOOL simple=code>32&&code<127&&!d->cell.chars[1]&&!d->cell.attrs.italic&&!d->cell.attrs.bold&&d->cell.width==1;
                Stamp *s=&f->stamp[(code*31u+d->fg*17u+d->bg*7u+d->caret)%STAMPS];
                unsigned char *dst=f->pixels+4*(r*ch*width+j*cw);
                if(simple&&s->pixels&&!memcmp(&s->key,d,sizeof(*d))){
                    for(int k=0;k<ch;k++)memcpy(dst+k*width*4,s->pixels+k*cw*4,cw*4);
                }else{
                    [self paint:d context:f->ctx at:j*cw bottom:y];
                    if(simple){
                        if(!s->pixels)s->pixels=malloc(ch*cw*4);
                        if(s->pixels){
                            s->key=*d;
                            for(int k=0;k<ch;k++)memcpy(s->pixels+k*cw*4,dst+k*width*4,cw*4);
                        }
                    }
                }
            }
            CGContextRestoreGState(f->ctx);
            [self setNeedsDisplayInRect:NSMakeRect(PAD+l*cw,top-(r+1)*ch,(h-l)*cw,ch)];
            c=end;
        }
    }
    PixelCell *tmp=f->next;f->next=f->front;f->front=tmp;f->valid=YES;
}
-(void)drawRect:(NSRect)dirty{
    CGContextRef g=[[NSGraphicsContext currentContext] graphicsPort];
    ink(g,BG);CGContextFillRect(g,NSRectToCGRect(dirty));
    if(!vt)return;
    if(!canvas.valid||first>=0||offset||manualChange){[self refreshFrame];manualChange=NO;}
    int top=[self bounds].size.height-PAD;
    // A short mark in the existing gutter, always on the active side of a divider.
    int edge=-1;
    NSArray *panes=[[self superview]subviews];
    if([panes count]>1&&[owner firstResponder]==self)
        edge=[panes objectAtIndex:0]==self?(int)NSWidth([self bounds])-2:0;
    if(!offset&&![tiles count]&&[[self window]alphaValue]>=1&&wantsGPU()&&present(&presenter,self,&canvas,PAD,top,BG,edge,FG))return;
    detachGL(&presenter);
    if(edge>=0){ink(g,FG);CGContextFillRect(g,CGRectMake(edge,top-28,2,28));}
    if(canvas.valid){
        CGImageRef pic=CGBitmapContextCreateImage(canvas.ctx);
        CGContextDrawImage(g,CGRectMake(PAD,top-canvas.height,canvas.width,canvas.height),pic);
        CGImageRelease(pic);
    }
    if(!offset)for(Tile *a in tiles)
        CGContextDrawImage(g,CGRectMake(PAD+a->x*cw,top-a->y*ch-a->h,a->w,a->h),a->image);
    if(offset){ink(g,0x71dacc);CGContextFillRect(g,CGRectMake([self bounds].size.width-5,PAD+(rows*ch-36)*offset/MAX(1,[history count]),3,36));}
}
