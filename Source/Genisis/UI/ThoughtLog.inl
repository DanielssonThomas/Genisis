// History is pinned to an entry while browsing, so new thoughts do not shift the page.
auto& history=s.reflections[Selected];
auto findEntry=[&](int from,int step){
    for(int n=from;n>=0 && n<int(history.size());n+=step)
        if(!OpinionsOnly || history[n].delta) return n;
    return -1;
};
if(ui.button(x+10,listTop,110,28,TEXT("All thoughts"),!OpinionsOnly)){
    OpinionsOnly=false;HistoryTop=OpenThought=-1;
}
if(ui.button(x+124,listTop,174,28,TEXT("Opinion changes"),OpinionsOnly)){
    OpinionsOnly=true;HistoryTop=OpenThought=-1;
}
int newest=findEntry(int(history.size())-1,-1);
if(HistoryTop>newest) HistoryTop=OpenThought=-1;
int topIndex=HistoryTop<0?newest:HistoryTop;
float top=listTop+38;
if(newest<0) ui.text(x+20,top+18,276,OpinionsOnly?TEXT("No changes recorded yet."):TEXT("No thoughts recorded yet."),Muted,11);
int older=-1;
for(int n=topIndex;n>=0;n=findEntry(n-1,-1)){
    auto& entry=history[n];
    auto color=entry.delta<0?Gold:entry.delta>0?Mint:Muted;
    FString title=FString::Printf(TEXT("Day %d   %s   /   "),entry.at/720+1,*stamp(entry.at))+str(entry.action);
    bool expanded=OpenThought==n && n==topIndex;
    auto lines=ui.wrap(256,str(entry.thought),11);
    int bodyEnd=lines.Num();
    if(entry.delta) lines.Append(ui.wrap(256,FString::Printf(TEXT("Trust %+d   /   %s"),entry.delta,*str(s.people[entry.other].name)),11));
    lines.Append(ui.wrap(256,str(entry.cause),11));
    int capacity=FMath::Max(1,int((footer-top-76-(entry.line?26:0))/18));
    int pages=FMath::Max(1,FMath::DivideAndRoundUp(lines.Num(),capacity));
    int page=expanded?FMath::Clamp(ThoughtPage,0,pages-1):0;
    int first=page*capacity,last=FMath::Min(lines.Num(),first+capacity);
    float span=expanded?40+18*(last-first)+(pages>1?30:0)+(entry.line?26:0):49;
    if(top+span>footer-6 && n!=topIndex){older=n;break;}
    ui.box(x+10,top,288,span,Field,Corner);
    if(entry.delta) ui.box(x+10,top+8,3,span-16,color,1);
    ui.text(x+30,top+15,258,(expanded?TEXT("-  "):TEXT("+  "))+title,Muted,10,true);
    if(ui.hit(x+10,top,288,expanded?29:span)){
        OpenThought=expanded?-1:n;ThoughtPage=0;
        if(!expanded) HistoryTop=n;
    }
    if(!expanded){
        if(lines.Num()) ui.text(x+32,top+34,256,lines[0],Paper,11);
        top+=span+8;continue;
    }
    float rowY=top+37;
    for(int k=first;k<last;k++){
        ui.text(x+32,rowY,256,lines[k],k<bodyEnd?Paper:color,11);rowY+=18;
    }
    if(pages>1){
        if(page && ui.button(x+30,rowY-6,80,23,TEXT("Previous"))) ThoughtPage=page-1;
        ui.text(x+112,rowY+5,80,number(page+1)+TEXT(" / ")+number(pages),Muted,10,false,1);
        if(page+1<pages && ui.button(x+194,rowY-6,92,23,TEXT("Continue"))) ThoughtPage=page+1;
        rowY+=30;
    }
    if(entry.line){
        auto& quote=s.transcript[entry.line-1];
        FString label=TEXT("#")+number(entry.line)+TEXT("   ")+str(quote.words);
        if(ui.button(x+30,rowY-7,256,23,label,false,str(quote.words))){
            Chronicle=true;ChatTab=quote.other<0?1:2;ChatOffset=ChatPage=0;
            for(int r=entry.line;r<int(s.transcript.size());r++)
                if((s.transcript[r].other<0)==(ChatTab==1)) ++ChatOffset;
        }
    }
    top+=span+8;
}
ui.box(x+10,footer-5,288,1,Rule);
if(older>=0 && ui.button(x+10,footer+6,91,30,TEXT("Older"))) HistoryTop=older;
if(topIndex>=0 && topIndex<newest){
    if(ui.button(x+112,footer+6,91,30,TEXT("Newer"))) HistoryTop=findEntry(topIndex+1,1);
    if(ui.button(x+208,footer+6,90,30,TEXT("Latest"))) HistoryTop=OpenThought=-1;
} else ui.text(x+116,footer+21,180,number(int(history.size()))+TEXT(" entries"),Muted,10,false,2);
if(!HelpOpen) ui.tooltip();
