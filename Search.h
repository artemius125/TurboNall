// Locations are absolute grid cells, including scrollback. Invalidate on output or resize.
-(void)clearFind:(id)sender{
    [marks release];marks=nil;[matches release];matches=nil;
    [matchStatus release];matchStatus=nil;first=-1;manualChange=YES;
    [self setNeedsDisplay:YES];updateCaption(self);
}
-(void)collectMatches{
    marks=[NSMutableIndexSet new];matches=[NSMutableData new];matchIndex=-1;
    int saved=offset,count=(int)[history count];
    for(int line=rows-1;line>=-count;line--){
        NSAutoreleasePool *pool=[NSAutoreleasePool new];
        offset=MAX(0,-line);
        NSMutableString *s=[NSMutableString string];
        NSUInteger ends[cols];
        for(int col=0;col<cols;col++){
            VTermScreenCell a=[self cell:MAX(0,line) col:col];
            if(a.chars[0]!=UINT32_MAX)[s appendString:glyph(a)];
            ends[col]=[s length];
        }
        NSUInteger end=[s length];
        int b=cols-1;
        while(end){
            NSRange hit=[s rangeOfString:queryText options:NSCaseInsensitiveSearch|NSBackwardsSearch range:NSMakeRange(0,end)];
            if(hit.location==NSNotFound||!hit.length)break;
            while(b>0&&ends[b-1]>=NSMaxRange(hit))b--;
            int a=b;
            while(a>0&&ends[a-1]>hit.location)a--;
            NSRange cells=NSMakeRange((count+line)*cols+a,b-a+1);
            [marks addIndexesInRange:cells];[matches appendBytes:&cells length:sizeof(cells)];
            end=hit.location;
        }
        [pool drain];
    }
    offset=saved;
}
-(void)findNext:(id)sender{
    if(![queryText length]){[self showFind:nil];return;}
    if(!matches)[self collectMatches];
    NSInteger n=[matches length]/sizeof(NSRange);
    matchIndex=n?(matchIndex+1)%n:-1;
    [matchStatus release];
    if(n)matchStatus=[[NSString alloc]initWithFormat:@"  ·  %ld из %ld",(long)matchIndex+1,(long)n];
    else{
        NSString *q=queryText;
        if([q length]>24)q=[[q substringWithRange:[q rangeOfComposedCharacterSequencesForRange:NSMakeRange(0,23)]]stringByAppendingString:@"…"];
        matchStatus=[[NSString alloc]initWithFormat:@"  ·  Не найдено «%@»",q];
    }
    updateCaption(self);
    if(!n){NSBeep();return;}
    NSRange hit=((const NSRange*)[matches bytes])[matchIndex];
    int count=(int)[history count],line=(int)(hit.location/cols)-count;
    offset=MIN(count,MAX(0,rows/2-line));
    first=(int)hit.location-(count-offset)*cols;last=first+(int)hit.length-1;
    manualChange=YES;[self setNeedsDisplay:YES];
}
-(void)showFind:(id)sender{
    NSAlert *a=[[[NSAlert alloc]init]autorelease];
    [a setMessageText:@"Поиск по выводу"];[a setInformativeText:@"⌘G — предыдущее совпадение. Esc — убрать подсветку."];
    NSTextField *f=[[[NSTextField alloc]initWithFrame:NSMakeRect(0,0,320,23)]autorelease];
    [f setStringValue:queryText?:@""];[a setAccessoryView:f];
    [a addButtonWithTitle:@"Найти"];[a addButtonWithTitle:@"Отменить"];
    [a layout];[[a window]setInitialFirstResponder:f];[[a window]makeFirstResponder:f];[f selectText:nil];
    if([a runModal]==NSAlertFirstButtonReturn){
        [self clearFind:nil];[queryText release];queryText=[[f stringValue]copy];
        if([queryText length])[self findNext:nil];
    }
}
-(void)clearScrollback:(id)sender{clearHistory(self);[self clearFind:nil];}
