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
    [filter setStringValue:@"no-such-profile"];[self refreshList:filter];
    assert(![emptyResults isHidden]&&![hostField isEnabled]&&![joinProfile isEnabled]&&![removeProfile isEnabled]);
    [filter setStringValue:@""];[filter sendAction:[filter action] to:[filter target]];
    assert([visible count]==3&&[emptyResults isHidden]&&[hostField isEnabled]);
    [filter setStringValue:@"no-such-profile"];[self refreshList:filter];
    [self blank:self];assert([hostField isEnabled]&&[visible count]==3&&[list selectedRow]<0);
    [hostField setStringValue:@"lab.local"];[portField setStringValue:@"99999"];
    assert(![self profile]&&[[addressHint stringValue]rangeOfString:@"65535"].location!=NSNotFound);
    [portField setStringValue:@""];[hostField setStringValue:@""];
    [filter setStringValue:@"no-such-profile"];[self refreshList:filter];
    [book performClose:nil];[self showBook:nil];
    assert([hostField isEnabled]&&[visible count]==3&&![joinProfile isEnabled]);
    [book close];
    [self preferences:nil];
    for(id v in [[prefs contentView]subviews])if([v isKindOfClass:[NSTabView class]])[v selectTabViewItemAtIndex:1];
    snapshot(prefs,@"settings.png");
    [sizeChoice selectItemAtIndex:26];[self preview:nil];
    assert([sample isHidden]&&![sample2 isHidden]&&NSContainsRect([previewBackground frame],[sample2 frame]));
    [sizeChoice selectItemAtIndex:5];[self preview:nil];
    assert(![sample isHidden]&&[[sample2 stringValue]rangeOfString:@"PASS"].location!=NSNotFound);
    assert(readableInk(0x33cccc,backgrounds[1])==0x33cccc);
    assert((luminance(backgrounds[2])+.05)/(luminance(readableInk(0x33cccc,backgrounds[2]))+.05)>=4.5);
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
    [t->queryText release];t->queryText=[@"absent" copy];[t findNext:nil];
    assert([[w title]rangeOfString:@"Не найдено"].location!=NSNotFound);
    [t clearFind:nil];assert([[w title]rangeOfString:@"Не найдено"].location==NSNotFound);
    [w addSession:NO];[w splitPane:nil];assert([[w terminals]count]==3);
    snapshot(w,@"tabs.png");
    [w previousTab:nil];assert([w active]==t);
    [w nextTab:nil];assert([w active]!=t);[w removeTerminal:[w active]];assert([[w terminals]count]==2);
    [w setContentSize:NSMakeSize(410,280)];
    for(int i=0;i<5;i++)[w addSession:NO];
    for(NSTabViewItem *item in [w->tabs tabViewItems]){
        assert([[item label]hasSuffix:[[item identifier]stringValue]]);
        assert([[w->fullLabels objectForKey:[item identifier]]hasPrefix:@"Локальный "]);
    }
    for(int i=0;i<5;i++)[w closePane:nil];
    [w setContentSize:NSMakeSize(1100,650)];
    [Defaults setBool:YES forKey:@"Restore"];saveWindows();[w close];
    assert(restoreWindows());
    for(Workspace *other in [NSApp windows])if([other isKindOfClass:[Workspace class]]&&[other isVisible]){
        assert([[other terminals]count]==2);[other close];
    }
    assert(batchSafe(@"текст с пробелами")&&!batchSafe(@"one\ntwo")&&!batchSafe(@"*.txt"));
    unichar kind=0;
    assert([sftpEntry(@"drwxr-xr-x    ? 501      0              68 Dec 29 16:26 Папка с пробелами",&kind)isEqual:@"Папка с пробелами"]&&kind=='d');
    assert([sftpEntry(@"-rw-r--r--    ? 501      0               0 Dec  9  2023  leading spaces",&kind)isEqual:@" leading spaces"]&&kind=='-');
    assert([sftpEntry(@"lrwxr-xr-x    ? 501      0               8 Dec 29 16:26 link",&kind)isEqual:@"link"]&&kind=='l');
    assert(!sftpEntry(@"invalid listing",&kind));
    FileBrowser *browser=[FileBrowser new];
    NSArray *okListing=[NSArray arrayWithObjects:@"drwxr-xr-x    ? 501 0 68 Dec 29 16:26 logs\n-rw-r--r--    ? 501 0 1 Dec 29 16:26 log.txt\n",[NSNumber numberWithBool:YES],@".",nil];
    [browser finished:okListing];
    assert([browser canTransfer]&&[browser numberOfRowsInTableView:nil]==2);
    [browser finished:[NSArray arrayWithObjects:@"Permission denied",[NSNumber numberWithBool:NO],@".",nil]];
    assert(![browser canTransfer]&&[browser numberOfRowsInTableView:nil]==2);
    [browser finished:okListing];assert([browser canTransfer]);[browser release];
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
