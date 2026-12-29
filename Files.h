#import <AppKit/NSDragging.h>
#import <AppKit/NSImageCell.h>
// One OpenSSH batch per operation. Never interpolate shell commands or accept
// line breaks, glob patterns, or escaping characters in the batch language.
static BOOL batchSafe(NSString *s){
    return [s length]&&[s rangeOfCharacterFromSet:[NSCharacterSet controlCharacterSet]].location==NSNotFound&&
        [s rangeOfCharacterFromSet:[NSCharacterSet characterSetWithCharactersInString:@"\"\\*?[]"]].location==NSNotFound;
}
// OpenSSH "ls -ln" produces mode, links, uid, gid, size, month, day,
// time/year, then exactly one separator before the (possibly indented) name.
// Never split the name on whitespace or infer its type from an extension.
static NSString *sftpEntry(NSString *line,unichar *kind){
    NSUInteger end=[line length],pos=0;
    if(!end||[@"-dlbcps?" rangeOfString:[line substringToIndex:1]].location==NSNotFound)return nil;
    for(int i=0;i<8;i++){
        while(pos<end&&[line characterAtIndex:pos]==' ')pos++;
        NSUInteger start=pos;
        while(pos<end&&[line characterAtIndex:pos]!=' ')pos++;
        if(start==pos||pos==end||(!i&&pos<10))return nil;
    }
    NSString *name=[line substringFromIndex:pos+1];
    if(![name length]||[name rangeOfString:@"/"].location!=NSNotFound||[name isEqual:@"."]||[name isEqual:@".."])return nil;
    *kind=[line characterAtIndex:0];return name;
}
@class FileBrowser;
@interface DropTable : NSTableView
@end
@interface FileBrowser : NSObject <NSWindowDelegate,NSTableViewDataSource,NSTableViewDelegate>{
    NSDictionary *profile;
    NSWindow *window;
    NSTextField *pathField,*status;
    DropTable *table;
    NSString *folder;
    NSArray *names;
    NSIndexSet *directories,*links;
    NSButton *uploadButton,*downloadButton;
    NSImage *folderIcon,*fileIcon;
    BOOL busy,listed;
}
+(void)open:(NSDictionary*)d;
-(BOOL)upload:(NSArray*)files;
-(BOOL)canTransfer;
@end
@implementation DropTable
-(NSDragOperation)draggingEntered:(id<NSDraggingInfo>)sender{
    return [(FileBrowser*)[self dataSource]canTransfer]&&[[sender draggingPasteboard]availableTypeFromArray:[NSArray arrayWithObject:NSFilenamesPboardType]]?NSDragOperationCopy:NSDragOperationNone;
}
-(NSDragOperation)draggingUpdated:(id<NSDraggingInfo>)sender{return [self draggingEntered:sender];}
-(BOOL)prepareForDragOperation:(id<NSDraggingInfo>)sender{return [self draggingEntered:sender]!=NSDragOperationNone;}
-(BOOL)performDragOperation:(id<NSDraggingInfo>)sender{
    return [(FileBrowser*)[self dataSource]upload:[[sender draggingPasteboard]propertyListForType:NSFilenamesPboardType]];
}
@end
@implementation FileBrowser
-(NSInteger)numberOfRowsInTableView:(NSTableView*)v{return [names count];}
-(id)tableView:(NSTableView*)v objectValueForTableColumn:(NSTableColumn*)c row:(NSInteger)i{
    if([[c identifier]isEqual:@"icon"])return [directories containsIndex:i]?folderIcon:fileIcon;
    return [names objectAtIndex:i];
}
-(BOOL)canTransfer{return listed&&!busy;}
-(BOOL)canDownload{
    NSInteger i=[table selectedRow];
    return [self canTransfer]&&i>=0&&i<(NSInteger)[names count]&&![directories containsIndex:i];
}
-(void)updateTransfers{
    [uploadButton setEnabled:[self canTransfer]];[downloadButton setEnabled:[self canDownload]];
}
-(void)tableViewSelectionDidChange:(NSNotification*)n{[self updateTransfers];}
-(void)listingFailed:(NSString*)output{
    listed=NO;[table deselectAll:nil];[self updateTransfers];
    NSString *reason=[output rangeOfString:@"Permission denied"].location!=NSNotFound?@"Отказано в доступе.":@"Ошибка SFTP.";
    [status setTextColor:styleColor(0xa52a38)];
    [status setStringValue:[reason stringByAppendingString:@" Список не обновлён. Повторите запрос."]];
    [status setToolTip:output];[pathField setStringValue:folder];
}
-(void)finished:(NSArray*)result{
    busy=NO;
    NSString *output=[result objectAtIndex:0];
    if(![[result objectAtIndex:1]boolValue]){[self listingFailed:output];return;}
    NSMutableArray *rows=[NSMutableArray array];
    NSMutableIndexSet *dirs=[NSMutableIndexSet indexSet],*symlinks=[NSMutableIndexSet indexSet];
    for(NSString *line in [output componentsSeparatedByString:@"\n"]){
        if(![line length])continue;
        unichar kind=0;
        NSString *name=sftpEntry(line,&kind);
        if(!name){[self listingFailed:@"Не удалось прочитать список объектов SFTP."];return;}
        if(kind=='d')[dirs addIndex:[rows count]];
        if(kind=='l')[symlinks addIndex:[rows count]];
        [rows addObject:name];
    }
    [folder release];folder=[[result objectAtIndex:2]copy];[pathField setStringValue:folder];
    [directories release];directories=[dirs copy];[links release];links=[symlinks copy];
    [names release];names=[rows copy];[table deselectAll:nil];[table reloadData];
    listed=YES;[self updateTransfers];[status setTextColor:[NSColor darkGrayColor]];
    [status setStringValue:[NSString stringWithFormat:@"Готово · объектов %lu",(unsigned long)[names count]]];[status setToolTip:nil];
}
-(void)worker:(NSArray*)job{
    NSAutoreleasePool *pool=[NSAutoreleasePool new];
    NSTask *task=[NSTask new];
    [task setLaunchPath:@"/opt/local/bin/sftp"];
    NSMutableDictionary *env=[NSMutableDictionary dictionaryWithDictionary:[[NSProcessInfo processInfo]environment]];
    [env setObject:@"en_US.UTF-8" forKey:@"LC_ALL"];[task setEnvironment:env];
    NSMutableArray *args=[NSMutableArray arrayWithObjects:@"-q",@"-oBatchMode=yes",@"-oStrictHostKeyChecking=yes",@"-oConnectTimeout=10",@"-b",@"-",nil];
    NSString *p=[profile objectForKey:@"Port"],*k=[profile objectForKey:@"Key"];
    if([p length]){[args addObject:@"-P"];[args addObject:p];}
    if([k length]){[args addObject:@"-i"];[args addObject:[k stringByExpandingTildeInPath]];[args addObject:@"-oIdentitiesOnly=yes"];}
    [args addObject:@"--"];[args addObject:[profile objectForKey:@"Host"]];[task setArguments:args];
    NSPipe *out=[NSPipe pipe],*in=[NSPipe pipe];
    [task setStandardOutput:out];[task setStandardError:out];[task setStandardInput:in];
    NSString *result=@"Не удалось запустить SFTP";BOOL ok=NO;
    @try{
        [task launch];
        NSFileHandle *writer=[in fileHandleForWriting];
        [writer writeData:[[job objectAtIndex:0]dataUsingEncoding:NSUTF8StringEncoding]];[writer closeFile];
        NSData *bytes=[[out fileHandleForReading]readDataToEndOfFile];[task waitUntilExit];
        result=[[[NSString alloc]initWithData:bytes encoding:NSUTF8StringEncoding]autorelease];
        ok=[task terminationStatus]==0&&result!=nil;
    }@catch(NSException *e){result=[e reason];}
    NSArray *response=[NSArray arrayWithObjects:result?:@"Ошибка кодировки UTF-8",[NSNumber numberWithBool:ok],[job lastObject],nil];
    [self performSelectorOnMainThread:@selector(finished:) withObject:response waitUntilDone:YES];
    [task release];[pool drain];
}
-(void)run:(NSString*)action directory:(NSString*)dir{
    if(busy){NSBeep();return;}
    if([action length]>4096){[status setStringValue:@"Выберите меньше файлов для одной отправки."];return;}
    if(!batchSafe(dir)||[dir hasPrefix:@"-"]){[status setStringValue:@"Недопустимый путь"];return;}
    busy=YES;[self updateTransfers];[status setTextColor:[NSColor darkGrayColor]];[status setToolTip:nil];[status setStringValue:@"Выполняется запрос SFTP…"];
    NSString *batch=[NSString stringWithFormat:@"@cd \"%@\"\n%@@ls -ln\n",dir,action];
    [NSThread detachNewThreadSelector:@selector(worker:) toTarget:self withObject:[NSArray arrayWithObjects:batch,dir,nil]];
}
-(void)go:(id)sender{[self run:@"" directory:[pathField stringValue]];}
-(void)up:(id)sender{[self run:@"" directory:[folder stringByAppendingPathComponent:@".."]];}
-(void)enter:(id)sender{
    NSInteger i=[table clickedRow];if(i<0||![self canTransfer]||(![directories containsIndex:i]&&![links containsIndex:i]))return;
    [self run:@"" directory:[folder stringByAppendingPathComponent:[names objectAtIndex:i]]];
}
-(BOOL)upload:(NSArray*)files{
    if(![files count]||![self canTransfer])return NO;
    NSMutableString *batch=[NSMutableString string];
    for(NSString *path in files){
        BOOL dir=NO;
        if(![path isAbsolutePath]||!batchSafe(path)||![[NSFileManager defaultManager]fileExistsAtPath:path isDirectory:&dir]||dir){
            [status setStringValue:@"Выберите файлы без кавычек, масок и переносов строки."];return NO;
        }
        [batch appendFormat:@"@put \"%@\"\n",path];
    }
    if(NSRunAlertPanel(@"Отправить файлы на сервер?",@"Одноимённые файлы в папке %@ будут заменены.",@"Отмена",@"Отправить",nil,folder)!=NSAlertAlternateReturn)return NO;
    [self run:batch directory:folder];return YES;
}
-(void)choose:(id)sender{
    if(![self canTransfer])return;
    NSOpenPanel *p=[NSOpenPanel openPanel];[p setAllowsMultipleSelection:YES];
    if([p runModal]==NSOKButton)[self upload:[p filenames]];
}
-(void)download:(id)sender{
    NSInteger i=[table selectedRow];if(![self canDownload])return;
    NSString *name=[names objectAtIndex:i];
    if(!batchSafe(name)){[status setStringValue:@"Имя содержит специальные символы. Используйте консоль SFTP."];return;}
    NSSavePanel *p=[NSSavePanel savePanel];
    if([p runModalForDirectory:nil file:name]!=NSOKButton)return;
    if(!batchSafe([p filename])){[status setStringValue:@"Недопустимый путь"];return;}
    [self run:[NSString stringWithFormat:@"@get \"./%@\" \"%@\"\n",name,[p filename]] directory:folder];
}
-(void)windowWillClose:(NSNotification*)n{[window setDelegate:nil];[self autorelease];}
-(void)dealloc{
    [table setDelegate:nil];[table setDataSource:nil];[directories release];[links release];[folderIcon release];[fileIcon release];
    [window release];[folder release];[profile release];[names release];[super dealloc];}
-(void)show:(NSDictionary*)d{
    profile=[d copy];folder=[@"." copy];
    window=panel([@"Файлы SFTP — " stringByAppendingString:[d objectForKey:@"Host"]],610,461);
    [window setDelegate:self];NSView *v=[window contentView];
    button(v,self,12,409,91,@"Вверх",@selector(up:));
    pathField=field(v,106,414,353,@"Путь на сервере");[pathField setStringValue:folder];[pathField setTarget:self];[pathField setAction:@selector(go:)];
    button(v,self,464,409,132,@"Перейти",@selector(go:));
    NSScrollView *sc=[[[NSScrollView alloc]initWithFrame:NSMakeRect(20,119,570,284)]autorelease];
    [sc setHasVerticalScroller:YES];[sc setBorderType:NSBezelBorder];
    table=[[[DropTable alloc]initWithFrame:[[sc contentView]bounds]]autorelease];
    folderIcon=[[NSImage imageNamed:NSImageNameFolder]copy];fileIcon=[[[NSWorkspace sharedWorkspace]iconForFileType:@""]copy];
    [folderIcon setSize:NSMakeSize(16,16)];[fileIcon setSize:NSMakeSize(16,16)];
    NSTableColumn *icons=[[[NSTableColumn alloc]initWithIdentifier:@"icon"]autorelease];
    [icons setEditable:NO];[icons setWidth:22];[icons setDataCell:[[[NSImageCell alloc]initImageCell:nil]autorelease]];
    [table addTableColumn:icons];
    NSTableColumn *col=[[[NSTableColumn alloc]initWithIdentifier:@"file"]autorelease];
    [col setWidth:520];[col setEditable:NO];[table addTableColumn:col];[table setHeaderView:nil];
    [table setDataSource:self];[table setDelegate:self];[table setTarget:self];[table setDoubleAction:@selector(enter:)];
    [table setUsesAlternatingRowBackgroundColors:YES];[table setRowHeight:22];
    [sc setDocumentView:table];[v addSubview:sc];[table registerForDraggedTypes:[NSArray arrayWithObject:NSFilenamesPboardType]];
    label(v,20,90,575,@"Двойной щелчок открывает папку. Перетащите файлы из Finder для отправки.",12,NO);
    label(v,20,70,575,@"Нужен доверенный сервер и ключ или SSH Agent. Для пароля откройте консоль SFTP.",11,NO);
    status=label(v,20,46,575,@"",12,NO);
    button(v,self,12,10,135,@"Обновить",@selector(go:));
    downloadButton=button(v,self,302,10,145,@"Скачать…",@selector(download:));
    uploadButton=button(v,self,446,10,150,@"Отправить…",@selector(choose:));
    [window makeKeyAndOrderFront:nil];[self go:nil];
}
+(void)open:(NSDictionary*)d{[[FileBrowser new]show:d];}
@end
