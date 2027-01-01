// Hosts retain their original placements unless this room was surveyed for
// the larger shell. Material and service eligibility stay in Storm.
static void Furnish(Shape& house,const Person& p,bool fine,bool cooking){
    using Plan=Interiors::Layout;
    const bool roomy=p.project.spacious;
    const int trim=p.styleTrim%2?0xd46439:0x398993;
    auto at=[roomy](Interiors::Point2 now,double x,double y){
        return roomy?V(now.x,now.y,0):V(x,y,0);
    };
    if(roomy){
        // The bench is the front sill's inward seat. It adds no storage.
        const V front=at(Plan::bench,0,0);
        for(double x:{-16.,16.}) for(double y:{-36.,36.})
            house.Beam(front+V(x,y,0),front+V(x,y,38),6,Bark);
        house.Board(front+V(0,-45,39),front+V(0,45,39),22.5,4,0xba7843);
    }
    if(p.furniture[Screen]){
        const V screen=at(Plan::screen,0,113);
        const int n=roomy?7:14;
        for(int j=0;j<n;++j){
            double x=(j-(n-1)*.5)*(roomy?9.:12.);
            house.Beam(screen+V(x,0,0),screen+V(roomy?x:x-6,0,99.+j%3*8),roomy?5:10,0xa26838,5);
        }
    }
    if(p.furniture[Hearth]){
        const V fire=at(Plan::hearth,63,0);
        for(int j=0;j<9;j++) house.Crown(fire+V(25*cos(j*.698),25*sin(j*.698),roomy?10:18),{9,9,10},0x665c56);
        if(cooking){
            house.Beam(fire+V(0,0,15),fire+V(2,0,76),18,0xff6821,6,0);
            house.Beam(fire+V(-10,0,15),fire+V(-13,0,56),9,0xffc539,5,0);
        }
    }
    if(p.furniture[Mat]) for(int j=0;j<10;j++){
        const V row=at(Plan::mat,7,0)+V((j-4.5)*6,0,roomy?4:14);
        house.Beam(row+V(0,-21,0),row+V(0,21,0),4,j%3?0xddb66c:trim);
    }
    if(p.furniture[Post]){
        const V base=at(Plan::post,-86,107);
        house.Beam(base+V(0,0,-15),base+V(0,0,161),14,Bark);
        for(int j=0;j<5;j++) house.Crown(base+V(0,0,82.+j*18),V(roomy?18:19,roomy?18:19,11),j%2?trim:0xf3cb8c);
    }
    if(p.furniture[Pot]){
        const V base=at(Plan::pot,64,-112);
        if(fine) house.Beam(base+V(0,0,32),base+V(0,0,39),roomy?24:28,0xca6940,12);
        house.Beam(base,base+V(0,0,38),19,0xad5132,8,roomy?1.24:1.35);
        house.Crown(base+V(0,0,45),{22,23,17},0x538537);
        for(int j=-1;j<2;j++) house.Crown(base+V(1.+j*12,0,63.+j*5),{7,8,7},0xffbd3d);
    }
    if(p.furniture[Hanging]) for(int j=0;j<6;j++){
        const V strand=at(Plan::hanging,-89,49)+V(0,(j-2.5)*(roomy?8:12),0);
        house.Beam(strand+V(0,0,154),strand+V(0,0,215),roomy?3:8,j%3?trim:0xfce7af,4);
    }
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
    const bool roomy=OpenRoom.spacious(p);
    const auto plan=OpenRoom.layout();
    if(a.claimed()){
        const double xPost=roomy?plan.postX():99.;
        const double yPost=roomy?plan.postY():126.;
        const double jamb=roomy?plan.jamb:57.;
        const double end=roomy?xPost:100.;
        for(int x:{-1,1}) for(int y:{-1,1})
            inside.Beam({x*xPost,y*yPost,-15},{x*xPost,y*yPost,97},11,Bark);
        for(int side:{-1,1}) for(int j=0;j<3;j++){
            double z=4+j*16.;
            inside.Beam({-xPost,side*yPost,z},{xPost,side*yPost,z},9,0xc28347,8);
            inside.Beam({-end,side*jamb,z},{-end,side*yPost,z},9,0xb9713c,8);
            inside.Beam({end,side*4.,z},{end,side*yPost,z},9,0xc28347,8);
        }
    }
    // Use the physical plan even when rain temporarily prevents assignment.
    // The roll improves one of these places. It never grants another bed.
    const int beds=OpenRoom.places(s);
    for(int j=0;j<beds;++j){
        if(roomy){
            const auto bed=plan.bed(j);
            const auto box=bed.board();
            const V center(bed.center.x,bed.center.y,14);
            const V axis=bed.yaw?V(0,box.halfY,0):V(box.halfX,0,0);
            const double half=bed.yaw?box.halfX:box.halfY;
            inside.Board(center-axis,center+axis,half,6,0xe6b669);
            const V pillow(bed.pillow.x,bed.pillow.y,0);
            if(!j && p.furniture[Roll]){
                const V across=bed.yaw?V(half,0,0):V(0,half,0);
                inside.Beam(pillow-across+V(0,0,35),pillow+across+V(0,0,35),17,0xc28454);
            }else inside.Oval(pillow+V(0,0,29),bed.yaw?V(half,18,11):V(18,half,11),0x964732,12);
            continue;
        }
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

// Storm parks a sleeper at the entrance. Keep the assigned room until the
// return trip clears the steps, even if the cutaway closes or a tick rebases From.
bool AGrove::WalkToBed(const Storm& world,int i,V goal,double alpha,bool entering){
    auto& passage=Passages[i];
    auto room=passage.Room;
    if(!room){
        // The last outdoor stride can already be on the raised platform.
        int host=world.place(i);
        if(host<0) return false;
        room={host,world.people[host].project.extension.guest==i};
        if(!room.complete(world) || !room.spacious(world.people[host])) return false;
    }
    const auto& owner=world.people[room.Owner];
    const auto plan=room.layout();
    const V deck=Ground(room.center(world))+V(0,0,room.deck(owner));
    const FRotator frame(0,room.yaw(owner),0);
    const double front=-plan.outerDepth()*.5;
    const double edge=front-plan.landing;
    const double run=plan.stairRun(owner.project.design==Construction::Stilt);
    const V start=frame.UnrotateVector(From[i]-deck);
    if(!entering && start.X<=front &&
       (start.X<=edge-run || FMath::Abs(start.Y)>plan.doorWidth*.5)){
        passage={};
        if(world.people[i].task!=Sleep) return false;
    }

    if(passage.Room && alpha>0 && alpha<1 && !From[i].Equals(goal,.01)){
        const auto stop=plan.bed(passage.Slot).stop;
        const V end=frame.UnrotateVector(goal-deck);
        const V outer=entering?start:end,inner=entering?end:start;
        // Build in entrance order and sample backwards on exit. Only include
        // corners still between the current endpoints after a partial stride.
        V points[5]={outer};
        int n=1;
        const double landing=FMath::Max(front-plan.landing*.5,outer.X);
        if(outer.X<front && inner.X>landing) points[n++]=V(landing,0,0);
        if(outer.X<stop.x-.01 && inner.X>=stop.x-.01) points[n++]=V(stop.x,0,0);
        if(outer.X<=stop.x+.01 && inner.X>stop.x+.01) points[n++]=V(stop.x,stop.y,0);
        points[n++]=inner;
        double length=0;
        for(int j=1;j<n;++j) length+=V::Dist2D(points[j-1],points[j]);
        double remaining=length*(entering?alpha:1-alpha);
        for(int j=1;j<n;++j){
            double span=V::Dist2D(points[j-1],points[j]);
            if(span>.001 && remaining<=span){
                Last[i]=deck+frame.RotateVector(FMath::Lerp(points[j-1],points[j],remaining/span));
                break;
            }
            remaining-=span;
        }
    }
    const V local=frame.UnrotateVector(Last[i]-deck);
    if(local.X<=front && (passage.Room || local.X>=edge-run)){
        const double soil=Height(Last[i].Y*.01,-Last[i].X*.01);
        if(FMath::Abs(local.Y)<=plan.doorWidth*.5)
            Last[i].Z=FMath::Lerp(soil,deck.Z,FMath::Clamp(1.+(local.X-edge)/run,0.,1.));
        else if(passage.Room) Last[i].Z=soil;
    }
    return bool(passage.Room);
}
