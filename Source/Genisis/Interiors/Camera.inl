void AStormView::ChooseRoom(FHomeRoom room){
    EnteredRoom=EnteredRoom==room?FHomeRoom{}:room;
    Following=false;
    ManualCamera=true;
}

void AStormView::RoomCamera(const Storm& world,double dt,FVector& aim,FRotator& view,double& distance){
    FHomeRoom requested=EnteredRoom;
    if(InConversation && !ManualCamera) requested=FHomeRoom::dialogue(world);
    else if(Following && Inspect && Inspected==Subject::Resident){
        // The navigation marker stays outside throughout the operation.
        // Follow the operator through the revealed jamb from either side.
        const int doorway=world.threshold(Selected);
        requested=doorway>=0?FHomeRoom{doorway,false}:FHomeRoom::containing(world,Selected);
    }
    if(!requested.complete(world)) requested={};
    // Keep the address while leaving. A change of rooms finishes closing the
    // old one before aiming at another lot, including interrupted moves.
    if(!CameraRoom) CameraRoom=requested;
    if(!CameraRoom) return;
    if(!CameraRoom.complete(world)){
        CameraRoom=EnteredRoom={};
        RoomProgress=0;
        Grove->Reveal({});
        return;
    }
    const bool arriving=requested==CameraRoom;
    const double step=FMath::Min(dt,.05)/.9;
    RoomProgress=FMath::Clamp(RoomProgress+(arriving?step:-step),0.,1.);
    const double amount=FMath::SmoothStep(0.,1.,RoomProgress);
    auto& host=world.people[CameraRoom.Owner];
    FVector floor=Grove->Ground(CameraRoom.center(world));
    if(!CameraRoom.Bay && world.hasEntrance(host)){
        const auto landing=Grove->Ground(host.project.entry(host.site));
        floor=FMath::Lerp(floor,landing,.4);
    }
    const double height=CameraRoom.deck(host)+40.;
    aim=FMath::Lerp(aim,floor+FVector(0,0,height),amount);
    view.Pitch=FMath::Lerp(view.Pitch,-56.,amount);
    distance=FMath::Lerp(distance,1380.,amount);
    Grove->Reveal(amount>.48?CameraRoom:FHomeRoom{});
    if(RoomProgress==0) CameraRoom={};
}
