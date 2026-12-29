-(void)preferences:(id)sender{
    if(!prefs){
        prefs=panel(@"Настройки TurboNal",520,352);
        NSView *v=[prefs contentView];
        label(v,22,307,300,@"Отображение",15,YES);
        label(v,22,266,155,@"Рендеринг",13,NO);
        renderChoice=popup(v,178,266,314,[NSArray arrayWithObjects:@"Авто",@"CPU · Core Graphics",@"GPU · OpenGL",nil]);
        [renderChoice setTarget:self];[renderChoice setAction:@selector(describeMode:)];
        powerLabel=label(v,181,241,320,@"",11,NO);
        label(v,22,207,150,@"Размер шрифта",13,NO);
        sizeChoice=popup(v,178,207,104,[NSArray array]);
        for(int i=10;i<=36;i++)[sizeChoice addItemWithTitle:[NSString stringWithFormat:@"%d пт",i]];
        label(v,296,207,209,@"JetBrains Mono Nerd Font",12,NO);
        label(v,22,169,150,@"История прокрутки",13,NO);
        historyChoice=popup(v,178,169,202,[NSArray arrayWithObjects:@"1 000 строк",@"4 000 строк",@"10 000 строк",@"20 000 строк",nil]);
        divider(v,22,153,474);
        agent=button(v,self,21,111,478,@"Добавлять ключи в SSH Agent при подключении",NULL);
        startup=button(v,self,21,80,480,@"При запуске открывать список серверов",NULL);
        [agent setButtonType:NSSwitchButton];[startup setButtonType:NSSwitchButton];
        divider(v,22,64,474);
        button(v,self,256,15,114,@"Отменить",@selector(cancelPanel:));
        [button(v,self,366,15,135,@"Применить",@selector(apply:)) setKeyEquivalent:@"\r"];
    }
    [renderChoice selectItemAtIndex:[Defaults integerForKey:@"Renderer"]];
    [sizeChoice selectItemAtIndex:[Defaults integerForKey:@"Size"]-10];
    [historyChoice selectItemAtIndex:[Defaults integerForKey:@"HistoryIndex"]];
    [agent setState:[Defaults boolForKey:@"Agent"]];[startup setState:[Defaults boolForKey:@"StartBook"]];
    [self describeMode:nil];[prefs makeKeyAndOrderFront:nil];
}
-(void)describeMode:(id)sender{
    int m=[renderChoice indexOfSelectedItem];
    [powerLabel setStringValue:m==0?@"От батареи — CPU, от сети — GPU.":m==1?@"Экономнее на MacBook Air 2010.":@"Вывод через OpenGL. При ошибке включится CPU."];
}
-(void)cancelPanel:(id)sender{[[sender window] close];}
-(void)apply:(id)sender{
    [Defaults setInteger:[renderChoice indexOfSelectedItem] forKey:@"Renderer"];
    [Defaults setInteger:[sizeChoice indexOfSelectedItem]+10 forKey:@"Size"];
    [Defaults setInteger:[historyChoice indexOfSelectedItem] forKey:@"HistoryIndex"];
    [Defaults setBool:[agent state] forKey:@"Agent"];[Defaults setBool:[startup state] forKey:@"StartBook"];
    [Defaults synchronize];settingsChanged(YES);[prefs close];
}
-(void)showBook:(id)sender{
    if(!book){
        book=panel(@"Серверы",728,400);
        NSView *v=[book contentView];
        label(v,20,354,210,@"Мои серверы",15,YES);
        NSScrollView *sc=[[[NSScrollView alloc] initWithFrame:NSMakeRect(20,66,214,278)] autorelease];
        [sc setBorderType:NSBezelBorder];[sc setHasVerticalScroller:YES];[sc setAutohidesScrollers:YES];
        list=[[[NSTableView alloc] initWithFrame:[[sc contentView] bounds]] autorelease];
        NSTableColumn *col=[[[NSTableColumn alloc]initWithIdentifier:@"name"] autorelease];
        [col setWidth:189];[col setEditable:NO];[list addTableColumn:col];[list setHeaderView:nil];
        [list setRowHeight:24];[list setUsesAlternatingRowBackgroundColors:YES];
        [list setDataSource:self];[list setDelegate:self];[list setTarget:self];[list setDoubleAction:@selector(join:)];
        [sc setDocumentView:list];[v addSubview:sc];
        button(v,self,14,18,114,@"Добавить",@selector(blank:));
        button(v,self,124,18,115,@"Удалить",@selector(remove:));
        label(v,260,354,410,@"Профиль подключения",15,YES);
        label(v,260,316,100,@"Название",13,NO);
        titleField=field(v,360,318,344,@"Например, Домашний сервер");
        label(v,260,275,96,@"Адрес",13,NO);
        hostField=field(v,360,277,262,@"user@host или SSH alias");
        portField=field(v,632,277,72,@"Порт");
        label(v,360,250,352,@"По умолчанию порт берётся из настроек OpenSSH.",11,NO);
        label(v,260,211,95,@"SSH-ключ",13,NO);
        keyField=field(v,360,213,233,@"Из ~/.ssh/config или SSH Agent");
        button(v,self,595,207,114,@"Выбрать…",@selector(chooseKey:));
        label(v,260,177,451,@"Сохраняется только путь к ключу. Пароль запрашивает OpenSSH.",11,NO);
        divider(v,260,164,445);
        pingButton=button(v,self,253,118,100,@"Ping",@selector(ping:));
        feedback=label(v,357,121,353,@"",12,NO);
        button(v,self,253,76,237,@"Импорт из ~/.ssh/config",@selector(importHosts:));
        button(v,self,574,76,135,@"Сохранить",@selector(save:));
        divider(v,260,65,445);
        button(v,self,456,18,101,@"SFTP",@selector(transfer:));
        [button(v,self,555,18,154,@"Подключиться",@selector(join:))setKeyEquivalent:@"\r"];
        [book setInitialFirstResponder:hostField];
        if([hosts count])[list selectRowIndexes:[NSIndexSet indexSetWithIndex:0] byExtendingSelection:NO];
        else [self blank:nil];
    }
    [book makeKeyAndOrderFront:nil];
}
-(NSInteger)numberOfRowsInTableView:(NSTableView*)table{return [hosts count];}
-(id)tableView:(NSTableView*)table objectValueForTableColumn:(NSTableColumn*)column row:(NSInteger)row{
    return [[hosts objectAtIndex:row] objectForKey:@"Name"];
}
-(void)tableViewSelectionDidChange:(NSNotification*)note{
    NSInteger i=[list selectedRow];if(i<0||i>=(NSInteger)[hosts count])return;
    NSDictionary *d=[hosts objectAtIndex:i];
    [titleField setStringValue:[d objectForKey:@"Name"]];[hostField setStringValue:[d objectForKey:@"Host"]];
    [portField setStringValue:[d objectForKey:@"Port"]?:@""];[keyField setStringValue:[d objectForKey:@"Key"]?:@""];
    [feedback setStringValue:@""];
}
-(void)blank:(id)sender{
    [list deselectAll:nil];[titleField setStringValue:@""];[hostField setStringValue:@""];
    [portField setStringValue:@""];[keyField setStringValue:@""];[feedback setStringValue:@"Новый профиль"];
    [book makeFirstResponder:titleField];
}
-(void)chooseKey:(id)sender{
    NSOpenPanel *p=[NSOpenPanel openPanel];[p setCanChooseDirectories:NO];[p setAllowsMultipleSelection:NO];
    [p setShowsHiddenFiles:YES];[p setPrompt:@"Выбрать"];
    if([p runModalForDirectory:[@"~/.ssh" stringByExpandingTildeInPath] file:nil types:nil]==NSOKButton)
        [keyField setStringValue:[p filename]];
}
-(void)persist{
    [Defaults setObject:hosts forKey:@"Servers"];[Defaults synchronize];[list reloadData];
}
-(NSDictionary*)profile{
    NSString *h=trim([hostField stringValue]),*n=trim([portField stringValue]),*k=trim([keyField stringValue]);
    NSString *name=trim([titleField stringValue]);
    if(!addressOK(h,n)){[feedback setStringValue:@"Проверьте адрес и порт (1–65535)."];return nil;}
    BOOL dir=NO;
    if([k length]&&(![[k stringByExpandingTildeInPath] isAbsolutePath]||![[NSFileManager defaultManager]fileExistsAtPath:[k stringByExpandingTildeInPath] isDirectory:&dir]||dir)){
        [feedback setStringValue:@"Выберите существующий файл ключа."];return nil;
    }
    return [NSDictionary dictionaryWithObjectsAndKeys:[name length]?name:h,@"Name",h,@"Host",n,@"Port",k,@"Key",nil];
}
-(void)save:(id)sender{
    NSDictionary *d=[self profile];if(!d)return;
    NSInteger i=[list selectedRow];
    if(i<0){i=[hosts count];[hosts addObject:d];}else [hosts replaceObjectAtIndex:i withObject:d];
    [self persist];[list selectRowIndexes:[NSIndexSet indexSetWithIndex:i] byExtendingSelection:NO];
    [list scrollRowToVisible:i];[feedback setStringValue:@"Профиль сохранён"];
}
-(void)remove:(id)sender{
    NSInteger i=[list selectedRow];if(i<0)return;
    if(NSRunAlertPanel(@"Удалить профиль?",@"Файл ключа и настройки OpenSSH останутся на диске.",@"Удалить",@"Отменить",nil)!=NSAlertDefaultReturn)return;
    [hosts removeObjectAtIndex:i];[self persist];[self blank:nil];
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
    remote=[d objectForKey:@"Host"];port=[d objectForKey:@"Port"];identity=[[d objectForKey:@"Key"] stringByExpandingTildeInPath];fileTransfer=sftp;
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
