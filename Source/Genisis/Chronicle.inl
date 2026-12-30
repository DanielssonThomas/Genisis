void AStormView::Timeline(float w,float h){
    using namespace CampUI;
    auto& s=Camp().Sim;
    Sheet ui(*this,Canvas);
    ui.click&=Chronicle && !HelpOpen;
    float x=18-316*(1-ease(LogSlide)),y=80;
    const TCHAR* sections[]={TEXT("Events"),TEXT("Meetings"),TEXT("Group chats")};
    for(int k=0;k<3;k++) if(ui.hit(x+7+98*k,y+31,98,29)){
        ChatTab=k;ChatOffset=ChatPage=0;
    }
    auto header=[&](float height){
        LogHeight=height;
        ui.panel(x,y,308,height);
        ui.text(x+13,y+17,102,TEXT("Chronicle"),Paper,Section,true);
        if(ui.close(x+274,y+2)) Chronicle=false;
        ui.box(x+7,y+59,294,1,Rule);
        for(int k=0;k<3;k++){
            float tx=x+7+98*k;
            if(ui.over(tx,y+31,98,28)) ui.box(tx,y+31,98,28,Hovered,Corner);
            if(ChatTab==k) ui.box(tx,y+58,98,2,Mint);
            ui.text(tx,y+45,98,sections[k],ChatTab==k?Mint:Paper,Body,ChatTab==k,1);
        }
    };
    if(!ChatTab) header(440);
    auto meetingStatus=[&](){
        if(ChatTab!=1) return;
        auto& board=s.council(s.meetingCamp);
        FString status=board.leader>=0?str(board.government)+TEXT(" / ")+str(s.people[board.leader].name):TEXT("No leader");
        if(s.turns && s.listener<0) status=TEXT("Delegate work ")+number(s.turn-s.extraReplies)+TEXT("/")+number(s.campSize(s.meetingCamp));
        ui.text(x+116,y+17,154,status,Mint,Secondary,true,2);
    };
    if(ChatTab){

        std::vector<int> messages;
        for(int n=0;n<int(s.transcript.size());n++)
            if((s.transcript[n].other<0)==(ChatTab==1)) messages.push_back(n);
        int count=int(messages.size());
        ChatOffset=FMath::Clamp(ChatOffset,0,FMath::Max(count-1,0));
        int end=count-ChatOffset,begin=end,totalHeight=0;
        auto outcome=[](const Storm::Line& item,FLinearColor& ink)->FString{
            const auto& verb=item.choice;
            ink=Mint;
            if(verb=="accept-order") return TEXT("Accepted task");
            if(verb=="follow") return TEXT("Agreed to follow");
            if(verb=="refuse" || verb=="decline" || verb=="unable"){
                ink=FLinearColor(1.f,.26f,.23f);
                return verb=="unable"?TEXT("Unable to help"):TEXT("Declined");
            }
            if(verb=="hesitate"){ink=Gold;return TEXT("Hesitated");}
            if(verb.starts_with("Accept / ")) return TEXT("Accepted task: ")+str(verb.substr(9));
            if(verb.starts_with("Counter / ")){ink=Gold;return TEXT("Suggested instead: ")+str(verb.substr(10));}
            if(item.other<0) for(int k=1;k<=4;k++)
                if(verb==Storm::duty(k)) return TEXT("Chose job: ")+str(verb);
            return {};
        };
        auto displayed=[&](const Storm::Line& item){
            auto message=str(item.words);
            if(item.other<0 && s.workPlan[item.actor]){

                if(item.replyTo && message.IsEmpty()) message=TEXT("No spoken reply");
                if(item.proposal) message+=TEXT("   /   Proposes ")+str(Storm::duty(item.proposal));
                if(item.ballot) message+=TEXT("   /   ")+str(s.endorsement(item.ballot));
            }
            return message;
        };
        constexpr int linesPerMessage=20;
        auto heightFor=[&](const Storm::Line& item,int page){
            FLinearColor ink;
            int lines=ui.wrap(244,displayed(item),Body).Num();
            int shown=FMath::Clamp(lines-page*linesPerMessage,0,linesPerMessage);
            return 29+(item.replyTo?18:0)+(outcome(item,ink).IsEmpty()?0:17)+16*shown+(lines>linesPerMessage?32:0);
        };
        if(!end) ChatPage=0;
        while(begin>0){
            auto& item=s.transcript[messages[begin-1]];
            if(begin==end) ChatPage=FMath::Clamp(ChatPage,0,FMath::Max(0,(ui.wrap(244,displayed(item),Body).Num()-1)/linesPerMessage));
            int span=heightFor(item,begin==end?ChatPage:0);
            if(totalHeight+span>410 && begin<end) break;
            totalHeight+=span;--begin;
        }
        int perChatPage=end-begin;
        bool paging=begin>0 || ChatOffset>0;
        header(70+FMath::Max(42,totalHeight)+(paging?38:0));
        meetingStatus();
        float top=y+64;
        for(int n=begin;n<end;n++){
            int id=messages[n];
            auto& line=s.transcript[id];
            int page=n==end-1?ChatPage:0;
            int span=heightFor(line,page);
            ui.box(x+9,top,290,1,Rule);
            auto color=line.tone<0?Gold:Mint;
            FLinearColor statusInk;
            auto status=outcome(line,statusInk);
            portrait(ui,x+11,top+7,31,s.people[line.actor]);
            auto label=str(s.people[line.actor].name)+TEXT("   #")+number(id+1);
            ui.text(x+50,top+13,128,label,Paper,Body,true);
            if(status.IsEmpty()) ui.text(x+180,top+13,70,str(line.choice),Muted,Secondary,true,2);
            ui.text(x+253,top+13,43,stamp(line.at),Muted,Secondary,false,2);
            float baseline=top+29;
            if(!status.IsEmpty()){
                ui.text(x+50,baseline,244,status,statusInk,10,true);
                baseline+=17;
            }
            if(line.replyTo){
                auto& parent=s.transcript[line.replyTo-1];
                auto reply=TEXT("Reply to ")+str(s.people[parent.actor].name)+TEXT(" #")+number(line.replyTo)+TEXT("   ")+str(parent.words);
                ui.line(x+50,baseline-8,x+50,baseline+7,color);
                ui.text(x+56,baseline,238,reply,Muted,10);
                if(ui.hit(x+48,baseline-9,246,19)){
                    auto pos=std::find(messages.begin(),messages.end(),line.replyTo-1);
                    if(pos!=messages.end()){ChatOffset=count-1-int(pos-messages.begin());ChatPage=0;}
                }
            }
            if(line.replyTo) baseline+=18;
            auto lines=ui.wrap(244,displayed(line),Body);
            int first=page*linesPerMessage;
            int last=FMath::Min(lines.Num(),first+linesPerMessage);
            for(int i=first;i<last;i++)
                ui.text(x+50,baseline+16*(i-first),244,lines[i],Paper,Body);
            if(lines.Num()>linesPerMessage){
                float controls=top+span-30;
                if(page && ui.button(x+50,controls,78,Control,TEXT("Previous"))) ChatPage=page-1;
                ui.text(x+130,controls+13,76,number(page+1)+TEXT(" / ")+number(FMath::DivideAndRoundUp(lines.Num(),linesPerMessage)),Muted,Body,false,1);
                if(last<lines.Num() && ui.button(x+210,controls,84,Control,TEXT("Continue"))){
                    ChatOffset=count-1-n;
                    ChatPage=page+1;
                }
            }
            top+=span;
        }
        if(!count) ui.text(x+12,y+84,284,TEXT("No conversations yet"),Muted,Body);
        if(paging){
            if(ui.button(x+10,top+5,93,Control,TEXT("Older")) && begin>0){ChatOffset+=perChatPage;ChatPage=0;}
            if(ui.button(x+107,top+5,93,Control,TEXT("Newer"))){ChatOffset=FMath::Max(0,ChatOffset-1);ChatPage=0;}
            if(ui.button(x+204,top+5,93,Control,TEXT("Latest"),!ChatOffset)) ChatOffset=ChatPage=0;
        }
        if(!HelpOpen) ui.tooltip();
        return;
    }
    DayOffset=FMath::Clamp(DayOffset,0,FMath::Min(9,s.time/720));
    if(ui.button(x+130,y+4,26,26,TEXT("<"),false,TEXT("Previous day"))){
        DayOffset=FMath::Min(FMath::Min(9,s.time/720),DayOffset+1);Offset=0;
    }
    if(ui.button(x+244,y+4,26,26,TEXT(">"),false,TEXT("Next day"))){
        DayOffset=FMath::Max(0,DayOffset-1);Offset=0;
    }
    int day=s.time/720-DayOffset,limit=720*(day+1);
    ui.text(x+158,y+17,84,TEXT("Day ")+number(day+1),Mint,12,true,1);
    auto open=[&](auto& a){return a.started<limit && (!a.outcome || a.finished>=limit);};
    const TCHAR* topics[]={TEXT("Beds"),TEXT("Distress"),TEXT("Moves"),TEXT("Cooperation"),
        TEXT("Refusals"),TEXT("Discoveries"),TEXT("Open promises"),TEXT("Choices")};
    int counts[8]{};
    auto& summary=s.digest[day%10];
    if(summary.day==day) for(int i=0;i<8;i++) if(i!=Storm::Promises) counts[i]=summary.counts[i];
    for(auto& a:s.agreements) counts[Storm::Promises]+=open(a);
    for(int k=0;k<8;k++){
        float tx=x+10+k%2*146,ty=y+66+k/2*28;
        if(ui.hit(tx,ty,142,26)){Filter=k;Offset=0;}
        ui.box(tx,ty,142,26,k==Filter?Mint:ui.over(tx,ty,142,26)?Hovered:Field,7);
        ui.text(tx+6,ty+13,101,topics[k],k==Filter?Ink:Paper,10,true);
        ui.text(tx+108,ty+13,30,number(counts[k]),k==Filter?Ink:Mint,10,true,2);
    }
    if(ui.button(x+10,y+180,90,26,TEXT("All days"),Filter<0)) {Filter=-1;Offset=DayOffset=0;}
    if(ui.button(x+104,y+180,194,26,who(s.people[Selected]),Filter==8)){Filter=8;Offset=0;}
    ui.heading(x+12,y+222,284,Filter<0?TEXT("RECENT EVENTS"):Filter==8?TEXT("PERSONAL HISTORY"):FString(topics[Filter]).ToUpper());
    constexpr int perPage=6;
    int total=0;
    auto entry=[&](int t,int actor,int other,const FString& label,Clearing::Point location,bool promise=false){
        int i=total++-Offset;
        if(i<0||i>=perPage) return;
        float top=y+236+i*27;
        if(ui.over(x+10,top,288,26)){
            ui.box(x+10,top,288,26,Hovered,6);
            ui.hint=ui.mx<x+61?TEXT("Go to location"):label;
        }
        ui.text(x+12,top+13,46,stamp(t),Muted,10,true);
        ui.text(x+62,top+13,22,FString::Printf(TEXT("%02d"),actor+1),Mint,11,true);
        if(other>=0) ui.text(x+85,top+13,22,FString::Printf(TEXT("%02d"),other+1),Gold,11,true);
        ui.text(x+110,top+13,186,label,Paper,11);
        if(ui.hit(x+10,top,288,26)){
            Following=false;
            if(ui.mx<x+61) Focus=location;
            else{
                Selected=ui.mx>=x+85 && ui.mx<x+107 && other>=0?other:actor;
                if(other>=0) Partner=Selected==actor?other:actor;
                Focus=s.people[Selected].pos;Page=promise?3:0;Inspect=true;InspectorMore=false;
            }
        }
    };
    if(Filter==Storm::Promises){
        for(auto it=s.agreements.rbegin();it!=s.agreements.rend();++it) if(open(*it))
            entry(it->started,it->from,it->to,FString(agreement(it->kind))+TEXT("  #")+number(it->id),s.people[it->from].pos,true);
    } else for(auto it=s.events.rbegin();it!=s.events.rend();++it){
        if(Filter>=0 && Filter<8 && (it->topic!=Filter || it->at/720!=day)) continue;
        if(Filter==8 && it->actor!=Selected && it->other!=Selected) continue;
        if(total<Offset || total>=Offset+perPage){++total;continue;}
        entry(it->at,it->actor,it->other,str(it->text)+(it->count>1?TEXT("  x")+number(it->count):FString()),it->location);
    }
    if(!total) ui.text(x+12,y+250,284,TEXT("No retained events for this filter."),Muted,11);
    int last=FMath::Max(0,(total-1)/perPage*perPage);
    Offset=FMath::Clamp(Offset,0,last);
    ui.box(x+10,y+400,288,1,Rule);
    ui.text(x+12,y+418,110,FString::Printf(TEXT("%d / %d"),1+Offset/perPage,1+last/perPage),Muted,11);
    if(ui.button(x+130,y+405,81,26,TEXT("Newer"))) Offset=FMath::Max(0,Offset-perPage);
    if(ui.button(x+215,y+405,81,26,TEXT("Older"))) Offset=FMath::Min(last,Offset+perPage);
    if(!HelpOpen) ui.tooltip();
}
