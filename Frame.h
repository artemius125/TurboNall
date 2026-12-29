// The visible cell includes the resolved palette, selection and cursor.
typedef struct {
    VTermScreenCell cell;
    unsigned fg,bg,caret;
} PixelCell;
typedef struct {
    PixelCell key;
    unsigned char *pixels;
} Stamp;
#define STAMPS 512
typedef struct {
    int top,bottom,width,height,rows,cols,cw,ch,scroll;
    PixelCell *front,*next;
    CGContextRef ctx;
    unsigned char *pixels;
    Stamp stamp[STAMPS];
    BOOL valid;
} Frame;
static void discardFrame(Frame *f){
    if(f->ctx)CGContextRelease(f->ctx);
    free(f->pixels);free(f->front);free(f->next);
    for(int i=0;i<STAMPS;i++)free(f->stamp[i].pixels);
    memset(f,0,sizeof(*f));
}
