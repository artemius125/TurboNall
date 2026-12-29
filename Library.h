-(NSArray*)values{
    return [NSArray arrayWithObjects:[titleField stringValue],[hostField stringValue],[portField stringValue],[keyField stringValue],
        [groupField stringValue],[tagChoice titleOfSelectedItem],[NSNumber numberWithInteger:[favorite state]],nil];
}
-(void)rememberFields{[baseline release];baseline=[[self values]copy];}
-(BOOL)allowDiscard{
    if(!baseline||[baseline isEqual:[self values]])return YES;
    return NSRunAlertPanel(@"В профиле есть несохранённые изменения.",@"Чтобы сохранить их, вернитесь к профилю и нажмите «Сохранить».",@"Вернуться",@"Не сохранять",nil)==NSAlertAlternateReturn;
}
-(BOOL)windowShouldClose:(id)window{
    if(window!=book)return YES;
    if(![self allowDiscard])return NO;
    [self rememberFields];[self blank:window];return YES;
}
-(BOOL)tableView:(NSTableView*)table shouldSelectRow:(NSInteger)row{
    return rebuilding||row==[list selectedRow]||[self allowDiscard];
}
-(void)tableView:(NSTableView*)table willDisplayCell:(id)cell forTableColumn:(NSTableColumn*)column row:(NSInteger)row{
    NSString *tag=[[visible objectAtIndex:row]objectForKey:@"Tag"];
    NSColor *color=[tag hasSuffix:@"Production"]?styleColor(0xb42328):[tag hasSuffix:@"Dev"]?styleColor(0x14683c):[tag hasSuffix:@"Test"]?styleColor(0x1255a4):[NSColor controlTextColor];
    [cell setTextColor:color];
}
-(void)refreshList:(id)sender{
    if(!list)return;
    NSInteger index=[list selectedRow];id old=index>=0?[visible objectAtIndex:index]:nil;
    NSMutableArray *a=[NSMutableArray array];
    NSString *q=trim([filter stringValue]);
    for(NSDictionary *d in hosts){
        NSString *s=[NSString stringWithFormat:@"%@ %@ %@ %@",profileTitle(d),[d objectForKey:@"Host"],[d objectForKey:@"Group"]?:@"",[[d objectForKey:@"Star"]boolValue]?@"★":@""];
        if(![q length]||[s rangeOfString:q options:NSCaseInsensitiveSearch].location!=NSNotFound)[a addObject:d];
    }
    if(sender&&(!old||[a indexOfObjectIdenticalTo:old]==NSNotFound)&&![self allowDiscard]){[filter setStringValue:@""];[self refreshList:nil];return;}
    [a sortUsingDescriptors:[NSArray arrayWithObjects:
        [[[NSSortDescriptor alloc]initWithKey:@"Star" ascending:NO]autorelease],
        [[[NSSortDescriptor alloc]initWithKey:@"Group" ascending:YES]autorelease],
        [[[NSSortDescriptor alloc]initWithKey:@"Name" ascending:YES]autorelease],nil]];
    NSUInteger row=old?[a indexOfObjectIdenticalTo:old]:NSNotFound;
    rebuilding=YES;[visible release];visible=[a copy];[list deselectAll:nil];[list reloadData];
    if(row!=NSNotFound)[list selectRowIndexes:[NSIndexSet indexSetWithIndex:row] byExtendingSelection:NO];
    rebuilding=NO;
    [emptyResults setHidden:[a count]>0||![q length]];
    if(sender&&row==NSNotFound){
        [self rememberFields];
        if([a count])[list selectRowIndexes:[NSIndexSet indexSetWithIndex:0]byExtendingSelection:NO];
        else{
            [self blank:nil];
            if([q length])[feedback setStringValue:@"Измените запрос или нажмите «Добавить»."];
        }
        [book makeFirstResponder:filter];
    }
    [self updateProfileButtons];
}
// AppKit can signal the search field cancel button via its action instead
// of a field-editor change. Avoid handling the same clear twice.
-(void)searchAction:(id)sender{
    if(![[filter stringValue]length]&&(![emptyResults isHidden]||[visible count]!=[hosts count]))
        [self refreshList:filter];
}
-(void)controlTextDidChange:(NSNotification*)n{
    if([n object]==filter)[self refreshList:filter];
    else if([n object]==snippetField)[self updateSnippetButtons];
    else if([n object]==hostField||[n object]==portField){[self clearAddressHint];[self updateProfileButtons];}
}
-(void)exportFile:(id)sender{
    NSSavePanel *panel=[NSSavePanel savePanel];
    [panel setMessage:@"Сохраняются адреса и пути к ключам. Сами ключи не копируются."];
    if([panel runModalForDirectory:nil file:@"TurboNall.plist"]==NSOKButton)
        [feedback setStringValue:[hosts writeToFile:[panel filename] atomically:YES]?@"Профили экспортированы":@"Не удалось записать файл"];
}
-(void)importFile:(id)sender{
    NSOpenPanel *p=[NSOpenPanel openPanel];
    if([p runModal]!=NSOKButton)return;
    NSArray *a=[NSArray arrayWithContentsOfFile:[p filename]];
    int added=0;
    for(NSDictionary *d in a){
        if(![d isKindOfClass:[NSDictionary class]])continue;
        BOOL valid=YES;
        for(NSString *key in [NSArray arrayWithObjects:@"Name",@"Host",@"Port",@"Key",@"Group",@"Tag",nil]){
            id value=[d objectForKey:key];
            if(value&&(![value isKindOfClass:[NSString class]]||[value length]>4096))valid=NO;
        }
        id star=[d objectForKey:@"Star"];
        if(!valid||(star&&![star isKindOfClass:[NSNumber class]])||![[d objectForKey:@"Name"]length]||!addressOK([d objectForKey:@"Host"],[d objectForKey:@"Port"]))continue;
        if(![hosts containsObject:d]){[hosts addObject:d];added++;}
    }
    [self persist];[feedback setStringValue:a?[NSString stringWithFormat:@"Добавлено профилей — %d",added]:@"Неверный формат файла"];
}
-(void)portResult:(NSString*)s{[feedback setStringValue:s];}
-(void)portWorker:(NSArray*)args{
    NSAutoreleasePool *pool=[NSAutoreleasePool new];
    NSTask *task=[NSTask new];[task setLaunchPath:@"/usr/bin/nc"];
    [task setArguments:args];[task setStandardError:[NSFileHandle fileHandleWithNullDevice]];
    BOOL ok=NO;
    @try{[task launch];[task waitUntilExit];ok=[task terminationStatus]==0;}@catch(NSException *e){}
    [self performSelectorOnMainThread:@selector(portResult:) withObject:[NSString stringWithFormat:@"%@:%@ — %@",[args objectAtIndex:3],[args lastObject],ok?@"порт открыт":@"нет соединения"] waitUntilDone:NO];
    [task release];[pool drain];
}
-(void)checkPort:(id)sender{
    NSString *h=[[trim([hostField stringValue])componentsSeparatedByString:@"@"]lastObject],*p=trim([portField stringValue]);
    if(![self validateHost:h port:p])return;
    [feedback setStringValue:@"Проверка TCP…"];
    [NSThread detachNewThreadSelector:@selector(portWorker:) toTarget:self withObject:[NSArray arrayWithObjects:@"-z",@"-w",@"4",h,[p length]?p:@"22",nil]];
}
-(void)files:(id)sender{
    NSDictionary *d=[self profile];if(d)[FileBrowser open:d];
}
