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
        emptyResults=label(v,28,400,194,@"Ничего не найдено",13,NO);[emptyResults setHidden:YES];
        removeProfile=button(v,self,124,68,115,@"Удалить",@selector(remove:));
        label(v,260,464,410,@"Профиль подключения",15,YES);
        label(v,260,426,100,@"Название",13,NO);
        titleField=field(v,360,428,344,@"Например, Домашний сервер");
        label(v,260,385,96,@"Адрес",13,NO);
        hostField=field(v,360,387,262,@"user@host или SSH alias");
        portField=field(v,632,387,72,@"Порт");
        addressHint=label(v,360,360,352,@"",11,NO);
        [hostField setDelegate:(id)self];[portField setDelegate:(id)self];
        label(v,260,324,95,@"SSH-ключ",13,NO);
        keyField=field(v,360,326,233,@"Из ~/.ssh/config или SSH Agent");
        keyButton=button(v,self,595,320,114,@"Выбрать…",@selector(chooseKey:));
        label(v,260,295,451,@"Сохраняется только путь к ключу. Пароль запрашивает OpenSSH.",11,NO);
        divider(v,260,197,445);
        pingButton=button(v,self,253,154,100,@"Ping",@selector(ping:));
        feedback=label(v,260,120,445,@"",12,NO);
        NSPopUpButton *actions=[[[NSPopUpButton alloc]initWithFrame:NSMakeRect(17,15,216,26) pullsDown:YES]autorelease];
        [actions addItemWithTitle:@"Импорт и экспорт"];
        NSMenu *m=[actions menu];
        [[m addItemWithTitle:@"Импорт из ~/.ssh/config" action:@selector(importHosts:) keyEquivalent:@""]setTarget:self];
        [[m addItemWithTitle:@"Импорт из файла…" action:@selector(importFile:) keyEquivalent:@""]setTarget:self];
        [m addItem:[NSMenuItem separatorItem]];
        [[m addItemWithTitle:@"Экспорт…" action:@selector(exportFile:) keyEquivalent:@""]setTarget:self];
        [v addSubview:actions];
        saveProfile=button(v,self,574,68,135,@"Сохранить",@selector(save:));
        divider(v,20,55,685);
        label(v,260,14,55,@"SFTP",13,NO);
        consoleProfile=button(v,self,314,12,116,@"Консоль",@selector(transfer:));
        joinProfile=button(v,self,555,12,154,@"Подключиться",@selector(join:));[joinProfile setKeyEquivalent:@"\r"];
        filter=[[[NSSearchField alloc]initWithFrame:NSMakeRect(20,434,214,23)]autorelease];
        [[filter cell]setPlaceholderString:@"Имя, группа, ★"];
        [filter setDelegate:(id)self];[filter setTarget:self];[filter setAction:@selector(searchAction:)];
        [v addSubview:filter];
        label(v,260,261,91,@"Группа",13,NO);
        groupField=field(v,360,262,344,@"Например, Работа");
        label(v,260,222,90,@"Метка",13,NO);
        tagChoice=popup(v,360,222,164,[NSArray arrayWithObjects:@"Без метки",@"● Production",@"● Dev",@"● Test",nil]);
        favorite=button(v,self,546,220,155,@"★ Избранное",NULL);[favorite setButtonType:NSSwitchButton];
        portCheck=button(v,self,350,154,197,@"Проверить порт SSH",@selector(checkPort:));
        filesProfile=button(v,self,429,12,121,@"Файлы…",@selector(files:));
        [book setInitialFirstResponder:hostField];[self refreshList:nil];
        if([hosts count])[list selectRowIndexes:[NSIndexSet indexSetWithIndex:0] byExtendingSelection:NO];
        else [self blank:nil];
    }
    [book makeKeyAndOrderFront:nil];
}
-(void)clearAddressHint{
    [addressHint setStringValue:@"По умолчанию порт берётся из настроек OpenSSH."];
    [addressHint setTextColor:[NSColor darkGrayColor]];
}
-(BOOL)validateHost:(NSString*)host port:(NSString*)number{
    if(addressOK(host,number)){[self clearAddressHint];return YES;}
    BOOL badPort=!addressOK(@"host",number);
    [addressHint setTextColor:styleColor(0xa52a38)];
    [addressHint setStringValue:badPort?@"Введите порт от 1 до 65535 или оставьте поле пустым.":@"Проверьте адрес сервера или псевдоним SSH."];
    [feedback setStringValue:@""];
    NSTextField *field=badPort?portField:hostField;
    [book makeFirstResponder:field];[field selectText:nil];return NO;
}
-(void)updateProfileButtons{
    BOOL selected=[list selectedRow]>=0;
    BOOL editing=selected||![trim([filter stringValue])length];
    BOOL ready=editing&&[trim([hostField stringValue])length]>0;
    [removeProfile setEnabled:selected];
    for(NSControl *c in [NSArray arrayWithObjects:titleField,hostField,portField,keyField,keyButton,groupField,tagChoice,favorite,nil])
        [c setEnabled:editing];
    for(NSControl *c in [NSArray arrayWithObjects:saveProfile,joinProfile,consoleProfile,filesProfile,portCheck,nil])
        [c setEnabled:ready];
    [pingButton setEnabled:ready&&!pingTask];
}
-(NSInteger)numberOfRowsInTableView:(NSTableView*)table{return [visible count];}
-(id)tableView:(NSTableView*)table objectValueForTableColumn:(NSTableColumn*)column row:(NSInteger)row{
    NSDictionary *d=[visible objectAtIndex:row];
    return [NSString stringWithFormat:@"%@%@%@",[[d objectForKey:@"Star"]boolValue]?@"★ ":@"",
        [[d objectForKey:@"Tag"]length]?@"● ":@"",[d objectForKey:@"Name"]];
}
-(NSString*)tableView:(NSTableView*)table toolTipForCell:(NSCell*)cell rect:(NSRectPointer)rect tableColumn:(NSTableColumn*)column row:(NSInteger)row mouseLocation:(NSPoint)mouse{
    if(row<0||row>=(NSInteger)[visible count])return nil;
    NSDictionary *d=[visible objectAtIndex:row];
    NSString *group=[d objectForKey:@"Group"];
    return [NSString stringWithFormat:@"%@%@ — %@",[group length]?[group stringByAppendingString:@" / "]:@"",profileTitle(d),[d objectForKey:@"Host"]];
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
    [feedback setStringValue:@""];[self rememberFields];[self clearAddressHint];[self updateProfileButtons];
}
-(void)blank:(id)sender{
    if(![self allowDiscard])return;
    if(sender&&[[filter stringValue]length]){[filter setStringValue:@""];[self refreshList:nil];}
    [groupField setStringValue:@""];[favorite setState:0];[tagChoice selectItemAtIndex:0];
    [list deselectAll:nil];[titleField setStringValue:@""];[hostField setStringValue:@""];
    [portField setStringValue:@""];[keyField setStringValue:@""];[feedback setStringValue:@"Новый профиль"];
    [self rememberFields];[self clearAddressHint];[self updateProfileButtons];
    if([trim([filter stringValue])length])[feedback setStringValue:@"Выберите профиль или нажмите «Добавить»."];
    else [book makeFirstResponder:titleField];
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
    if(![self validateHost:h port:n])return nil;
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
    NSDictionary *d=[visible objectAtIndex:i];
    NSString *question=[NSString stringWithFormat:@"Удалить профиль «%@»?",[d objectForKey:@"Name"]];
    if(NSRunAlertPanel(question,@"Сервер %@. Файл ключа и настройки OpenSSH останутся на диске.",@"Отменить",@"Удалить",nil,[d objectForKey:@"Host"])!=NSAlertAlternateReturn)return;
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
    [pingTask release];pingTask=nil;[self updateProfileButtons];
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
    NSArray *connections=[Defaults arrayForKey:@"Recent"];
    for(NSDictionary *d in connections){
        NSString *name=[d objectForKey:@"Name"];
        for(NSDictionary *other in connections)if(other!=d&&[[other objectForKey:@"Name"]isEqual:name]){
            NSString *p=[d objectForKey:@"Port"];
            name=[NSString stringWithFormat:@"%@ — %@%@",name,[d objectForKey:@"Host"],[p length]?[@":" stringByAppendingString:p]:@""];break;
        }
        NSMenuItem *item=[recent addItemWithTitle:name action:@selector(again:) keyEquivalent:@""];
        [item setTarget:self];[item setRepresentedObject:d];
    }
    if([recent numberOfItems])[recent addItem:[NSMenuItem separatorItem]];
    [[recent addItemWithTitle:@"Очистить список" action:@selector(clearRecent:) keyEquivalent:@""]setTarget:self];
}
-(void)again:(id)sender{NSDictionary *d=[[[sender representedObject] retain]autorelease];[self openProfile:d sftp:NO];}
-(void)clearRecent:(id)sender{[Defaults removeObjectForKey:@"Recent"];[self rebuildRecent];}
