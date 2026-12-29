#import <AppKit/NSButton.h>
#import <AppKit/NSPopUpButton.h>
#import <AppKit/NSOpenPanel.h>
#import <AppKit/NSTableView.h>
#import <AppKit/NSTableColumn.h>
#import <AppKit/NSScrollView.h>
#import <AppKit/NSWorkspace.h>
#import <AppKit/NSBox.h>
#import <AppKit/NSText.h>
#define Defaults [NSUserDefaults standardUserDefaults]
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
static BOOL addressOK(NSString *host,NSString *number){
    NSArray *parts=[host componentsSeparatedByString:@"@"];
    if(![host length]||[parts count]>2||[host length]>300)return NO;
    for(NSString *part in parts)if(![part length]||[part hasPrefix:@"-"])return NO;
    if([host rangeOfCharacterFromSet:[[NSCharacterSet characterSetWithCharactersInString:@"0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ-@.:%_"] invertedSet]].location!=NSNotFound)return NO;
    return ![number length]||([number length]<=5&&[number integerValue]>=1&&[number integerValue]<=65535&&[number rangeOfCharacterFromSet:[[NSCharacterSet characterSetWithCharactersInString:@"0123456789"] invertedSet]].location==NSNotFound);
}
static void settingsChanged(BOOL resize){
    for(NSWindow *w in [NSApp windows]){
        Terminal *t=[w contentView];
        if(![t isKindOfClass:[Terminal class]])continue;
        detachGL(&t->presenter);t->presenter.failed=NO;
        if(resize)[t changeSize:(int)[Defaults integerForKey:@"Size"]];
        [t setNeedsDisplay:YES];
    }
}
static void powerChanged(void *unused){
    BOOL now=onMains();if(acPower==now)return;acPower=now;
    if(!rendererMode())settingsChanged(NO);
}
@interface App : NSObject <NSApplicationDelegate,NSTableViewDataSource,NSTableViewDelegate>{
    NSWindow *prefs,*book;
    NSPopUpButton *renderChoice,*sizeChoice,*historyChoice;
    NSButton *agent,*startup,*pingButton;
    NSTextField *powerLabel,*titleField,*hostField,*portField,*keyField,*feedback;
    NSTableView *list;
    NSMutableArray *hosts;
    NSMenu *recent;
    NSTask *pingTask;
    NSString *pingTarget;
}
-(void)newWindow:(id)sender;
-(void)showBook:(id)sender;
-(void)rebuildRecent;
-(void)describeMode:(id)sender;
-(void)blank:(id)sender;
-(void)pingDone:(NSNotification*)note;
-(void)openProfile:(NSDictionary*)d sftp:(BOOL)sftp;
@end
