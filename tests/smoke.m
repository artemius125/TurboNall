#import <AppKit/NSBitmapImageRep.h>
#include <assert.h>
static void snapshot(NSWindow *w,NSString *name){
    if(!getenv("SNAPSHOTS"))return;
    [w display];[w flushWindow];
    CGImageRef pic=CGWindowListCreateImage(CGRectNull,kCGWindowListOptionIncludingWindow,[w windowNumber],kCGWindowImageBoundsIgnoreFraming);
    if(!pic)return;
    NSBitmapImageRep *rep=[[NSBitmapImageRep alloc]initWithCGImage:pic];
    [[rep representationUsingType:NSPNGFileType properties:[NSDictionary dictionary]]writeToFile:name atomically:YES];
    [rep release];CGImageRelease(pic);
}
@implementation App (Smoke)
-(void)smoke{
    hosts=[NSMutableArray new];
    [hosts addObject:[NSDictionary dictionaryWithObjectsAndKeys:@"Build",@"Name",@"dev@build.example.org",@"Host",@"Работа",@"Group",@"● Dev",@"Tag",[NSNumber numberWithBool:YES],@"Star",nil]];
    [hosts addObject:[NSDictionary dictionaryWithObjectsAndKeys:@"Home Lab",@"Name",@"lab.local",@"Host",nil]];
    [hosts addObject:[NSDictionary dictionaryWithObjectsAndKeys:@"Web",@"Name",@"web.example.org",@"Host",@"● Production",@"Tag",nil]];
    [self showBook:nil];assert([visible count]==3);assert([self allowDiscard]);
    snapshot(book,@"servers.png");
    [filter setStringValue:@"lab"];[self refreshList:filter];assert([visible count]==1);
    [list selectRowIndexes:[NSIndexSet indexSetWithIndex:0]byExtendingSelection:NO];
    [titleField setStringValue:@"Lab"];[self save:nil];assert([hosts count]==3&&[visible count]==3);
    assert([[[hosts objectAtIndex:1]objectForKey:@"Name"]isEqual:@"Lab"]);
    [book close];
    [self preferences:nil];
    for(id v in [[prefs contentView]subviews])if([v isKindOfClass:[NSTabView class]])[v selectTabViewItemAtIndex:1];
    snapshot(prefs,@"settings.png");
    [[options objectForKey:@"Theme"]selectItemAtIndex:2];[self apply:nil];assert(theme==2);
    [self preferences:nil];[self resetOptions:self];[self apply:nil];assert(theme==0);
    Workspace *w=newWorkspace();[w addSession:NO];[w makeKeyAndOrderFront:nil];
    Terminal *t=[w active];assert(t&&t->vt);
    [w setFrame:NSMakeRect(0,96,1366,650) display:YES];
    printf("Single tab %dx%d at 1366x628\n",t->cols,t->rows);
    assert(t->cols==150&&t->rows==29);
    assert(NSEqualSizes([t bounds].size,[[w contentView]bounds].size));
    [w addSession:NO];
    Terminal *second=[w active];
    assert(second->rows==28);
    printf("Two tabs %dx%d, pane %s\n",second->cols,second->rows,[NSStringFromRect([second bounds])UTF8String]);
    assert(second->cols==150);
    NSRect pane=[second convertRect:[second bounds] toView:[w contentView]];
    assert(NSMinX(pane)==0&&NSMinY(pane)==0&&NSMaxX(pane)==1366&&NSMaxY(pane)<628);
    [w toggleStrip:nil];assert(second->rows==29);
    [w toggleStrip:nil];assert(second->rows==28);
    NSMenu *menu=[[[NSMenu alloc]initWithTitle:@"Все вкладки"]autorelease];
    assert([w->tabs tabViewType]==NSTopTabsBezelBorder);
    assert(![[[w->tabs tabViewItemAtIndex:0]label]isEqual:[[w->tabs tabViewItemAtIndex:1]label]]);
    [w previousTab:nil];assert(t->rows==second->rows);
    NSMenuItem *entry=[menu addItemWithTitle:@"2" action:NULL keyEquivalent:@""];
    [entry setRepresentedObject:[[w->tabs tabViewItemAtIndex:1]identifier]];
    [w selectListedTab:entry];assert([w active]==second);
    [w closePane:nil];assert([w active]==t&&t->rows==29);
    assert([w->tabs tabViewType]==NSNoTabsNoBorder);
    [w setContentSize:NSMakeSize(1100,650)];
    if(getenv("SNAPSHOTS")){
        NSData *bytes=[NSData dataWithContentsOfFile:@"preview.dat"];
        if([bytes length]){
            [w setContentSize:NSMakeSize(810,450)];
            vterm_input_write(t->vt,[bytes bytes],[bytes length]);vterm_screen_flush_damage(t->screen);
            [t refreshFrame];snapshot(w,@"terminal.png");vterm_screen_reset(t->screen,1);
            [w setContentSize:NSMakeSize(1100,650)];
        }
    }
    const char *line="build BUILD\r\nПривет, мир!\r\nbuild";
    vterm_input_write(t->vt,line,strlen(line));vterm_screen_flush_damage(t->screen);
    t->queryText=[@"build" copy];[t findNext:nil];assert([t->matches length]==3*sizeof(NSRange));
    [t findNext:nil];assert(t->matchIndex==1);[t clearFind:nil];
    [w addSession:NO];[w splitPane:nil];assert([[w terminals]count]==3);
    snapshot(w,@"tabs.png");
    [w previousTab:nil];assert([w active]==t);
    [w nextTab:nil];assert([w active]!=t);[w removeTerminal:[w active]];assert([[w terminals]count]==2);
    [Defaults setBool:YES forKey:@"Restore"];saveWindows();[w close];
    assert(restoreWindows());
    for(Workspace *other in [NSApp windows])if([other isKindOfClass:[Workspace class]]&&[other isVisible]){
        assert([[other terminals]count]==2);[other close];
    }
    assert(batchSafe(@"текст с пробелами")&&!batchSafe(@"one\ntwo")&&!batchSafe(@"*.txt"));
    puts("PASS profiles, preferences, search, tabs, splits, restoration and SFTP paths");
}
@end
int main(void){
    NSAutoreleasePool *pool=[NSAutoreleasePool new];[NSApplication sharedApplication];
    [Defaults registerDefaults:[NSDictionary dictionaryWithObject:[NSNumber numberWithInt:15]forKey:@"Size"]];
    NSString *path=[[[NSFileManager defaultManager]currentDirectoryPath]stringByAppendingPathComponent:@"Mono.ttf"];
    CTFontManagerRegisterFontsForURL((CFURLRef)[NSURL fileURLWithPath:path],kCTFontManagerScopeProcess,NULL);
    [[App new]smoke];[pool drain];return 0;
}
