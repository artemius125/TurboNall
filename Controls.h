#import <AppKit/NSButton.h>
#import <AppKit/NSSearchField.h>
#import <AppKit/NSPopUpButton.h>
#import <AppKit/NSOpenPanel.h>
#import <AppKit/NSTableView.h>
#import <AppKit/NSTableColumn.h>
#import <AppKit/NSScrollView.h>
#import <AppKit/NSWorkspace.h>
#import <AppKit/NSBox.h>
#import <AppKit/NSText.h>
static NSTextField *field(NSView *v,CGFloat x,CGFloat y,CGFloat w,NSString *hint){
    NSTextField *f=[[[NSTextField alloc] initWithFrame:NSMakeRect(x,y,w,23)] autorelease];
    [[f cell] setPlaceholderString:hint];[v addSubview:f];return f;
}
static NSTextField *label(NSView *v,CGFloat x,CGFloat y,CGFloat w,NSString *title,int size,BOOL bold){
    NSTextField *f=field(v,x,y,w,@"");
    [f setEditable:NO];[f setSelectable:NO];[f setBordered:NO];[f setDrawsBackground:NO];
    [f setFont:bold?[NSFont boldSystemFontOfSize:size]:[NSFont systemFontOfSize:size]];
    [f setStringValue:title];[f setTextColor:size<13?[NSColor darkGrayColor]:[NSColor controlTextColor]];
    return f;
}
static NSButton *button(NSView *v,id target,CGFloat x,CGFloat y,CGFloat w,NSString *name,SEL action){
    NSButton *b=[[[NSButton alloc] initWithFrame:NSMakeRect(x,y,w,32)] autorelease];
    [b setBezelStyle:NSRoundedBezelStyle];[b setTitle:name];[b setTarget:target];[b setAction:action];[v addSubview:b];return b;
}
static NSPopUpButton *popup(NSView *v,int x,int y,int w,NSArray *items){
    NSPopUpButton *p=[[[NSPopUpButton alloc] initWithFrame:NSMakeRect(x,y,w,26) pullsDown:NO] autorelease];
    [p addItemsWithTitles:items];[v addSubview:p];return p;
}
static void divider(NSView *v,int x,int y,int w){
    NSBox *s=[[[NSBox alloc] initWithFrame:NSMakeRect(x,y,w,1)] autorelease];
    [s setBoxType:NSBoxSeparator];[v addSubview:s];
}
static NSWindow *panel(NSString *name,int w,int h){
    NSWindow *p=[[NSWindow alloc] initWithContentRect:NSMakeRect(0,0,w,h) styleMask:NSTitledWindowMask|NSClosableWindowMask backing:NSBackingStoreBuffered defer:NO];
    [p setTitle:name];[p setReleasedWhenClosed:NO];[p center];return p;
}
static NSString *trim(NSString *s){return [s stringByTrimmingCharactersInSet:[NSCharacterSet whitespaceAndNewlineCharacterSet]];}
static void settingsChanged(BOOL resize){
    loadStyle();
    for(Workspace *w in [NSApp windows]){
        if(![w isKindOfClass:[Workspace class]])continue;
        [w setAlphaValue:opacity()];
        for(Terminal *t in [w terminals]){
            detachGL(&t->presenter);t->presenter.failed=NO;
            if(resize){[t configureDisplay];[t changeSize:(int)[Defaults integerForKey:@"Size"]];}
            [t setNeedsDisplay:YES];
        }
    }
}
static void powerChanged(void *unused){
    BOOL now=onMains();if(acPower==now)return;acPower=now;
    if(!rendererMode())settingsChanged(NO);
}
@interface App : NSObject <NSApplicationDelegate,NSTableViewDataSource,NSTableViewDelegate>{
    NSMutableDictionary *options;
    NSTextField *sample,*sample2,*filter,*groupField;
    NSBox *previewBackground;
    NSTextField *snippetHint;
    NSButton *snippetDelete,*snippetAdd,*snippetInsert;
    NSButton *favorite; NSPopUpButton *tagChoice;
    NSArray *visible,*baseline;
    BOOL rebuilding;
    NSTimer *statusTimer;
    NSWindow *commands; NSTextField *snippetField; NSPopUpButton *snippetList;
    Terminal *snippetTarget;
    NSWindow *prefs,*book;
    NSPopUpButton *renderChoice,*sizeChoice;
    NSButton *pingButton,*removeProfile,*saveProfile,*joinProfile,*consoleProfile,*filesProfile,*portCheck,*keyButton;
    NSTextField *addressHint,*emptyResults;
    NSTextField *powerLabel,*titleField,*hostField,*portField,*keyField,*feedback;
    NSTableView *list;
    NSMutableArray *hosts;
    NSMenu *recent;
    NSTask *pingTask;
    NSString *pingTarget;
}
-(void)updateProfileButtons;
-(void)clearAddressHint;
-(BOOL)validateHost:(NSString*)host port:(NSString*)number;
-(void)persist;
-(NSDictionary*)profile;
-(BOOL)allowDiscard;
-(void)refreshList:(id)sender;
-(void)preview:(id)sender;
-(void)newWindow:(id)sender;
-(void)showBook:(id)sender;
-(void)rebuildRecent;
-(void)describeMode:(id)sender;
-(void)blank:(id)sender;
-(void)pingDone:(NSNotification*)note;
-(void)openProfile:(NSDictionary*)d sftp:(BOOL)sftp;
@end
static CGFloat preferenceInset(NSInteger page){
    return page==0?80:page==2?104:page==3?144:0;
}
static NSColor *styleColor(unsigned x){
    return [NSColor colorWithDeviceRed:(x>>16)/255.f green:((x>>8)&255)/255.f blue:(x&255)/255.f alpha:1];
}
