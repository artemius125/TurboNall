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
    int points=10+(int)[sizeChoice indexOfSelectedItem];
    NSFont *font=[NSFont fontWithName:f==1?@"Menlo":f==2?@"Monaco":@"JetBrainsMonoNLNFM-Regular" size:points]?:[NSFont userFixedPitchFontOfSize:points];
    CGFloat line=ceil([font ascender]-[font descender]+[font leading])+4;
    CGFloat pitch=MAX(line,ceil(points*1.35)+h);
    BOOL single=line+pitch>86;
    unsigned accent=0x33cccc;
    if([[options objectForKey:@"Contrast"]state])accent=readableInk(accent,backgrounds[t]);
    NSString *prompt=single?@"dev@air  ":@"dev@air  ~/Проекты";
    NSString *caret=c==2?@"_":c==3?@"│":@"█";
    NSString *text=[NSString stringWithFormat:@"%@PASS  $ %@",single?prompt:@"",caret];
    NSMutableAttributedString *row=[[[NSMutableAttributedString alloc]initWithString:text]autorelease];
    NSRange all=NSMakeRange(0,[text length]);
    [row addAttribute:NSFontAttributeName value:font range:all];
    [row addAttribute:NSForegroundColorAttributeName value:styleColor(foregrounds[t]) range:all];
    [row addAttribute:NSForegroundColorAttributeName value:styleColor(accent) range:[text rangeOfString:@"PASS"]];
    [row addAttribute:NSForegroundColorAttributeName value:styleColor(carets[tint]) range:[text rangeOfString:caret]];
    [previewBackground setFillColor:styleColor(backgrounds[t])];[previewBackground setNeedsDisplay:YES];
    CGFloat alpha=1-.1*[[options objectForKey:@"Fade"]indexOfSelectedItem];
    [previewBackground setAlphaValue:alpha];[sample setAlphaValue:alpha];[sample2 setAlphaValue:alpha];
    CGFloat y=floor(99-(line+(single?0:pitch))/2);
    [sample setFrame:NSMakeRect(46,y+pitch,488,line)];
    [sample setHidden:single||[previewBackground isHidden]];
    [sample setFont:font];[sample setTextColor:styleColor(foregrounds[t])];[sample setStringValue:prompt];
    [sample2 setFrame:NSMakeRect(46,y,488,line)];[sample2 setAttributedStringValue:row];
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
-(void)tabView:(NSTabView*)tabs didSelectTabViewItem:(NSTabViewItem*)item{
    BOOL show=[[item identifier]isEqual:@"Оформление"];
    [previewBackground setHidden:!show];[sample2 setHidden:!show];[sample setHidden:!show];
    CGFloat reduction=preferenceInset([tabs indexOfTabViewItem:item]);
    CGFloat delta=(show?492:386-reduction)-NSHeight([[prefs contentView]bounds]);
    if(delta){
        NSRect frame=[prefs frame];frame.origin.y-=delta;frame.size.height+=delta;
        [prefs setFrame:frame display:NO];
        [tabs setFrame:NSMakeRect(12,show?155:49,556,322-reduction)];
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
        [[options objectForKey:@"Blink"]setFrameSize:NSMakeSize(175,32)];
        [self check:@"Contrast" in:a at:18 title:@"Повысить контраст цветов"];
        NSButton *contrast=[options objectForKey:@"Contrast"];
        [contrast setFrame:NSMakeRect(201,18,290,32)];
        [contrast setToolTip:@"Только для цветов палитры на основном фоне. Цвета RGB остаются без изменений."];
        [self check:@"Agent" in:pages[2] at:224 title:@"Добавлять ключи в SSH Agent при подключении"];
        [self check:@"InTabs" in:pages[2] at:179 title:@"Открывать подключения во вкладках"];
        button(pages[2],self,14,122,202,@"Список серверов…",@selector(showBook:));
        [self choice:@"Renderer" in:pages[3] at:227 title:@"Рендеринг" items:[NSArray arrayWithObjects:@"Авто",@"CPU · Core Graphics",@"GPU · OpenGL",nil]];
        renderChoice=[options objectForKey:@"Renderer"];
        powerLabel=label(pages[3],22,192,485,@"",12,NO);
        label(pages[3],22,164,485,@"Прозрачность окна и изображения переключают вывод на CPU.",11,NO);
        for(int page=0;page<4;page++)for(NSView *control in [pages[page]subviews]){
            NSPoint origin=[control frame].origin;origin.y-=preferenceInset(page);[control setFrameOrigin:origin];
        }
        previewBackground=[[[NSBox alloc]initWithFrame:NSMakeRect(32,53,516,92)]autorelease];
        [previewBackground setBoxType:NSBoxCustom];[previewBackground setBorderType:NSNoBorder];
        [previewBackground setTitlePosition:NSNoTitle];[previewBackground setTransparent:NO];[v addSubview:previewBackground];
        sample=label(v,32,99,516,@"",13,NO);
        sample2=label(v,32,53,516,@"",13,NO);
        [tabs setDelegate:(id)self];[self tabView:tabs didSelectTabViewItem:[tabs selectedTabViewItem]];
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
-(void)updateSnippetButtons{
    NSString *s=[snippetField stringValue];
    BOOL empty=![snippetList numberOfItems],typed=[s length]>0;
    [snippetList setHidden:empty];[snippetHint setHidden:!empty];
    [snippetAdd setEnabled:typed&&[snippetList indexOfItemWithTitle:s]<0];
    [snippetDelete setEnabled:!empty&&[s isEqual:[snippetList titleOfSelectedItem]]];
    [snippetInsert setEnabled:typed&&snippetTarget&&snippetTarget->owner&&snippetTarget->fd>=0];
}
-(void)selectSnippet:(id)sender{
    [snippetField setStringValue:[snippetList titleOfSelectedItem]?:@""];[self updateSnippetButtons];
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
    [self updateSnippetButtons];[Defaults setObject:[snippetList itemTitles] forKey:@"Snippets"];
}
-(void)snippets:(id)sender{
    Workspace *w=currentWorkspace();if(!w){[commands makeKeyAndOrderFront:nil];return;}
    [snippetTarget release];snippetTarget=[[w active]retain];
    if(!commands){
        commands=panel(@"Избранные команды",520,185);[commands setDelegate:(id)self];
        NSView *v=[commands contentView];
        snippetList=popup(v,18,140,484,[Defaults arrayForKey:@"Snippets"]?:[NSArray array]);
        [snippetList setTarget:self];[snippetList setAction:@selector(selectSnippet:)];
        snippetHint=label(v,20,138,480,@"Введите команду и нажмите «Добавить», чтобы сохранить её.",13,NO);
        snippetField=field(v,20,102,480,@"Команда или фрагмент текста");[snippetField setDelegate:(id)self];
        [commands setInitialFirstResponder:snippetField];
        label(v,20,66,485,@"Хранится на этом Mac. Не сохраняйте здесь пароли и токены.",12,NO);
        snippetAdd=button(v,self,12,17,125,@"Добавить",@selector(editSnippets:));[snippetAdd setTag:1];
        snippetDelete=button(v,self,135,17,115,@"Удалить",@selector(editSnippets:));[snippetDelete setTag:2];
        snippetInsert=button(v,self,305,17,200,@"Вставить в терминал",@selector(editSnippets:));
        [self selectSnippet:nil];
    }
    [self updateSnippetButtons];[commands makeKeyAndOrderFront:nil];
}
