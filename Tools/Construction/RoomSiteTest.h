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
}
