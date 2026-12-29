-(void)choice:(NSString*)key in:(NSView*)v at:(int)y title:(NSString*)title items:(NSArray*)items{
    label(v,20,y,175,title,13,NO);
    NSPopUpButton *p=popup(v,200,y,290,items);
    [p setTarget:self];[p setAction:@selector(preview:)];
    [options setObject:p forKey:key];
}
-(void)check:(NSString*)key in:(NSView*)v at:(int)y title:(NSString*)title{
    NSButton *b=button(v,self,18,y,475,title,@selector(preview:));
    [b setButtonType:NSSwitchButton];[options setObject:b forKey:key];
}
-(void)preview:(id)sender{
    int t=(int)[[options objectForKey:@"Theme"]indexOfSelectedItem];
    int f=(int)[[options objectForKey:@"Font"]indexOfSelectedItem];
    int h=(int)[[options objectForKey:@"Spacing"]indexOfSelectedItem];
    int c=(int)[[options objectForKey:@"Caret"]indexOfSelectedItem];
    int tint=(int)[[options objectForKey:@"Tint"]indexOfSelectedItem];
    NSFont *font=[NSFont fontWithName:f==1?@"Menlo":f==2?@"Monaco":@"JetBrainsMonoNLNFM-Regular" size:10+[sizeChoice indexOfSelectedItem]];
    for(NSTextField *l in [NSArray arrayWithObjects:sample,sample2,nil]){
        [l setDrawsBackground:YES];[l setFont:font?:[NSFont userFixedPitchFontOfSize:15]];
        [l setBackgroundColor:styleColor(backgrounds[t])];[l setTextColor:styleColor(l==sample?foregrounds[t]:carets[tint])];
        [l setAlphaValue:1-.1*[[options objectForKey:@"Fade"]indexOfSelectedItem]];
    }
    [sample setFrame:NSMakeRect(32,99+h,516,46)];
    [sample2 setFrame:NSMakeRect(32,53,516,46+h)];
    [sample2 setStringValue:[@"  $ " stringByAppendingString:c==2?@"_":c==3?@"│":@"█"]];
    [self describeMode:nil];
}
-(void)describeMode:(id)sender{
    Workspace *w=(Workspace*)[NSApp mainWindow];
    Terminal *t=[w isKindOfClass:[Workspace class]]?[w active]:nil;
    if(!t)for(Workspace *candidate in [NSApp windows])if([candidate isKindOfClass:[Workspace class]]){t=[candidate active];break;}
    NSString *actual=t?(t->presenter.gl?@"GPU":@"CPU"):@"—";
    NSString *hint=[renderChoice indexOfSelectedItem]==0?@"Авто выбирает CPU на батарее и GPU от сети.":@"При прокрутке истории используется CPU.";
    [powerLabel setStringValue:[NSString stringWithFormat:@"Сейчас %@. %@",actual,hint]];
}
-(void)resetOptions:(id)sender{
    for(NSString *key in options){
        id control=[options objectForKey:key];
        NSInteger n=sender?([key isEqual:@"Size"]?15:[key isEqual:@"HistoryIndex"]?1:0):[Defaults integerForKey:key];
        if([key isEqual:@"Size"])n-=10;
        if([control isKindOfClass:[NSPopUpButton class]])[control selectItemAtIndex:MAX(0,MIN(n,[control numberOfItems]-1))];
        else [control setState:n];
    }
    [self preview:nil];
}
-(void)preferences:(id)sender{
    if(!prefs){
        options=[NSMutableDictionary new];prefs=panel(@"Настройки TurboNall",580,492);[prefs setDelegate:(id)self];
        NSView *v=[prefs contentView];
        NSTabView *tabs=[[[NSTabView alloc]initWithFrame:NSMakeRect(12,155,556,322)]autorelease];[v addSubview:tabs];
        NSView *pages[4];int i=0;
        for(NSString *name in [NSArray arrayWithObjects:@"Основные",@"Оформление",@"Подключения",@"Дополнительно",nil]){
            NSTabViewItem *item=[[[NSTabViewItem alloc]initWithIdentifier:name]autorelease];
            [item setLabel:name];pages[i]=[[[NSView alloc]initWithFrame:[tabs contentRect]]autorelease];
            [item setView:pages[i++]];[tabs addTabViewItem:item];
        }
        [self check:@"Restore" in:pages[0] at:225 title:@"Восстанавливать вкладки и панели после выхода через ⌘Q"];
        label(pages[0],38,203,470,@"Откроются новые подключения. Команды не повторяются.",11,NO);
        [self check:@"StartBook" in:pages[0] at:162 title:@"При запуске показывать список серверов"];
        [self choice:@"HistoryIndex" in:pages[0] at:103 title:@"История прокрутки" items:[NSArray arrayWithObjects:@"1 000 строк",@"4 000 строк",@"10 000 строк",@"20 000 строк",nil]];
        NSView *a=pages[1];
        [self choice:@"Theme" in:a at:248 title:@"Тема" items:[NSArray arrayWithObjects:@"Ночь",@"Океан",@"Бумага",nil]];
        [self choice:@"Font" in:a at:217 title:@"Шрифт" items:[NSArray arrayWithObjects:@"JetBrains Mono Nerd Font",@"Menlo",@"Monaco",nil]];
        NSMutableArray *sizes=[NSMutableArray array];
        for(int n=10;n<=36;n++)[sizes addObject:[NSString stringWithFormat:@"%d пт",n]];
        [self choice:@"Size" in:a at:186 title:@"Размер" items:sizes];sizeChoice=[options objectForKey:@"Size"];
        [self choice:@"Spacing" in:a at:155 title:@"Интервал строк" items:[NSArray arrayWithObjects:@"Обычный",@"+1 пт",@"+2 пт",@"+3 пт",@"+4 пт",@"+5 пт",@"+6 пт",nil]];
        [self choice:@"Fade" in:a at:124 title:@"Прозрачность окна" items:[NSArray arrayWithObjects:@"0 %",@"10 %",@"20 %",@"30 %",@"40 %",nil]];
        [self choice:@"Caret" in:a at:93 title:@"Курсор" items:[NSArray arrayWithObjects:@"Задаёт программа",@"Блок",@"Подчёркивание",@"Линия",nil]];
        [self choice:@"Tint" in:a at:62 title:@"Цвет курсора" items:[NSArray arrayWithObjects:@"Мятный",@"Янтарный",@"Синий",@"Красный",nil]];
        [self check:@"Blink" in:a at:18 title:@"Мигающий курсор"];
        [self check:@"Agent" in:pages[2] at:224 title:@"Добавлять ключи в SSH Agent при подключении"];
        [self check:@"InTabs" in:pages[2] at:179 title:@"Открывать подключения во вкладках"];
        button(pages[2],self,14,122,202,@"Список серверов…",@selector(showBook:));
        [self choice:@"Renderer" in:pages[3] at:227 title:@"Рендеринг" items:[NSArray arrayWithObjects:@"Авто",@"CPU · Core Graphics",@"GPU · OpenGL",nil]];
        renderChoice=[options objectForKey:@"Renderer"];
        powerLabel=label(pages[3],22,192,485,@"",12,NO);
        label(pages[3],22,164,485,@"Прозрачность окна и изображения переключают вывод на CPU.",11,NO);
        sample=label(v,32,99,516,@"  dev@air  ~/Проекты",13,NO);
        sample2=label(v,32,53,516,@"",13,NO);
        button(v,self,20,10,177,@"По умолчанию",@selector(resetOptions:));
        button(v,self,310,10,120,@"Отменить",@selector(cancelPanel:));
        [button(v,self,428,10,135,@"Применить",@selector(apply:))setKeyEquivalent:@"\r"];
    }
    if(![prefs isVisible]){
        [self resetOptions:nil];
        statusTimer=[NSTimer scheduledTimerWithTimeInterval:1 target:self selector:@selector(describeMode:) userInfo:nil repeats:YES];
    }
    [prefs makeKeyAndOrderFront:nil];
}
-(void)windowWillClose:(NSNotification*)n{
    if([n object]==prefs){[statusTimer invalidate];statusTimer=nil;}
    if([n object]==commands){[snippetTarget release];snippetTarget=nil;}
}
-(void)cancelPanel:(id)sender{[[sender window]close];}
-(void)apply:(id)sender{
    for(NSString *key in options){
        id control=[options objectForKey:key];
        NSInteger n=[control isKindOfClass:[NSPopUpButton class]]?[control indexOfSelectedItem]:[control state];
        [Defaults setInteger:n+([key isEqual:@"Size"]?10:0) forKey:key];
    }
    if(![Defaults boolForKey:@"Restore"])[Defaults removeObjectForKey:@"Windows"];
    [Defaults synchronize];settingsChanged(YES);[prefs close];
}
-(void)selectSnippet:(id)sender{
    [snippetField setStringValue:[snippetList titleOfSelectedItem]?:@""];
}
-(void)editSnippets:(id)sender{
    NSString *s=[snippetField stringValue];
    if(![s length])return;
    if([sender tag]==1){
        if([snippetList indexOfItemWithTitle:s]<0)[snippetList addItemWithTitle:s];
        [snippetList selectItemWithTitle:s];
    }else if([sender tag]==2){
        if([snippetList indexOfSelectedItem]>=0)[snippetList removeItemAtIndex:[snippetList indexOfSelectedItem]];
        [self selectSnippet:nil];
    }else{
        if(!snippetTarget||!snippetTarget->owner||snippetTarget->fd<0){NSBeep();return;}
        [snippetTarget insertTextSafely:s];[commands close];return;
    }
    [Defaults setObject:[snippetList itemTitles] forKey:@"Snippets"];
}
-(void)snippets:(id)sender{
    Workspace *w=currentWorkspace();if(!w){[commands makeKeyAndOrderFront:nil];return;}
    [snippetTarget release];snippetTarget=[[w active]retain];
    if(!commands){
        commands=panel(@"Избранные команды",520,185);[commands setDelegate:(id)self];
        NSView *v=[commands contentView];
        snippetList=popup(v,18,140,484,[Defaults arrayForKey:@"Snippets"]?:[NSArray array]);
        [snippetList setTarget:self];[snippetList setAction:@selector(selectSnippet:)];
        snippetField=field(v,20,102,480,@"Команда или фрагмент текста");
        label(v,20,66,485,@"Хранится на этом Mac. Не сохраняйте здесь пароли и токены.",12,NO);
        [button(v,self,12,17,125,@"Добавить",@selector(editSnippets:))setTag:1];
        [button(v,self,135,17,115,@"Удалить",@selector(editSnippets:))setTag:2];
        button(v,self,305,17,200,@"Вставить в терминал",@selector(editSnippets:));
        [self selectSnippet:nil];
    }
    [commands makeKeyAndOrderFront:nil];
}
