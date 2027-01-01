// Included by ConstructionTest after its controlled clearing fixture.
static void roomSites(){
    auto camp=cleared();
    Point site{8,8};
    auto lot=camp.survey(0,false,&site);
    assert(lot.project.claimed() && camp.fits(0,site,lot.project));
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
