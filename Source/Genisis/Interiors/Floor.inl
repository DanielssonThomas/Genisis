static void Furnish(Shape& house,const Person& p,bool fine,bool cooking){
    int trim=p.styleTrim%2?0xd46439:0x398993;
    if(p.furniture[Screen]) for(int j=0;j<14;j++)
        house.Beam({-78.+j*12,113,0},{-84.+j*12,113,99.+j%3*8},10,0xa26838,5);
    if(p.furniture[Hearth]){
        for(int j=0;j<9;j++) house.Crown({63+25*cos(j*.698),25*sin(j*.698),18},{9,9,10},0x665c56);
        if(cooking){
            house.Beam({63,0,15},{65,0,76},18,0xff6821,6,0);
            house.Beam({53,0,15},{50,0,56},9,0xffc539,5,0);
        }
    }
    if(p.furniture[Mat]) for(int j=0;j<10;j++)
        house.Beam({-20.+j*6,-21,14},{-20.+j*6,21,14},4,j%3?0xddb66c:trim);
    if(p.furniture[Post]){
        house.Beam({-86,107,-15},{-86,107,161},14,Bark);
        for(int j=0;j<5;j++) house.Crown({-86,107,82.+j*18},{19,19,11},j%2?trim:0xf3cb8c);
    }
    if(p.furniture[Pot]){
        if(fine) house.Beam({64,-112,32},{64,-112,39},28,0xca6940,12);
        house.Beam({64,-112,0},{64,-112,38},19,0xad5132,8,1.35);
        house.Crown({64,-112,45},{22,23,17},0x538537);
        for(int j=-1;j<2;j++) house.Crown({65.+j*12,-112,63.+j*5},{7,8,7},0xffbd3d);
    }
    if(p.furniture[Hanging]) for(int j=0;j<6;j++)
        house.Beam({-89,19.+j*12,154},{-89,19.+j*12,215},8,j%3?trim:0xfce7af,4);
}

// A single registered, non-ticking batch serves the current cutaway. Closed
// lots keep their structural boards, delivery piles and selectable exterior rack.
void AGrove::Interior(const Storm& s,bool refresh){
    if(!OpenRoom && !PreviousRoom) return;
    bool cooking=false;
    if(OpenRoom && !OpenRoom.Bay){
        const auto& cook=s.people[OpenRoom.Owner];
        cooking=cook.job.type==80 && !cook.cookingOutside() && s.installed(cook,Hearth) && s.atFitting(cook);
    }
    if(OpenRoom==PreviousRoom && !refresh && cooking==HearthActive) return;
    HearthActive=cooking;
    const FName label(TEXT("RoomInterior"));
    if(auto* old=Batches.FindRef(label)){
        Batches.Remove(label);
        old->DestroyComponent();
    }
    if(!OpenRoom){
        if(RoomFill) RoomFill->DestroyComponent();
        RoomFill=nullptr;
        return;
    }

    int i=OpenRoom.Owner;
    const auto& p=s.people[i];
    const auto& a=p.project;
    Shape inside;
    const double height=OpenRoom.deck(p);
    const double yaw=OpenRoom.yaw(p);
    const V floor=Ground(OpenRoom.center(s))+V(0,0,height);
    if(!RoomFill){
        RoomFill=NewObject<UPointLightComponent>(this);
        RoomFill->SetupAttachment(GetRootComponent());
        RoomFill->ComponentTags.Add(label);
        RoomFill->SetComponentTickEnabled(false);
        RoomFill->SetCastShadows(false);
        RoomFill->SetAttenuationRadius(345);
        RoomFill->SetIntensity(3400);
        RoomFill->SetLightColor(FLinearColor(1.f,.82f,.62f));
        RoomFill->RegisterComponent();
    }
    RoomFill->SetRelativeLocation(floor+V(-22,-17,204));
    // Keep floorboards in the modular shell. Classic homes have one combined
    // mesh, so show the completed deck and posts in place of that shell.
    if(!a.claimed()){
        for(int j=0;j<13;j++){
            double x=j*16-96;
            inside.Board({x,-153,4},{x,153,4},8.1,4,p.styleFloor?0x9d6943:0xb68251);
        }
        for(int x:{-1,1}) for(int y:{-1,1})
            inside.Beam({x*100.,y*145.,-height-19},{x*100.,y*145.,85},11,Bark);
    }
    // The ridge beam and gables share the frame asset. Replace its high
    // members with the low perimeter so the diagonal view clears both beds.
    if(a.claimed()){
        for(int x:{-1,1}) for(int y:{-1,1})
            inside.Beam({x*99.,y*126.,-15},{x*99.,y*126.,97},11,Bark);
        for(int side:{-1,1}) for(int j=0;j<3;j++){
            double z=4+j*16.;
            inside.Beam({-99,side*126.,z},{99,side*126.,z},9,0xc28347,8);
            inside.Beam({-100,side*57.,z},{-100,side*126.,z},9,0xb9713c,8);
            inside.Beam({100,side*4.,z},{100,side*126.,z},9,0xc28347,8);
        }
    }
    // Use the physical plan even when rain temporarily prevents assignment.
    // The roll improves one of these places. It never grants another bed.
    const int beds=OpenRoom.places(s);
    for(int j=0;j<beds;++j){
        double y=OpenRoom.bedSide(s,j);
        double width=FMath::Min(39.,105./beds);
        inside.Board({-94,y,14},{40,y,14},width,6,0xe6b669);
        if(!j && p.furniture[Roll]) inside.Beam({-78,y-width,35},{-78,y+width,35},17,0xc28454);
        else inside.Oval({-71,y,29},{18,width,11},0x964732,12);
    }
    if(!OpenRoom.Bay) Furnish(inside,p,Detail>=2,cooking);
    auto* batch=inside.Bake(this,0,Surface());
    batch->ComponentTags.Add(label);
    batch->SetComponentTickEnabled(false);
    batch->AddInstance(At(floor,yaw));
    Batches.Add(label,batch);
}
