// Search cell contents without sending keystrokes to the running shell.
-(void)findNext:(id)sender{
    if(![queryText length]){[self showFind:nil];return;}
    int saved=offset,total=(int)[history count]+rows;
    int start=queryRow>=0&&queryRow<total?queryRow-1:total-1;
    for(int k=0;k<total;k++){
        NSAutoreleasePool *pool=[NSAutoreleasePool new];
        int idx=(start-k+total)%total;
        int line=idx-(int)[history count];
        offset=MAX(0,-line);
        int row=MAX(0,line);
        NSMutableString *s=[NSMutableString string];
        NSUInteger ends[cols];
        for(int col=0;col<cols;col++){
            VTermScreenCell a=[self cell:row col:col];
            if(a.chars[0]!=UINT32_MAX)[s appendString:glyph(a)];
            ends[col]=[s length];
        }
        NSRange hit=[s rangeOfString:queryText options:NSCaseInsensitiveSearch];
        if(hit.location!=NSNotFound){
            queryRow=idx;
            offset=MIN((int)[history count],MAX(0,rows/2-line));
            row=line+offset;
            int a=0,b=0;
            while(a<cols-1&&ends[a]<=hit.location)a++;
            while(b<cols-1&&ends[b]<NSMaxRange(hit))b++;
            first=row*cols+a;last=row*cols+b;
            manualChange=YES;[self setNeedsDisplay:YES];
            [pool drain];return;
        }
        [pool drain];
    }
    offset=saved;NSBeep();
}
-(void)showFind:(id)sender{
    NSAlert *a=[[[NSAlert alloc]init]autorelease];
    [a setMessageText:@"Поиск по выводу"];[a setInformativeText:@"⌘G — предыдущее совпадение в истории"];
    NSTextField *f=[[[NSTextField alloc]initWithFrame:NSMakeRect(0,0,320,23)]autorelease];
    [f setStringValue:queryText?:@""];[a setAccessoryView:f];
    [a addButtonWithTitle:@"Найти"];[a addButtonWithTitle:@"Отменить"];
    [a layout];[[a window]setInitialFirstResponder:f];[[a window]makeFirstResponder:f];[f selectText:nil];
    if([a runModal]==NSAlertFirstButtonReturn&&[[f stringValue]length]){
        [queryText release];queryText=[[f stringValue]copy];queryRow=-1;[self findNext:nil];
    }
}
-(void)clearScrollback:(id)sender{
    clearHistory(self);queryRow=-1;first=-1;manualChange=YES;[self setNeedsDisplay:YES];
}
