// The World sheet supplies layout, focus, pause and keyboard handling.
using History=Storm::History;
const auto& h=s.history;
auto duration=[](int seconds){
    return FString::Printf(TEXT("%dd %02dm %02ds"),seconds/720,seconds%720/60,seconds%60);
};
int stone=h.stoneSeconds(s.time),bronze=h.bronzeSeconds(s.time);
float splitAge=x+width*.5f;
ui.text(x,top+70,width*.5f,TEXT("Stone Age    ")+duration(stone),Paper,Section,true);
ui.text(splitAge,top+70,width*.5f,h.bronzeAt<0?FString(TEXT("Bronze Age    Awaiting evidence")):
    TEXT("Bronze Age    ")+duration(bronze),h.bronzeAt<0?Muted:Gold,Section,true);
float stoneWidth=h.bronzeAt<0?width:width*float(stone)/FMath::Max(1,s.time);
ui.box(x,top+91,stoneWidth,7,Mint,2);
if(stoneWidth<width) ui.box(x+stoneWidth,top+91,width-stoneWidth,7,Gold,2);
ui.text(x,top+120,width,TEXT("Fresh smelts  ")+number(int(h.batches.size()))+TEXT(" / 2      /      Bronze axe work  ")+
    (h.bronze.at<0?TEXT("Pending"):TEXT("Complete"))+TEXT("      /      Stable days  ")+number(s.coverage.streak)+TEXT(" / 4"),Paper,Body,true);
if(h.bronzeAt<0){
    ui.text(x,top+145,width,TEXT("Each day needs 90% coverage, no repeat misses and a clean spring."),Muted,Body);
}else{
    auto state=[&](int capability){return h.suspended(capability)?TEXT("Suspended"):TEXT("Available");};
    ui.text(x,top+145,width,FString::Printf(TEXT("Supplies   %s       /       Smelting   %s       /       Axes   %s"),
        state(History::Supplies),state(History::Smelting),state(History::Axes)),Paper,Body);
}

struct Entry {int at; FString label; int worker; FLinearColor tint;};
TArray<Entry> rows;
rows.Add(Entry{0,TEXT("Stone Age begins"),-1,Mint});
for(auto& d:h.discoveries){
    FString skill=d.technique==TechniqueCount?FString(TEXT("Bronzeworking")):str(recipes[d.technique].name);
    rows.Add(Entry{d.at,TEXT("Discovered   /   ")+skill,d.worker,Paper});
}
for(int index=0;index<int(h.batches.size());++index){
    auto& batch=h.batches[index];
    rows.Add(Entry{batch.at,TEXT("Smelt ")+number(index+1)+TEXT("   /   9 copper + 1 tin + 1 stick   to   10 bronze"),batch.worker,Paper});
}
auto jobRow=[&](const History::Work& work,const TCHAR* tool){
    if(work.at<0) return;
    FString result;
    switch(work.job){
        case History::Logs: result=TEXT("logs cut");break;
        case History::Sticks: result=TEXT("sticks cut");break;
        case History::Reeds: result=TEXT("reeds cut");break;
        case History::Brace: result=TEXT("repair stage completed");break;
        case History::Block: result=TEXT("block dressed");break;
        default: result=work.job>=100?TEXT("timber shaped for ")+str(s.kit[work.job-100].id):
            str(Construction::sequence[work.job].name)+TEXT(" completed");
    }
    if(work.result>1) result=number(work.result)+TEXT(" ")+result;
    rows.Add(Entry{work.at,FString(tool)+TEXT("   /   ")+result,work.worker,Mint});
};
jobRow(h.stone,TEXT("First stone axe job"));
jobRow(h.bronze,TEXT("First bronze axe job"));
if(h.bronzeAt>=0) rows.Add(Entry{h.bronzeAt,TEXT("Bronze Age begins   /   Four stable days confirmed"),-1,Gold});
const TCHAR* labels[]={TEXT("Stable supplies"),TEXT("Smelting"),TEXT("Bronze axes")};
for(auto& setback:h.setbacks){
    FString name=labels[setback.capability];
    rows.Add(Entry{setback.lostAt,name+TEXT(" suspended"),-1,Gold});
    if(setback.restoredAt>=0) rows.Add(Entry{setback.restoredAt,name+TEXT(" restored"),-1,Mint});
}
rows.StableSort([](const Entry& a,const Entry& b){return a.at>b.at;});
const int visible=FMath::Max(1,int((bottom-top-204)/32));
if(key(EKeys::Up) || key(EKeys::MouseScrollUp)) --HistoryOffset;
if(key(EKeys::Down) || key(EKeys::MouseScrollDown)) ++HistoryOffset;
if(key(EKeys::PageUp)) HistoryOffset-=visible;
if(key(EKeys::PageDown)) HistoryOffset+=visible;
HistoryOffset=FMath::Clamp(HistoryOffset,0,FMath::Max(0,rows.Num()-visible));
ui.box(x,top+165,width,1,Rule);
ui.text(x,top+184,135,TEXT("Time since start"),Muted,Body,true);
ui.text(x+144,top+184,width-345,TEXT("Camp milestones"),Muted,Body,true);
ui.text(right-200,top+184,200,TEXT("Scroll   ·   ")+number(HistoryOffset+1)+TEXT("–")+
    number(FMath::Min(rows.Num(),HistoryOffset+visible))+TEXT(" of ")+number(rows.Num()),Muted,Secondary,false,2);
for(int n=0;n<visible && HistoryOffset+n<rows.Num();++n){
    const auto& row=rows[HistoryOffset+n];
    float y=top+216+n*32;
    ui.line(x+114,y-16,x+114,y+16,Rule,2);
    ui.box(x+110,y-4,8,8,row.tint,4);
    ui.text(x,y,108,duration(row.at),Muted,Body);
    ui.text(x+144,y,width-332,row.label,row.tint,Body,true);
    if(row.worker>=0) ui.text(right-180,y,180,who(s.people[row.worker]),Paper,Body,false,2);
}
