#pragma once

// Survey stakes must leave the approved clear floor inside the structure.
template<class Project>
static void checkMainStakes(const Project& lot){
    if constexpr(requires {lot.stake(false);}) {
        auto stakes=lot.stake(false);
        assert(stakes.x>=1.5 && stakes.y>=2.);
    }else{
        assert(lot.stakeForward>=1.5 && lot.stakeSide>=2.);
    }
}
static void checkRoomLayout(){
    auto world=cleared();
    Point center{8,8};
    auto survey=world.survey(0,false,&center);
    assert(survey.project.claimed());
    checkMainStakes(survey.project);
}
