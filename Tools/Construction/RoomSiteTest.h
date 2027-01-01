// Included by ConstructionTest after its controlled clearing fixture.
static void roomSites(){
    auto camp=cleared();
    Point site{8,8};
    auto lot=camp.survey(0,false,&site);
    assert(lot.project.claimed() && camp.fits(0,site,lot.project));
    auto own=cleared();
    auto& owner=own.people[0];
    owner.pos=site;
    auto here=own.survey(0,false,&site);
    auto busy=own;
    busy.people[1].pos=here.project.local(site,-1.7,-2.1);
    assert(!busy.claim(0,here));
    assert(own.claim(0,here));
    for(int tick=0;tick<12 && owner.pos.distance(owner.project.entry(site))>.06;++tick)
        own.navigate(owner,owner.project.entry(site),.8);
    assert(owner.pos.distance(owner.project.entry(site))<=.06);
    owner.task=Build;
    owner.wood=6;
    for(int work:{0,90,145}){
        owner.work=work;
        auto anchor=own.constructionAnchor(0);
        assert(anchor.active && owner.pos.distance(anchor.contact)<=1.25);
    }
    auto bay=cleared();
    bay.trees.push_back({lot.project.local(site,2.035,.59),3,-1});
    bay.indexStand(int(bay.trees.size())-1);
    assert(!bay.fits(0,site,lot.project,true));
    // The drop centre misses the landing, but the end of the horizontal
    // timber projects through the walking surface at this orientation.
    auto logs=cleared();
    auto plot=lot.project;
    plot.orientation=0;
    assert(logs.fits(0,site,plot,true));
    logs.trees.push_back({plot.local(site,2.18,-1.04),1,-1});
    logs.indexStand(int(logs.trees.size())-1);
    auto intact=logs.snapshot();
    assert(!logs.fits(0,site,plot,true) && logs.snapshot()==intact);
    logs.historicalRooms=true;
    assert(logs.fits(0,site,plot,true));
    auto nearMiss=cleared();
    nearMiss.putTimber(plot.local(site,2.18,-1.43),1,Oak);
    assert(nearMiss.fits(0,site,plot,true));
    auto stack=cleared();
    // At orientation 3 the third piece is offset toward the landing
    // from the side opposite the delivery pile.
    plot.orientation=3;
    stack.putTimber(plot.local(site,2.18,-1.17),2,Oak);
    assert(stack.fits(0,site,plot,true));
    stack.trees.back().stock=3;
    assert(!stack.fits(0,site,plot,true));
    plot.orientation=1;
    auto rotated=cleared();
    assert(rotated.fits(0,site,plot,true));
    rotated.putTimber(plot.local(site,-2.16,0),1,Oak);
    assert(!rotated.fits(0,site,plot,true));
    auto steps=cleared();
    steps.putTimber(plot.local(site,4.2,0),1,Oak);
    plot.design=Construction::Lodge;
    assert(steps.landingClear(site,plot,true));
    plot.design=Construction::Stilt;
    assert(!steps.landingClear(site,plot,true));
    auto storage=cleared();
    storage.deposits[0].pos=site;
    assert(!storage.fits(0,site,lot.project));
    storage.deposits[0].units=0;
    assert(storage.fits(0,site,lot.project));
    storage.people[1].equipment.push_back({Storm::Gear::Pack,lot.project.entry(site)});
    assert(!storage.fits(0,site,lot.project));
    // The trunk clips the rear corner but misses the historical circular check.
    camp.trees[1].pos=lot.project.local(site,-1.95,2.50);
    auto before=camp.snapshot();
    assert(!camp.claim(0,lot) && camp.snapshot()==before);
    auto drop=cleared();
    drop.trees.push_back({lot.project.local(site,-1.75,.98),3,-1});
    drop.indexStand(int(drop.trees.size())-1);
    auto stock=drop.snapshot();
    assert(!drop.claim(0,lot) && drop.snapshot()==stock);
    auto blocked=cleared();
    blocked.trees[1].pos=lot.project.entry(site);
    auto reserved=blocked.snapshot();
    assert(!blocked.claim(0,lot) && blocked.snapshot()==reserved);
    auto old=camp;
    old.historicalRooms=true;
    assert(old.claim(0,lot) && !old.people[0].project.spacious);
    Storm restored;
    assert(restored.restore(old.snapshot(73)) && !restored.people[0].project.spacious);
    assert(!restored.historicalRooms);
    camp.trees[1].pos={36,40};
    assert(camp.claim(0,lot) && camp.people[0].project.spacious);
    auto current=camp.snapshot();
    assert(restored.restore(current) && restored.snapshot()==current);
    auto& project=camp.people[0].project;
    assert(project.spacious && !project.extension.spacious);
    for(int orientation=0;orientation<4;++orientation){
        project.orientation=orientation;
        Construction::Footprint wall{site,project,false};
        auto point=[&](double front,double side){return project.local(site,front,side);};
        assert(!wall.clears(point(2.1,1.9),point(1.4,2.6)));
        assert(wall.clears(point(2.4,1.9),point(1.7,2.6)));
        assert(!wall.contains(project.entry(site)) && !wall.contains(project.pile(site)));
        assert(wall.onLanding(project.entry(site)));
    }
    // A corrupted geometry flag cannot materialise an unreserved room.
    auto bad=cleared();
    bad.people[0].project.spacious=true;
    assert(!restored.restore(bad.snapshot()) && restored.snapshot()==current);
    sectionTape(cleared(),73);
}
