#include "SettlerPalette.h"
void AStormView::Timeline(float w,float h){
    using namespace CampUI;
    auto& s=Camp().Sim;
    Sheet ui(*this,Canvas);
    ui.click&=Chronicle && !HelpOpen;
    float x=18-404*(1-ease(LogSlide)),y=96;
    ui.panel(x,y,378,570);
    ui.text(x+19,y+31,184,TEXT("Chronicle"),Paper,17,true);
    if(ui.close(x+334,y+16)) Chronicle=false;
    const TCHAR* sections[]={TEXT("Events"),TEXT("Meetings"),TEXT("Group chats")};
    for(int k=0;k<3;k++) if(ui.button(x+16+116*k,y+56,113,31,sections[k],ChatTab==k)){
        ChatTab=k;ChatOffset=0;
    }
    if(ChatTab==1){
        FString status=s.leader>=0?str(s.government)+TEXT(" / ")+str(s.people[s.leader].name):TEXT("No leader");
        if(s.turns && s.listener<0) status=TEXT("Delegate work ")+number(s.turn-s.extraReplies)+TEXT("/")+number(s.size());
        ui.text(x+155,y+31,175,status,Mint,11,true,2);
    }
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
        auto heightFor=[&](const Storm::Line& item){
            FLinearColor ink;
            return (item.replyTo?52:34)+(outcome(item,ink).IsEmpty()?0:17)+18*ui.wrap(329,displayed(item)).Num();
        };
        while(begin>0){
            int span=heightFor(s.transcript[messages[begin-1]]);
            if(totalHeight+span>420 && begin<end) break;
            totalHeight+=span;--begin;
        }
        int perChatPage=end-begin;
        float top=y+96;
        for(int n=begin;n<end;n++){
            int id=messages[n];
            auto& line=s.transcript[id];
            int span=heightFor(line);
            ui.box(x+13,top,352,span-4,Field,11);
            auto color=line.tone<0?Gold:Mint;
            FLinearColor statusInk;
            auto status=outcome(line,statusInk);
            int style=s.people[line.actor].style;
            auto tint=[](int rgb){return FLinearColor::FromSRGBColor(FColor(rgb>>16,(rgb>>8)&255,rgb&255));};
            ui.box(x+20,top+17,20,8,tint(SettlerPalette::cloth[style]),4);
            ui.box(x+23,top+6,14,14,tint(SettlerPalette::skin[style%4]),6);
            ui.box(x+22,top+4,16,7,tint(SettlerPalette::hair[(style*3+style/4)%4]),3);
            for(int offset:{26,32}) ui.box(x+offset,top+12,2,2,Ink);
            auto label=str(s.people[line.actor].name)+TEXT("   #")+number(id+1);
            ui.text(x+46,top+14,171,label,Paper,11,true);
            if(status.IsEmpty()) ui.text(x+218,top+14,136,str(line.choice),Muted,10,true,2);
            float baseline=top+33;
            if(!status.IsEmpty()){
                ui.text(x+46,baseline,308,status,statusInk,10,true);
                baseline+=17;
            }
            if(line.replyTo){
                auto& parent=s.transcript[line.replyTo-1];
                auto reply=TEXT("Reply to ")+str(s.people[parent.actor].name)+TEXT(" #")+number(line.replyTo)+TEXT("   ")+str(parent.words);
                ui.line(x+25,baseline-8,x+25,baseline+7,color);
                ui.text(x+31,baseline,321,reply,Muted,10);
                if(ui.hit(x+24,baseline-9,330,19)){
                    auto pos=std::find(messages.begin(),messages.end(),line.replyTo-1);
                    if(pos!=messages.end()) ChatOffset=count-1-int(pos-messages.begin());
                }
            }
            ui.paragraph(x+24,baseline+(line.replyTo?18:0),329,displayed(line),Paper,11);
            top+=span;
        }
        if(!count) ui.text(x+20,y+130,338,TEXT("No conversations yet"),Muted);
        if(ui.button(x+16,y+522,108,32,TEXT("Older")) && begin>0) ChatOffset+=perChatPage;
        if(ui.button(x+134,y+522,108,32,TEXT("Newer"))) ChatOffset=FMath::Max(0,ChatOffset-1);
        if(ui.button(x+253,y+522,108,32,TEXT("Latest"),!ChatOffset)) ChatOffset=0;
        return;
    }
    DayOffset=FMath::Clamp(DayOffset,0,FMath::Min(9,s.time/720));
    if(ui.button(x+181,y+16,31,31,TEXT("<"),false,TEXT("Previous day"))){
        DayOffset=FMath::Min(FMath::Min(9,s.time/720),DayOffset+1);Offset=0;
    }
    if(ui.button(x+293,y+16,31,31,TEXT(">"),false,TEXT("Next day"))){
        DayOffset=FMath::Max(0,DayOffset-1);Offset=0;
    }
    int day=s.time/720-DayOffset,limit=720*(day+1);
    ui.text(x+214,y+31,77,TEXT("Day ")+number(day+1),Mint,12,true,1);
    auto open=[&](auto& a){return a.started<limit && (!a.outcome || a.finished>=limit);};
    const TCHAR* topics[]={TEXT("Beds"),TEXT("Distress"),TEXT("Moves"),TEXT("Cooperation"),
        TEXT("Refusals"),TEXT("Discoveries"),TEXT("Open promises"),TEXT("Choices")};
    int counts[8]{};
    auto& summary=s.digest[day%10];
    if(summary.day==day) for(int i=0;i<8;i++) if(i!=Storm::Promises) counts[i]=summary.counts[i];
    for(auto& a:s.agreements) counts[Storm::Promises]+=open(a);
    for(int k=0;k<8;k++){
        float tx=x+16+k%2*176,ty=y+90+k/2*32;
        if(ui.hit(tx,ty,170,30)){Filter=k;Offset=0;}
        ui.box(tx,ty,170,30,k==Filter?Mint:ui.over(tx,ty,170,30)?Hovered:Field,7);
        ui.text(tx+10,ty+16,116,topics[k],k==Filter?Ink:Paper,10,true);
        ui.text(tx+127,ty+16,34,number(counts[k]),k==Filter?Ink:Mint,10,true,2);
    }
    if(ui.button(x+16,y+221,104,32,TEXT("All days"),Filter<0)) {Filter=-1;Offset=DayOffset=0;}
    if(ui.button(x+126,y+221,236,32,who(s.people[Selected]),Filter==8)){Filter=8;Offset=0;}
    ui.heading(x+20,y+278,338,Filter<0?TEXT("RECENT EVENTS"):Filter==8?TEXT("PERSONAL HISTORY"):FString(topics[Filter]).ToUpper());
    constexpr int perPage=6;
    int total=0;
    auto entry=[&](int t,int actor,int other,const FString& label,Clearing::Point location,bool promise=false){
        int i=total++-Offset;
        if(i<0||i>=perPage) return;
        float top=y+294+i*36;
        if(ui.over(x+12,top,354,35)){
            ui.box(x+12,top,354,35,Hovered,6);
            ui.hint=ui.mx<x+73?TEXT("Go to location"):label;
        }
        ui.text(x+20,top+17,48,stamp(t),Muted,10,true);
        ui.text(x+76,top+17,32,FString::Printf(TEXT("%02d"),actor+1),Mint,11,true);
        if(other>=0) ui.text(x+103,top+17,32,FString::Printf(TEXT("%02d"),other+1),Gold,11,true);
        ui.text(x+137,top+17,219,label,Paper,11);
        if(ui.hit(x+12,top,354,35)){
            Following=false;
            if(ui.mx<x+73) Focus=location;
            else{
                Selected=ui.mx>=x+100 && ui.mx<x+135 && other>=0?other:actor;
                if(other>=0) Partner=Selected==actor?other:actor;
                Focus=s.people[Selected].pos;Page=promise?3:0;Inspect=true;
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
    if(!total) ui.text(x+18,y+330,342,TEXT("No retained events for this filter."),Muted,11);
    int last=FMath::Max(0,(total-1)/perPage*perPage);
    Offset=FMath::Clamp(Offset,0,last);
    ui.box(x+16,y+514,346,1,Rule);
    ui.text(x+20,y+542,154,FString::Printf(TEXT("%d / %d"),1+Offset/perPage,1+last/perPage),Muted,11);
    if(ui.button(x+182,y+526,87,32,TEXT("Newer"))) Offset=FMath::Max(0,Offset-perPage);
    if(ui.button(x+275,y+526,87,32,TEXT("Older"))) Offset=FMath::Min(last,Offset+perPage);
    ui.tooltip();
}
