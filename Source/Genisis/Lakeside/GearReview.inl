#if WITH_EDITOR
if(FParse::Param(args,TEXT("GearReview"))){
    using namespace Clearing;
    using Gear=Life::Gear;
    using Inventory::Good;
    owner.Rate=0;
    if(!owner.Minds.ForcedOffline || !FParse::Param(args,TEXT("NoSound"))){
        UE_LOG(LogTemp,Error,TEXT("GearReview FAIL needs OfflineLock and NoSound"));
        quit();
        return;
    }
    if(f==1){
        s=Storm(97,false,3);
        VillageFiles::definitions(s);
        s.settle();
        s.turns=s.hold=0; // Skip the opening meeting so the worker can act.
        for(int i=0;i<s.size();++i) s.tickStart[i]=s.people[i].pos={-2,2};
        s.people[0].stone=1;
        s.people[1].pack=s.people[1].basket=false;
        s.people[1].equipment={{Gear::Basket,s.people[1].pos},{Gear::Pack,s.people[1].pos}};
        s.facing[1]=0;
        if(FParse::Param(args,TEXT("StrapWoman"))) s.people[1].female=true;
    }

    if(Grove) Grove->Isolate(1);
    Focus=s.people[1].pos;
    Tilt=17;
    Angle=58;
    Zoom=114;
    if(f<120 || !Grove) return;
    const TCHAR* labels[]={TEXT("Pockets"),TEXT("BasketEmpty"),TEXT("BasketFull"),TEXT("Pack"),
        TEXT("Excess"),TEXT("Reload"),TEXT("Unequipped"),TEXT("SetDown"),TEXT("Inspector")};
    const int stage=(f-120)/14;
    const int phase=(f-120)%14;
    if(FParse::Param(args,TEXT("StrapViews")) && stage>=int(UE_ARRAY_COUNT(labels))){
        const int view=stage-int(UE_ARRAY_COUNT(labels));
        if(view<12){
            static const TCHAR* views[]={TEXT("Front"),TEXT("Side"),TEXT("Back"),TEXT("Stride"),
                                        TEXT("WinterFront"),TEXT("WinterReach")};
            auto& p=s.people[1];
            const bool pack=view>=6;
            const int sample=view%6;
            if(phase==0){
                p.basket=!pack;
                p.pack=pack;
                p.outfit=sample>=4?Outfit::Winter:
                    FParse::Param(args,TEXT("GeneratedGear")) && sample==3?Outfit::Unclothed:Outfit::Summer;
                p.stone=10;
                if(view==0 && FParse::Param(args,TEXT("GeneratedGear"))){
                    // Generated bodies do not share the skeletal isolation path.
                    for(int other:{0,2}) s.tickStart[other]=s.people[other].pos={10.,12.};
                    s.fireside=false;
                    Recreate();
                    return;
                }
            }
            HiddenUI=true;
            Inspect=false;
            Selected=-1;
            Angle=Grove->ReviewHeading(1)+(sample==1?90.:sample==2?0.:sample==3?138.:sample==5?64.:180.);
            Tilt=sample==2?21:8;
            Zoom=135;
            if(sample==3 || sample==5)
                Grove->CarrierClip(sample==3?TEXT("Walk"):TEXT("Reach"),phase/13.);
            else Grove->CarrierClip(NAME_None,0.);
            if(phase==11 || ((sample==3 || sample==5) && (phase==4 || phase==7))){
                const auto label=FString::Printf(TEXT("%s%s%02d"),pack?TEXT("Pack"):TEXT("Basket"),views[sample],phase);
                if(!Grove->ReviewCarrier(p)){
                    UE_LOG(LogTemp,Error,TEXT("GearReview FAIL fit %s"),*label);
                    quit();
                    return;
                }
                shot(label);
            }
            return;
        }
    }
    if(stage>=int(UE_ARRAY_COUNT(labels))){
        UE_LOG(LogTemp,Display,TEXT("GearReview PASS tier=%d calls=%d"),Fidelity,owner.Minds.Calls);
        quit();
        return;
    }
    HiddenUI=stage!=8;
    if(!HiddenUI){
        Selected=1;
        Inspect=true;
        Inspected=Subject::Resident;
        InspectorSlide=BodySlide=1;
        Page=2;
    }
    auto choose=[&](Storm::Choice decision){
        const auto choices=s.menu(1);
        if(std::find(choices.begin(),choices.end(),decision)==choices.end()){
            UE_LOG(LogTemp,Error,TEXT("GearReview missing choice boundary=%d talking=%d count=%d"),s.boundary(1),s.talking(),int(choices.size()));
            return false;
        }
        return s.commit(1,decision,s.options(1));
    };
    bool ok=true;
    if(phase==0){
        auto& p=s.people[1];
        if(stage==1) ok=!s.canEquipGear(2,Gear::Pockets) && choose({"equip-basket"});
        if(stage==2){
            p.stone=15;
            // Keep the inspection scene paused. Compare the same trip in three copies.
            auto trip=[&](Gear gear){
                Storm copy=s;
                copy.fireside=false;
                auto& walker=copy.people[1];
                walker.pos={};
                walker.stone=10;
                walker.tired=0;
                if(walker.gear()!=gear && !copy.equipGear(2,gear)) ok=false;
                copy.legacyExposure(walker,true);
                copy.travel(walker,{10,0},1.);
                UE_LOG(LogTemp,Display,TEXT("GearReview trip=%d units=%d metres=%.3f fatigue=%.6f risk=%.4f"),
                    int(gear),walker.stone,walker.pos.x,walker.tired,walker.risk(0,0,false));
                return walker;
            };
            const auto plain=trip(Gear::Pockets);
            const auto woven=trip(Gear::Basket);
            const auto sewn=trip(Gear::Pack);
            ok=ok && plain.pos.x>0 && plain.pos.x<.75*woven.pos.x && woven.pos.x==sewn.pos.x &&
                plain.tired<woven.tired && woven.tired<sewn.tired && plain.risk(0,0,false)>woven.risk(0,0,false);
            ok=ok && p.volume()==9. && s.offerStock(1,{2},Good::Stone,1) && s.reserveStock(2,1) &&
               !s.collectStock(2,1) && !s.collectStock(3,1,true);
            Storm refusal=s;
            ok=ok && refusal.commit(1,{"refuse-stock",1},refusal.options(1)) &&
                refusal.people[1].stone==15 && refusal.ownedStock(1,Good::Stone)==1;
        }
        if(stage==3) ok=choose({"equip-pack"}) && p.stone==15 && p.gearCount(Gear::Basket)==1;
        if(stage==4) ok=choose({"equip-basket"}) && choose({"accept-overload",1}) &&
            p.stone==16 && p.overloaded() && !s.ownedStock(1,Good::Stone);
        if(stage==5){
            Storm saved=s;
            Storm restored;
            ok=VillageFiles::save(saved)==TEXT("Camp saved") &&
               VillageFiles::load(restored,false,UTF8_TO_TCHAR(saved.profileId.c_str()))==TEXT("Camp restored") &&
               restored.snapshot()==saved.snapshot();
            if(ok) s=restored;
        }
        if(stage==6) ok=choose({"unequip"}) && p.stone==16 && p.overloaded() &&
            p.gearCount(Gear::Basket)==1 && p.gearCount(Gear::Pack)==1;
        if(stage==7) ok=choose({"drop",int(Good::Stone)}) && p.stone==15 &&
            s.placedStock(2,Good::Stone)==1 && choose({"equip-basket"}) && !p.overloaded();
        if(stage==8) ok=choose({"pickup-overload",int(Good::Stone)}) && p.stone==16 && p.overloaded();
    }
    if(phase==11){
        const auto& shown=s.people[1];
        ok=Grove->ReviewCarrier(shown);
        UE_LOG(LogTemp,Display,TEXT("GearReview %s litres=%.2f/%.0f fatigue=%.3f mass=%.2f risk=%.3f render=%d"),
            labels[stage],shown.volume(),shown.capacityLitres(),shown.tired,shown.mass(),shown.risk(0,0,false),ok);
        shot(labels[stage]);
    }
    if(!ok){
        UE_LOG(LogTemp,Error,TEXT("GearReview FAIL %s frame=%d"),labels[stage],f);
        quit();
    }
    return;
}
#endif
