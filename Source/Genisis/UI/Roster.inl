#include "Soul.inl"
#include "SoulPage.inl"

bool AStormView::RosterPage(FKey& command){
    using namespace CampUI;
    using namespace Clearing;
    Sheet ui(*this,Canvas);
    auto frame=ui.workspace();
    auto& sim=Camp().Sim;
    auto& r=Roster;
    auto* pc=GetOwningPlayerController();
    bool picking=ModelMenu!=0;
    bool typing=r.typing();
    if(picking || r.numberRow>=0) ui.click=false;
    auto key=[&](FKey button){return !picking && !typing && pc->WasInputKeyJustPressed(button);};
    if(!r.editor && r.proseBox) r.proseBox->SetVisibility(EVisibility::Collapsed);
    if((!r.editor || !r.expanded) && r.settingsBox) r.settingsBox->SetVisibility(EVisibility::Collapsed);
    float rail=FMath::Max(177.f,frame.rail),left=frame.x+14,top=frame.body;
    float x=frame.x+rail+18,w=frame.w-rail-36,end=x+w;
    ui.panel(frame.x,top,rail,frame.foot-top+72);
    ui.panel(x-18,top,w+36,frame.foot-top);
    ui.panel(x-18,frame.foot,w+36,72);
    ui.text(left,top+23,rail-28,TEXT("Settlers  ")+number(sim.size()),Paper,Section,true);
    r.field(ui,left,top+43,rail-28,Control,0);
    FString filter=r.search?r.search->GetText().ToString():FString();
    TArray<int> matches;
    for(int i=0;i<sim.size();i++) if(filter.IsEmpty() || who(sim.people[i]).Contains(filter)) matches.Add(i);
    float first=top+80;
    int rows=FMath::Max(1,int((frame.foot+62-first)/39));
    if(r.index!=Selected){
        int match=matches.Find(Selected);
        if(match>=0) r.offset=FMath::Clamp(r.offset,FMath::Max(0,match-rows+1),match);
    }
    if(ui.over(frame.x,first,rail,ui.h-first)){
        if(key(EKeys::MouseScrollDown)) ++r.offset;
        if(key(EKeys::MouseScrollUp)) --r.offset;
    }
    if(key(EKeys::LeftBracket) || key(EKeys::RightBracket)){
        int next=(Selected+sim.size()+(key(EKeys::LeftBracket)?-1:1))%sim.size();
        if(!r.guard()){
            Selected=next;
            if(r.search) r.search->SetText(FText::GetEmpty());
            r.offset=FMath::Max(0,next-rows+1);
        }
        return true;
    }
    r.offset=FMath::Clamp(r.offset,0,FMath::Max(0,matches.Num()-rows));
    if(!matches.Num()) ui.text(left,first+18,rail-24,TEXT("No matches"),Muted,Body);
    for(int j=r.offset;j<FMath::Min(matches.Num(),rows+r.offset);j++){
        int id=matches[j];
        const auto& person=sim.people[id];
        float y=first+(j-r.offset)*39;
        if(ui.button(left,y,rail-28,36,TEXT(""),id==Selected,who(person)) && Selected!=id && !r.guard()) Selected=id;
        portrait(ui,left+4,y+4,28,person);
        ui.text(left+39,y+18,rail-74,str(person.fullName())+(person.locked?TEXT("  *"):TEXT("")),id==Selected?Ink:Paper,Body);
    }
    if(matches.Num()>rows) ui.box(frame.x+rail-7,first+39.f*r.offset*rows/matches.Num(),3,39.f*rows*rows/matches.Num(),Muted);
    auto& p=sim.people[Selected];
    if(r.index!=Selected || r.camp!=&sim) r.reload(sim,Selected);
    portrait(ui,x,top+15,68,p);
    ui.text(x+88,top+25,w-300,str(p.fullName()),Paper,18,true);
    ui.text(x+88,top+47,220,FString::Printf(TEXT("Settler %02d"),p.id),Muted,Body);
    if(!r.editor){
        if(ui.button(end-190,top+16,88,Control,p.locked?TEXT("Unlock"):TEXT("Lock"),p.locked,TEXT("Lock settler   ·   L"))) command=EKeys::L;
        if(!p.locked && ui.button(end-92,top+16,92,Control,TEXT("Reroll"),false,TEXT("Reroll settler   ·   V"))) command=EKeys::V;
    } else {
        ui.text(end-190,top+29,88,p.locked?TEXT("Locked"):TEXT("Unlocked"),Muted,Body,false,1);
        ui.text(end-92,top+29,92,TEXT("Reroll"),Muted,Body,false,1);
        if(ui.over(end-190,top+16,190,Control)) ui.hint=TEXT("Use Profile to lock or reroll a settler.");
    }
    const TCHAR* pages[]={TEXT("Profile"),TEXT("SOUL.md")};
    int tab=ui.tabs(x+88,top+53,180,pages,r.editor?1:0,r.slide,UIDelta);
    ui.box(x+268,top+90,w-268,1,Rule);
    if(tab!=int(r.editor) && !r.guard()) r.editor=tab==1;
    float y=top+104,bottom=frame.foot-18;
    if(r.editor){
        if(key(EKeys::Escape)){
            if(!r.guard()) r.editor=false;
            return true;
        }
        if(key(EKeys::Enter) || key(EKeys::D)){
            if(r.guard()) return true;
            r.release();
            return false;
        }
        r.document(ui,x,y,w,bottom);
        ui.tooltip();
        return true;
    }
    float col=(w-20)*.475f,right=x+col+20,span=end-right;
    float height=FMath::Clamp((bottom-y)*.68f,325.f,365.f),step=(height-131)/4;
    ui.panel(x,y,col,height);
    ui.panel(right,y,span,height);
    ui.heading(x+14,y+19,col-28,TEXT("Identity"));
    ui.heading(right+14,y+19,span-160,TEXT("Attributes"));
    ui.text(right+span-157,y+19,142,TEXT("Starting cap     ")+number(Identity::startingMax),Muted,Body,false,2);
    for(float a:{x,right}) ui.box(a+12,y+36,(a==x?col:span)-24,1,Rule);
    auto adjust=[&](int row,int direction){
        if(!p.locked){EditorRow=row;command=direction>0?EKeys::Period:EKeys::Comma;}
    };
    float label=FMath::Min(138.f,col*.35f);
    auto stepper=[&](float a,float cy,int row,FString value,const FString& title){
        if(!p.locked && ui.button(a,cy-12,24,24,TEXT("−"),false,TEXT("Decrease ")+title)) adjust(row,-1);
        float inner=row<3?col-label-64:45;
        ui.text(a+25,cy,inner,value,EditorRow==row?Mint:Paper,Body,true,1);
        if(!p.locked && ui.button(a+26+inner,cy-12,24,24,TEXT("+"),false,TEXT("Increase ")+title)) adjust(row,1);
    };
    const TCHAR* identity[]={TEXT("Name"),TEXT("Sex"),TEXT("Appearance"),TEXT("Decision model")};
    const TCHAR* looks[]={TEXT("Clay"),TEXT("Lake"),TEXT("Honey"),TEXT("Wine"),TEXT("Fern"),TEXT("Plum"),TEXT("Teal"),TEXT("Apricot")};
    for(int row=0;row<4;row++){
        float cy=y+40+step*(row+.5f);
        ui.text(x+14,cy,label-16,identity[row],EditorRow==row?Mint:Paper,Body);
        if(row<3) stepper(x+label,cy,row,row==0?str(p.name):row==1?FString(p.female?TEXT("Female"):TEXT("Male")):FString(looks[p.style]),identity[row]);
    }
    const TCHAR* fields[]={TEXT("Strength"),TEXT("Dexterity"),TEXT("Endurance"),TEXT("Skill"),TEXT("Sharing"),TEXT("Sociability"),TEXT("Forgiveness")};
    int values[]={p.strength,p.dexterity,p.stamina,p.skill,bond(p.giving),bond(p.social),bond(p.forgive)};
    if(r.numberRow>=0){
        int j=r.numberRow;
        const FKey digits[]={EKeys::Zero,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine};
        auto pressed=[&](FKey k){return pc->WasInputKeyJustPressed(k);};
        for(int i=0;i<10;i++) if(pressed(digits[i]) && r.digits.Len()<2) r.digits.AppendChar(TCHAR('0'+i));
        if(pressed(EKeys::BackSpace)) r.digits.LeftChopInline(1);
        if(pressed(EKeys::Escape) || pressed(EKeys::LeftMouseButton)) r.numberRow=-1;
        else if(pressed(EKeys::Enter) || pressed(EKeys::Tab)){
            r.numberRow=-1;
            if(!r.digits.IsEmpty()){
                r.target=FMath::Min(FCString::Atoi(*r.digits),j<4?Identity::startingMax:99);
                if(r.target!=values[j]) adjust(j+3,r.target-values[j]);
            }
        }
    }
    float split=y+40+(height-84)*4/7;
    ui.box(right+12,split,span-24,1,Rule);
    ui.heading(right+14,split+18,span-28,TEXT("Personality"));
    if(!pc->IsInputKeyDown(EKeys::LeftMouseButton)) r.drag=-1;
    for(int j=0;j<7;j++){
        float cy=y+40+(j+.5f)*(height-84)/7+(j>=4?36:0);
        ui.text(right+14,cy,104,fields[j],EditorRow==j+3?Mint:Paper,Body);
        float start=right+118,length=span-242;
        double fraction=double(values[j])/(j<4?Identity::startingMax:99);
        ui.meter(start,cy-2,length,fraction,Mint);
        if(!p.locked && ui.hit(start-4,cy-12,length+8,24)) r.drag=j;
        if(!p.locked && r.drag==j && ui.mx>=0){
            int limit=j<4?Identity::startingMax:99;
            int desired=FMath::Clamp(FMath::RoundToInt(limit*(ui.mx-start)/length),0,limit);
            if(desired!=values[j]){
                adjust(j+3,desired-values[j]);
                r.target=desired;
            }
        }
        ui.box(start+length*fraction-4,cy-4,8,8,Mint,4);
        if(!p.locked && ui.hit(end-83,cy-12,45,24)){
            r.numberRow=j;
            r.digits.Empty();
        }
        if(r.numberRow==j) ui.box(end-83,cy-12,45,24,Hovered,Corner);
        stepper(end-108,cy,j+3,r.numberRow==j?r.digits+TEXT("|"):number(values[j]),fields[j]);
    }
    float line=y+40+4*step;
    ui.box(x+12,line,col-24,1,Rule);
    ui.heading(x+14,line+17,col-28,TEXT("Home preferences"));
    const TCHAR* parts[]={TEXT("Colour"),TEXT("Roof"),TEXT("Wall"),TEXT("Floor"),TEXT("Trim")};
    const TCHAR* palette[][3]={{TEXT("Quiet"),TEXT("Neutral"),TEXT("Bright")},{TEXT("Honey"),TEXT("Clay"),TEXT("Ochre")},
        {TEXT("Oak"),TEXT("Walnut"),TEXT("Oak II")},{TEXT("Pine"),TEXT("Cedar"),TEXT("Cedar II")},{TEXT("Teal"),TEXT("Rust"),TEXT("Teal II")}};
    int colors[][3]={{0x68675e,0x948f7c,0xecba44},{0xdb9d4c,0xa8623d,0x937943},{0xb28050,0x996244,0xb28050},
        {0xb68251,0x9d6943,0x9d6943},{0x398993,0xd46439,0x398993}};
    int variants[]={p.colour<-.33?0:p.colour>.33?2:1,p.styleRoof,p.styleWall,p.styleFloor,p.styleTrim};
    for(int k=0;k<5;k++){
        float width=(col-20)/5,a=x+10+k*width,cy=line+41;
        int n=FMath::Clamp(variants[k],0,2);
        if(ui.over(a,line+26,width,58)){
            ui.hint=FString(TEXT("Change "))+parts[k]+TEXT("   ·   Right-click to decrease");
            if(ui.click || key(EKeys::RightMouseButton)) adjust(k+10,ui.click?1:-1);
        }
        int rgb=colors[k][n];
        auto tint=FLinearColor::FromSRGBColor(FColor(rgb>>16,(rgb>>8)&255,rgb&255));
        ui.box(a+width/2-18,cy-10,36,19,tint,3);
        if(k) for(int z=0;z<3;z++) ui.line(a+width/2-13+10*z,cy+8,a+width/2-7+10*z,cy-9,tint*.55f,1);
        ui.text(a,cy+20,width,parts[k],EditorRow==k+10?Mint:Paper,Secondary,false,1);
        ui.text(a,cy+34,width,k?FString(palette[k][n]):number(bond((p.colour+1)*.5)),Muted,Secondary,false,1);
    }
    float preview=y+height+14;
    ui.panel(x,preview,w,bottom-preview);
    ui.heading(x+14,preview+18,180,TEXT("SOUL.md"));
    if(ui.button(end-86,preview+6,74,Control,TEXT("Edit"))){
        r.reload(sim,Selected);
        r.editor=true;
    }
    ui.box(x+12,preview+36,w-24,1,Rule);
    int lineCount=FMath::Min(r.excerpt.Num(),int((bottom-preview-41)/17));
    for(int i=0;i<lineCount;i++){
        float cy=preview+48+i*17;
        ui.text(x+10,cy,22,number(i+1),Muted,Secondary,false,2);
        ui.text(x+46,cy,w-64,r.excerpt[i],r.excerpt[i].StartsWith(TEXT("#"))?Mint:Paper,Body);
    }
    ui.text(x,frame.foot+35,w-238,r.error.IsEmpty()?Camp().Message:r.error,Gold,Body);
    if(ui.button(end-213,frame.foot+20,196,32,TEXT("Back to world"))){r.release();VillageTab=0;return true;}
    ModelField(x+label,y+40+step*3.5f-13,col-label-13,3);
    ui.tooltip();
    if(command==EKeys::Period || command==EKeys::Comma || command==EKeys::V ||
       key(EKeys::Period) || key(EKeys::Comma) || key(EKeys::V)) r.index=-1;
    return picking || (typing && r.target<0) || r.editor || r.numberRow>=0;
}
