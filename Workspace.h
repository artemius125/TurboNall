static BOOL addressOK(NSString *host,NSString *number){
    NSArray *parts=[host componentsSeparatedByString:@"@"];
    if(![host length]||[parts count]>2||[host length]>300)return NO;
    for(NSString *part in parts)if(![part length]||[part hasPrefix:@"-"])return NO;
    if([host rangeOfCharacterFromSet:[[NSCharacterSet characterSetWithCharactersInString:@"0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ-@.:%_"] invertedSet]].location!=NSNotFound)return NO;
    return ![number length]||([number length]<=5&&[number integerValue]>=1&&[number integerValue]<=65535&&[number rangeOfCharacterFromSet:[[NSCharacterSet characterSetWithCharactersInString:@"0123456789"] invertedSet]].location==NSNotFound);
}
static void loadStyle(void){
    theme=MIN(2,MAX(0,[Defaults integerForKey:@"Theme"]));
    caretShape=MIN(3,MAX(0,[Defaults integerForKey:@"Caret"]));
    caretColor=MIN(3,MAX(0,[Defaults integerForKey:@"Tint"]));
    spacing=MIN(6,MAX(0,[Defaults integerForKey:@"Spacing"]));
    int f=(int)[Defaults integerForKey:@"Font"];
    face=f==1?@"Menlo":f==2?@"Monaco":@"JetBrainsMonoNLNFM-Regular";
}
static CGFloat opacity(void){return 1.0-0.1*MIN(4,MAX(0,[Defaults integerForKey:@"Fade"]));}
static void prepareSession(NSDictionary *d,BOOL sftp){
    launchProfile=d;remote=[d objectForKey:@"Host"];port=[d objectForKey:@"Port"];
    identity=[[d objectForKey:@"Key"]stringByExpandingTildeInPath];fileTransfer=sftp;
}
static NSString *profileTitle(NSDictionary *d){
    NSString *name=[d objectForKey:@"Name"]?:@"Локальный";
    NSString *tag=[d objectForKey:@"Tag"];
    return [tag length]?[NSString stringWithFormat:@"%@ %@",tag,name]:name;
}
@interface Workspace : NSWindow <NSTabViewDelegate,NSWindowDelegate>{
@public NSTabView *tabs;
    BOOL hideStrip;
    NSMutableDictionary *fullLabels;
    NSUInteger nextNumber;
}
-(void)layoutTabs;
-(void)fitLabels;
-(void)closePane:(id)sender;
-(void)focusPane:(Terminal*)t;
-(Terminal*)active;
-(void)addSession:(BOOL)split;
-(void)removeTerminal:(Terminal*)t;
-(NSArray*)terminals;
@end
static Workspace *currentWorkspace(void){
    id w=[NSApp keyWindow];return [w isKindOfClass:[Workspace class]]?w:nil;
}
static Workspace *newWorkspace(void){
    NSRect frame=[[NSScreen mainScreen] visibleFrame];
    Workspace *w=[[Workspace alloc]initWithContentRect:NSMakeRect(0,0,MIN(1100,frame.size.width-40),MIN(650,frame.size.height-48))
        styleMask:NSTitledWindowMask|NSClosableWindowMask|NSMiniaturizableWindowMask|NSResizableWindowMask backing:NSBackingStoreBuffered defer:NO];
    [w setMinSize:NSMakeSize(360,190)];[w setAlphaValue:opacity()];
    w->fullLabels=[NSMutableDictionary new];
    w->tabs=[[[NSTabView alloc]initWithFrame:[[w contentView]bounds]]autorelease];
    [w->tabs setControlSize:NSSmallControlSize];
    [w->tabs setFont:[NSFont systemFontOfSize:[NSFont smallSystemFontSize]]];
    [w->tabs setAutoresizingMask:NSViewWidthSizable|NSViewHeightSizable];
    [[w contentView]addSubview:w->tabs];[w layoutTabs];
    [w->tabs setDelegate:w];[w setDelegate:w];
    [w setAcceptsMouseMovedEvents:YES];[w center];
    if(![w setFrameAutosaveName:@"AirTermMain"]&&currentWorkspace())
        [w setFrame:NSOffsetRect([currentWorkspace() frame],16,-16) display:NO];
    return w;
}
static void updateCaption(id obj){
    Terminal *t=obj;Workspace *w=(Workspace*)t->owner;
    if(!w||[w active]!=t)return;
    NSDictionary *d=[t->session objectForKey:@"Profile"];
    NSString *name=profileTitle(d);
    if(![d count]&&[t->caption length]&&![t->caption isEqual:@"Локальный"])
        name=[t->caption lastPathComponent];
    if([[t->session objectForKey:@"SFTP"] boolValue])name=[@"SFTP · " stringByAppendingString:name];

    NSTabViewItem *item=[w->tabs selectedTabViewItem];
    NSString *label=name;
    if(![d count]&&[name isEqual:@"Локальный"])
        label=[NSString stringWithFormat:@"Локальный %@",[item identifier]];
    if(!item)return;
    if(![[w->fullLabels objectForKey:[item identifier]]isEqual:label]){
        [w->fullLabels setObject:label forKey:[item identifier]];[w fitLabels];
    }
    NSString *extra=[t->caption length]&&![name isEqual:t->caption]?[NSString stringWithFormat:@" — %@",t->caption]:@"";
    NSString *title=![d count]&&[name isEqual:@"Локальный"]?@"TurboNall":[@"TurboNall — " stringByAppendingString:name];
    if([w->tabs numberOfTabViewItems]>1||[[[item view]subviews]count]>1)
        title=[@"TurboNall — " stringByAppendingString:label];
    [w setTitle:[NSString stringWithFormat:@"%@%@%@",title,t->matchStatus?:@"",extra]];
}
static void closeTerminal(id obj){
    Terminal *t=obj;[(Workspace*)t->owner removeTerminal:t];
}
// AppKit truncates at the tail. Fit local labels first, keeping the unique number.
static NSString *fitTabLabel(NSString *label,CGFloat width,NSDictionary *attrs){
    if(![label hasPrefix:@"Локальный "]||[label sizeWithAttributes:attrs].width<=width)return label;
    NSString *number=[label substringFromIndex:[@"Локальный " length]];
    for(NSString *prefix in [NSArray arrayWithObjects:@"Лок. ",@"Л. ",@"",nil]){
        NSString *s=[prefix stringByAppendingString:number];
        if([s sizeWithAttributes:attrs].width<=width)return s;
    }
    return number;
}
@implementation Workspace
-(void)dealloc{[fullLabels release];[super dealloc];}
-(void)fitLabels{
    NSInteger count=[tabs numberOfTabViewItems];if(!count)return;
    CGFloat budget=floor(NSWidth([[self contentView]bounds])/count)-28;
    NSDictionary *attrs=[NSDictionary dictionaryWithObject:[tabs font] forKey:NSFontAttributeName];
    for(NSTabViewItem *item in [tabs tabViewItems]){
        NSString *full=[fullLabels objectForKey:[item identifier]];
        if(!full)continue;
        NSString *s=fitTabLabel(full,budget,attrs);
        if(![[item label]isEqual:s])[item setLabel:s];
    }
}
-(void)windowDidResize:(NSNotification*)note{[self fitLabels];}
-(BOOL)validateMenuItem:(NSMenuItem*)item{
    if([item action]==@selector(toggleStrip:)){
        [item setTitle:hideStrip?@"Показать вкладки":@"Скрыть вкладки"];
        return [tabs numberOfTabViewItems]>1;
    }
    if([item action]==@selector(reconnect:)){Terminal *t=[self active];return t&&t->isSSH;}
    return [super validateMenuItem:item];
}
-(BOOL)confirmClosing:(NSArray*)panes title:(NSString*)title{
    BOOL warn=[panes count]>1;
    for(Terminal *t in panes){
        if(t->fd<0)continue;
        pid_t foreground=tcgetpgrp(t->fd);
        if(t->isSSH||t->alt||(foreground>0&&foreground!=t->pid))warn=YES;
    }
    if(!warn)return YES;
    NSString *msg=[panes count]>1?[NSString stringWithFormat:@"Будут закрыты все сеансы (%ld).",(long)[panes count]]:@"Соединение или запущенная программа могут прерваться.";
    return NSRunAlertPanel(title,@"%@",@"Отменить",@"Закрыть",nil,msg)==NSAlertAlternateReturn;
}
-(BOOL)windowShouldClose:(id)sender{return [self confirmClosing:[self terminals] title:@"Закрыть окно?"];}
-(void)closePane:(id)sender{
    Terminal *t=[self active];if(!t)return;
    if([self confirmClosing:[NSArray arrayWithObject:t] title:@"Закрыть сеанс?"])[self removeTerminal:t];
}
-(void)layoutTabs{
    BOOL show=[tabs numberOfTabViewItems]>1&&!hideStrip;
    NSTabViewType type=show?NSTopTabsBezelBorder:NSNoTabsNoBorder;
    if([tabs tabViewType]!=type)[tabs setTabViewType:type];
    NSRect frame=[[self contentView]bounds];
    if(show){
        // Keep the native tab buttons. Clip the bezel using AppKit's own
        // insets so the terminal fills the sides and bottom on Snow Leopard.
        NSRect content=[tabs contentRect],bounds=[tabs bounds];
        frame.origin.x-=NSMinX(content);
        CGFloat bottom=[tabs isFlipped]?NSMaxY(bounds)-NSMaxY(content):NSMinY(content);
        frame.origin.y-=bottom;
        frame.size.width+=NSWidth(bounds)-NSWidth(content);
        frame.size.height+=bottom;
    }
    [tabs setFrame:frame];[self fitLabels];
    [[[tabs selectedTabViewItem]view]setFrame:[tabs contentRect]];
    [tabs setNeedsDisplay:YES];
}
-(void)selectListedTab:(NSMenuItem*)sender{
    if([tabs indexOfTabViewItemWithIdentifier:[sender representedObject]]!=NSNotFound)
        [tabs selectTabViewItemWithIdentifier:[sender representedObject]];
}
-(void)toggleStrip:(id)sender{
    hideStrip=!hideStrip;[self layoutTabs];[self focusPane:[self active]];
}
-(NSArray*)terminals{
    NSMutableArray *result=[NSMutableArray array];
    for(NSTabViewItem *item in [tabs tabViewItems])[result addObjectsFromArray:[[item view]subviews]];
    return result;
}
-(Terminal*)active{
    NSArray *panes=[[[tabs selectedTabViewItem]view]subviews];
    return [panes containsObject:[self firstResponder]]?(Terminal*)[self firstResponder]:[panes lastObject];
}
-(void)focusPane:(Terminal*)t{
    if(!t)return;
    [self makeFirstResponder:t];[t setNeedsDisplay:YES];updateCaption(t);
}
-(void)tabView:(NSTabView*)v didSelectTabViewItem:(NSTabViewItem*)item{
    [[item view]setFrame:[tabs contentRect]];
    [self focusPane:[self active]];
}
-(void)addSession:(BOOL)split{
    NSSplitView *group=(NSSplitView*)[[tabs selectedTabViewItem]view];
    if(!split||!group){
        NSTabViewItem *item=[[[NSTabViewItem alloc]initWithIdentifier:[NSNumber numberWithUnsignedInteger:++nextNumber]]autorelease];
        group=[[[NSSplitView alloc]initWithFrame:[tabs contentRect]]autorelease];
        [group setVertical:YES];[group setDividerStyle:NSSplitViewDividerStyleThin];
        [item setView:group];[item setLabel:profileTitle(launchProfile)];
        [tabs addTabViewItem:item];[self layoutTabs];[tabs selectTabViewItem:item];
    }
    Terminal *t=[[[Terminal alloc]initWithFrame:[group bounds]]autorelease];
    t->owner=self;[group addSubview:t];[group adjustSubviews];[t start];
    prepareSession(nil,NO);directory=nil;localTool=nil;startProgram=nil;
    [self focusPane:t];
}
-(void)splitPane:(id)sender{
    NSSplitView *g=(NSSplitView*)[[tabs selectedTabViewItem]view];
    if([g bounds].size.width/([[g subviews]count]+1)<170){NSBeep();return;}
    [self addSession:YES];
}
-(void)moveTab:(NSInteger)step{
    NSInteger n=[tabs numberOfTabViewItems];
    if(n)[tabs selectTabViewItemAtIndex:([tabs indexOfTabViewItem:[tabs selectedTabViewItem]]+n+step)%n];
}
-(void)nextTab:(id)sender{[self moveTab:1];}
-(void)previousTab:(id)sender{[self moveTab:-1];}
-(void)removeTerminal:(Terminal*)t{
    if(!t||!t->owner)return;
    NSSplitView *g=(NSSplitView*)[t superview];
    if([[g subviews]count]==1&&[tabs numberOfTabViewItems]==1){[self close];return;}
    [t windowWillClose:nil];t->owner=nil;[t removeFromSuperview];
    if([[g subviews]count])[g adjustSubviews];
    else for(NSTabViewItem *item in [tabs tabViewItems])if([item view]==g){[fullLabels removeObjectForKey:[item identifier]];[tabs removeTabViewItem:item];[self layoutTabs];break;}
    [self focusPane:[self active]];
}
-(void)reconnect:(id)sender{
    Terminal *old=[self active];
    if(!old||!old->isSSH){NSBeep();return;}
    NSString *host=[[old->session objectForKey:@"Profile"]objectForKey:@"Host"]?:old->caption;
    if(old->fd>=0&&NSRunAlertPanel([NSString stringWithFormat:@"Переподключиться к %@?",host],@"Текущий сеанс будет закрыт.",@"Отмена",@"Переподключиться",nil)!=NSAlertAlternateReturn)return;
    prepareSession([old->session objectForKey:@"Profile"],[[old->session objectForKey:@"SFTP"]boolValue]);
    NSSplitView *g=(NSSplitView*)[old superview];
    Terminal *t=[[[Terminal alloc]initWithFrame:[old frame]]autorelease];
    t->owner=self;[g addSubview:t positioned:NSWindowBelow relativeTo:old];[t start];prepareSession(nil,NO);
    if(t->monitoring){[self removeTerminal:old];[self focusPane:t];}
    else [self removeTerminal:t];
}
-(void)windowWillClose:(NSNotification*)note{
    for(Terminal *t in [self terminals]){t->owner=nil;[t windowWillClose:nil];}
    [tabs setDelegate:nil];[self setDelegate:nil];
}
-(void)windowDidBecomeKey:(NSNotification*)n{[[self active]windowDidBecomeKey:n];}
-(void)windowDidResignKey:(NSNotification*)n{[[self active]windowDidResignKey:n];}
@end

static void saveWindows(void){
    NSMutableArray *windows=[NSMutableArray array];
    if([Defaults boolForKey:@"Restore"])for(Workspace *w in [NSApp windows]){
        if(![w isKindOfClass:[Workspace class]])continue;
        NSMutableArray *groups=[NSMutableArray array];
        for(NSTabViewItem *item in [w->tabs tabViewItems]){
            NSMutableArray *panes=[NSMutableArray array];
            for(Terminal *t in [[item view]subviews])if(t->session)[panes addObject:t->session];
            if([panes count])[groups addObject:panes];
        }
        if([groups count])[windows addObject:groups];
    }
    [Defaults setObject:windows forKey:@"Windows"];[Defaults synchronize];
}
static BOOL restoreWindows(void){
    BOOL restored=NO;
    for(NSArray *groups in [[Defaults arrayForKey:@"Windows"] reverseObjectEnumerator]){
        Workspace *w=nil;
        for(NSArray *panes in groups){
            BOOL split=NO;
            for(NSDictionary *s in panes){
                NSDictionary *p=[s objectForKey:@"Profile"];
                if([p count]&&!addressOK([p objectForKey:@"Host"],[p objectForKey:@"Port"]))continue;
                if(!w)w=newWorkspace();
                prepareSession(p,[[s objectForKey:@"SFTP"]boolValue]);
                directory=[s objectForKey:@"Directory"];
                [w addSession:split];split=YES;restored=YES;
            }
        }
        [w makeKeyAndOrderFront:nil];
    }
    return restored;
}
