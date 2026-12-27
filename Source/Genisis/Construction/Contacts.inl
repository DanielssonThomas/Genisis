// Frozen controls for grip, contact and loss of permission to strike.
// Only ConstructionTour and Lifecycle.cpp are observations of decisions.
if(FParse::Param(args,TEXT("ConstructionContacts"))){
    using namespace Clearing;
    using namespace Construction;
    int resident[2]={-1,-1};
    for(int k=0;k<s.size();++k) resident[int(s.people[k].female)]=k;
    if(resident[0]<0 || resident[1]<0){
        UE_LOG(LogTemp,Error,TEXT("Both body scales required"));
        quit();return;
    }
    const int frame=FMath::Max(0,f-80),section=frame/112,beat=frame%112;
    if(section>=8){quit();return;}
    const int i=resident[section%2];
    if(f==1){
        s.explored.set();s.beasts.clear();s.turns=s.hold=0;
        s.time=330;s.start=680;s.end=800;
    }
    if(f>=80 && !(frame%30)) ++s.time;
    if(Grove) Grove->Isolate(i);
    auto& p=s.people[i];
    if(f==1 || (f>=80 && !beat)){
        auto& previous=s.people[resident[(section+1)%2]];
        previous.task=Think;previous.work=previous.wood=0;previous.project={};
        previous.pos={-1.,-1.};
        p.project={};p.project.design=section/2;p.project.orientation=section%4;
        p.site={5.5,6.8};p.wood=6;p.work=115;
        p.pos=p.project.entry(p.site);p.tired=.14;
        p.task=Build;p.tool=true;
        ++s.stockRevision;
        UE_LOG(LogTemp,Display,TEXT("Contact control section=%d resident=%d female=%d design=%d"),
            section,i,int(p.female),p.project.design);
    }
    if(f>=80){
        if(beat==47){p.task=Think;p.tool=false;}
        if(beat==57){p.task=Build;p.tool=true;p.work=144;}
        if(beat==77){p.work=115;p.tool=false;}
        if(beat==92){p.task=Deliver;p.wood=5;p.load=1;p.pos=p.project.pile(p.site);}
        if(beat==103){p.task=Think;p.load=0;p.wood=6;}
    }
    Focus=p.project.local(p.site,1.58,p.project.design==Bough?.95:.33);
    if(beat>=92) Focus=p.pos;
    Angle=90.*p.project.orientation+(beat<32?-64.:-24.);
    Tilt=19;Zoom=60;
    if(f>=80 && (beat==16 || beat==34 || beat==51 || beat==68 || beat==88 || beat==101 || beat==110))
        shot(FString::Printf(TEXT("Contact%d-%03d"),section,beat));
    return;
}
