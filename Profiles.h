-(void)showBook:(id)sender{
    if(!book){
        book=panel(@"Серверы",728,510);
        [book setDelegate:(id)self];
        NSView *v=[book contentView];
        label(v,20,464,210,@"Мои серверы",15,YES);
        NSScrollView *sc=[[[NSScrollView alloc] initWithFrame:NSMakeRect(20,110,214,320)] autorelease];
        [sc setBorderType:NSBezelBorder];[sc setHasVerticalScroller:YES];[sc setAutohidesScrollers:YES];
        list=[[[NSTableView alloc] initWithFrame:[[sc contentView] bounds]] autorelease];
        NSTableColumn *col=[[[NSTableColumn alloc]initWithIdentifier:@"name"] autorelease];
        [col setWidth:189];[col setEditable:NO];[list addTableColumn:col];[list setHeaderView:nil];
        [list setRowHeight:24];[list setUsesAlternatingRowBackgroundColors:YES];
        [list setDataSource:self];[list setDelegate:self];[list setTarget:self];[list setDoubleAction:@selector(join:)];
        [sc setDocumentView:list];[v addSubview:sc];
        button(v,self,14,68,114,@"Добавить",@selector(blank:));
        button(v,self,124,68,115,@"Удалить",@selector(remove:));
        label(v,260,464,410,@"Профиль подключения",15,YES);
        label(v,260,426,100,@"Название",13,NO);
        titleField=field(v,360,428,344,@"Например, Домашний сервер");
        label(v,260,385,96,@"Адрес",13,NO);
        hostField=field(v,360,387,262,@"user@host или SSH alias");
        portField=field(v,632,387,72,@"Порт");
        label(v,360,360,352,@"По умолчанию порт берётся из настроек OpenSSH.",11,NO);
        label(v,260,324,95,@"SSH-ключ",13,NO);
        keyField=field(v,360,326,233,@"Из ~/.ssh/config или SSH Agent");
        button(v,self,595,320,114,@"Выбрать…",@selector(chooseKey:));
        label(v,260,295,451,@"Сохраняется только путь к ключу. Пароль запрашивает OpenSSH.",11,NO);
        divider(v,260,197,445);
        pingButton=button(v,self,253,154,100,@"Ping",@selector(ping:));
        feedback=label(v,260,120,445,@"",12,NO);
        button(v,self,253,68,237,@"Импорт из ~/.ssh/config",@selector(importHosts:));
        button(v,self,574,68,135,@"Сохранить",@selector(save:));
        divider(v,20,55,685);
        button(v,self,303,12,126,@"SFTP (CLI)",@selector(transfer:));
        [button(v,self,555,12,154,@"Подключиться",@selector(join:))setKeyEquivalent:@"\r"];
        filter=field(v,20,434,214,@"Поиск по имени, группе, ★");[filter setDelegate:(id)self];
        label(v,260,261,91,@"Группа",13,NO);
        groupField=field(v,360,262,344,@"Например, Работа");
        label(v,260,222,90,@"Метка",13,NO);
        tagChoice=popup(v,360,222,164,[NSArray arrayWithObjects:@"Без метки",@"● Production",@"● Dev",@"● Test",nil]);
        favorite=button(v,self,546,220,155,@"★ Избранное",NULL);[favorite setButtonType:NSSwitchButton];
        button(v,self,13,12,156,@"Импорт файла…",@selector(importFile:));
        button(v,self,166,12,130,@"Экспорт…",@selector(exportFile:));
        button(v,self,350,154,197,@"Проверить порт SSH",@selector(checkPort:));
        button(v,self,425,12,132,@"Файлы SFTP…",@selector(files:));
        [book setInitialFirstResponder:hostField];[self refreshList:nil];
        if([hosts count])[list selectRowIndexes:[NSIndexSet indexSetWithIndex:0] byExtendingSelection:NO];
        else [self blank:nil];
    }
    [book makeKeyAndOrderFront:nil];
}
-(NSInteger)numberOfRowsInTableView:(NSTableView*)table{return [visible count];}
-(id)tableView:(NSTableView*)table objectValueForTableColumn:(NSTableColumn*)column row:(NSInteger)row{
    NSDictionary *d=[visible objectAtIndex:row];
    NSString *g=[d objectForKey:@"Group"];
    return [NSString stringWithFormat:@"%@%@%@",[[d objectForKey:@"Star"]boolValue]?@"★ ":@"",[g length]?[g stringByAppendingString:@" / "]:@"",profileTitle(d)];
}
-(void)tableViewSelectionDidChange:(NSNotification*)note{
    if(rebuilding)return;
    NSInteger i=[list selectedRow];if(i<0||i>=(NSInteger)[visible count])return;
    NSDictionary *d=[visible objectAtIndex:i];
    [groupField setStringValue:[d objectForKey:@"Group"]?:@""];
    [favorite setState:[[d objectForKey:@"Star"]boolValue]];
    [tagChoice selectItemAtIndex:MAX(0,[tagChoice indexOfItemWithTitle:[d objectForKey:@"Tag"]?:@""])];
    [titleField setStringValue:[d objectForKey:@"Name"]];[hostField setStringValue:[d objectForKey:@"Host"]];
    [portField setStringValue:[d objectForKey:@"Port"]?:@""];[keyField setStringValue:[d objectForKey:@"Key"]?:@""];
    [feedback setStringValue:@""];[self rememberFields];
}
-(void)blank:(id)sender{
    if(![self allowDiscard])return;
    [groupField setStringValue:@""];[favorite setState:0];[tagChoice selectItemAtIndex:0];
    [list deselectAll:nil];[titleField setStringValue:@""];[hostField setStringValue:@""];
    [portField setStringValue:@""];[keyField setStringValue:@""];[feedback setStringValue:@"Новый профиль"];
    [self rememberFields];[book makeFirstResponder:titleField];
}
-(void)chooseKey:(id)sender{
    NSOpenPanel *p=[NSOpenPanel openPanel];[p setCanChooseDirectories:NO];[p setAllowsMultipleSelection:NO];
    [p setShowsHiddenFiles:YES];[p setPrompt:@"Выбрать"];
    if([p runModalForDirectory:[@"~/.ssh" stringByExpandingTildeInPath] file:nil types:nil]==NSOKButton)
        [keyField setStringValue:[p filename]];
}
-(void)persist{
    [Defaults setObject:hosts forKey:@"Servers"];[Defaults synchronize];[self refreshList:nil];
}
-(NSDictionary*)profile{
    NSString *h=trim([hostField stringValue]),*n=trim([portField stringValue]),*k=trim([keyField stringValue]);
    NSString *name=trim([titleField stringValue]);
    if(!addressOK(h,n)){[feedback setStringValue:@"Проверьте адрес и порт (1–65535)."];return nil;}
    BOOL dir=NO;
    if([k length]&&(![[k stringByExpandingTildeInPath] isAbsolutePath]||![[NSFileManager defaultManager]fileExistsAtPath:[k stringByExpandingTildeInPath] isDirectory:&dir]||dir)){
        [feedback setStringValue:@"Выберите существующий файл ключа."];return nil;
    }
    return [NSDictionary dictionaryWithObjectsAndKeys:[name length]?name:h,@"Name",h,@"Host",n,@"Port",k,@"Key",trim([groupField stringValue]),@"Group",
        [NSNumber numberWithBool:[favorite state]],@"Star",[tagChoice indexOfSelectedItem]?[tagChoice titleOfSelectedItem]:@"",@"Tag",nil];
}
-(void)save:(id)sender{
    NSDictionary *d=[self profile];if(!d)return;
    NSInteger i=[list selectedRow];
    if(i<0)[hosts addObject:d];else [hosts replaceObjectAtIndex:[hosts indexOfObjectIdenticalTo:[visible objectAtIndex:i]] withObject:d];
    [self rememberFields];[filter setStringValue:@""];[self persist];
    i=[visible indexOfObjectIdenticalTo:d];[list selectRowIndexes:[NSIndexSet indexSetWithIndex:i] byExtendingSelection:NO];
    [list scrollRowToVisible:i];[feedback setStringValue:@"Профиль сохранён"];
}
-(void)remove:(id)sender{
    NSInteger i=[list selectedRow];if(i<0)return;
    if(NSRunAlertPanel(@"Удалить профиль?",@"Файл ключа и настройки OpenSSH останутся на диске.",@"Удалить",@"Отменить",nil)!=NSAlertDefaultReturn)return;
    [hosts removeObjectIdenticalTo:[visible objectAtIndex:i]];[self rememberFields];[self persist];[self blank:nil];
}
-(void)importHosts:(id)sender{
    NSString *cfg=[NSString stringWithContentsOfFile:[@"~/.ssh/config" stringByExpandingTildeInPath] encoding:NSUTF8StringEncoding error:NULL];
    NSMutableSet *known=[NSMutableSet setWithArray:[hosts valueForKey:@"Host"]];int count=0;
    for(NSString *line in [cfg componentsSeparatedByString:@"\n"]){
        NSArray *words=[trim(line) componentsSeparatedByCharactersInSet:[NSCharacterSet whitespaceCharacterSet]];
        if(![[[words objectAtIndex:0] lowercaseString] isEqual:@"host"])continue;
        for(NSUInteger i=1;i<[words count];i++){
            NSString *h=[words objectAtIndex:i];if([h hasPrefix:@"#"])break;
            if(!addressOK(h,@"")||[known containsObject:h])continue;
            [hosts addObject:[NSDictionary dictionaryWithObjectsAndKeys:h,@"Name",h,@"Host",nil]];[known addObject:h];count++;
        }
    }
    [self persist];[feedback setStringValue:[NSString stringWithFormat:@"Добавлено профилей — %d",count]];
}
-(void)ping:(id)sender{
    if(pingTask)return;
    NSString *target=[[trim([hostField stringValue]) componentsSeparatedByString:@"@"]lastObject];
    if(!addressOK(target,@"")){[feedback setStringValue:@"Введите имя хоста или IP."];return;}
    [pingTarget release];pingTarget=[target copy];
    pingTask=[NSTask new];[pingTask setLaunchPath:[target rangeOfString:@":"].location==NSNotFound?@"/sbin/ping":@"/sbin/ping6"];
    [pingTask setArguments:[NSArray arrayWithObjects:@"-c",@"1",target,nil]];
    [pingTask setStandardOutput:[NSFileHandle fileHandleWithNullDevice]];[pingTask setStandardError:[NSFileHandle fileHandleWithNullDevice]];
    [[NSNotificationCenter defaultCenter] addObserver:self selector:@selector(pingDone:) name:NSTaskDidTerminateNotification object:pingTask];
    [pingButton setEnabled:NO];[feedback setStringValue:@"Ожидание ответа…"];
    @try{[pingTask launch];[self performSelector:@selector(timeout:) withObject:pingTask afterDelay:4];}
    @catch(NSException *e){[self pingDone:nil];}
}
-(void)timeout:(NSTask*)task{if(task==pingTask&&[task isRunning])[task terminate];}
-(void)pingDone:(NSNotification*)note{
    [NSObject cancelPreviousPerformRequestsWithTarget:self selector:@selector(timeout:) object:pingTask];
    [[NSNotificationCenter defaultCenter] removeObserver:self name:NSTaskDidTerminateNotification object:pingTask];
    BOOL ok=note&&[pingTask terminationStatus]==0;
    [feedback setStringValue:[NSString stringWithFormat:@"%@ — %@",pingTarget,ok?@"есть ответ":@"нет ответа ICMP"]];
    [pingButton setEnabled:YES];[pingTask release];pingTask=nil;
}
-(void)join:(id)sender{NSDictionary *d=[self profile];if(d){[book orderOut:nil];[self openProfile:d sftp:NO];}}
-(void)transfer:(id)sender{NSDictionary *d=[self profile];if(d){[book orderOut:nil];[self openProfile:d sftp:YES];}}
-(void)openProfile:(NSDictionary*)d sftp:(BOOL)sftp{
    if(!addressOK([d objectForKey:@"Host"],[d objectForKey:@"Port"]))return;
    NSString *exe=sftp?@"/opt/local/bin/sftp":@"/opt/local/bin/ssh";
    if(![[NSFileManager defaultManager]isExecutableFileAtPath:exe]){
        NSRunAlertPanel(@"Нет OpenSSH из MacPorts",@"Установите порт openssh или откройте локальное окно.",nil,nil,nil);return;
    }
    NSMutableArray *a=[NSMutableArray arrayWithArray:[Defaults arrayForKey:@"Recent"]];
    [a removeObject:d];[a insertObject:d atIndex:0];if([a count]>8)[a removeLastObject];
    [Defaults setObject:a forKey:@"Recent"];[self rebuildRecent];
    prepareSession(d,sftp);
    if([Defaults boolForKey:@"InTabs"]){
        if(currentWorkspace()){[currentWorkspace() addSession:NO];return;}
        for(Workspace *w in [NSApp windows])if([w isKindOfClass:[Workspace class]]){
            [w addSession:NO];[w makeKeyAndOrderFront:nil];return;
        }
    }
    [self newWindow:nil];
}
-(void)rebuildRecent{
    [recent removeAllItems];
    for(NSDictionary *d in [Defaults arrayForKey:@"Recent"]){
        NSMenuItem *item=[recent addItemWithTitle:[d objectForKey:@"Name"] action:@selector(again:) keyEquivalent:@""];
        [item setTarget:self];[item setRepresentedObject:d];
    }
    if([recent numberOfItems])[recent addItem:[NSMenuItem separatorItem]];
    [[recent addItemWithTitle:@"Очистить список" action:@selector(clearRecent:) keyEquivalent:@""]setTarget:self];
}
-(void)again:(id)sender{NSDictionary *d=[[[sender representedObject] retain]autorelease];[self openProfile:d sftp:NO];}
-(void)clearRecent:(id)sender{[Defaults removeObjectForKey:@"Recent"];[self rebuildRecent];}
