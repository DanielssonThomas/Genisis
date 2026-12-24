// Standalone architectural checks. See Evidence/Architecture.md for the baseline.
#include "../Source/Genisis/Storm.h"
#include <iostream>
using namespace Clearing;

static bool offered(const Storm& world,int actor,const Storm::Choice& choice){
    auto menu=world.menu(actor);
    return std::find(menu.begin(),menu.end(),choice)!=menu.end();
}

static bool exposure(){
    Storm s(731,false,1);
    s.stormNow();
    s.controlled[0]=true;
    auto& p=s.people[0];
    auto start=p;
    int declines=0;
    for(int t=0;t<120;t++){
        if(s.boundary(0) && s.commit(0,{"decline",0},s.options(0))) ++declines;
        s.step();
    }
    std::cout<<"declines="<<declines<<" wet="<<p.wet<<" thirstDelta="<<p.thirst-start.thirst
             <<" hungerDelta="<<p.hunger-start.hunger<<" tiredDelta="<<p.tired-start.tired<<"\n";
    return declines>0 && s.rain() && !s.covered(0) && p.wet>0 && p.thirst>start.thirst &&
           p.hunger>start.hunger && p.tired>start.tired;
}

static bool reeds(bool demo){
    Storm s(731,demo,8);
    s.controlled.fill(true);
    auto& p=s.people[0];
    s.observe(p);
    Storm::Choice action{"reeds",3};
    if(!offered(s,0,action)) return demo;
    Point start=p.pos;
    if(!s.commit(0,action,s.options(0))) return false;
    for(int t=0;t<60;t++) s.step();
    std::cout<<"demo="<<demo<<" distance="<<p.pos.distance(start)<<" fibre="<<p.fibre
             <<" studying="<<(p.task==Study)<<"\n";
    return p.fibre>0 && p.task!=Study;
}

static bool lessonOffer(int fibre){
    Storm s(731,false,2);
    s.controlled.fill(true);
    s.people[0].skills.set(Rope);
    auto& student=s.people[1];
    student.social=1;
    student.fibre=fibre;
    for(auto& p:s.people) s.observe(p);
    Storm::Choice teach{"teach-Cordage",2},accept{"accept",1};
    if(!offered(s,0,teach)) return !fibre;
    if(!s.commit(0,teach,s.options(0))) return false;
    if(!offered(s,1,accept)) return !fibre && offered(s,1,{"decline",1});
    auto before=s.options(1);
    bool ok=s.commit(1,accept,before);
    std::cout<<"fibre="<<fibre<<" acceptListed=1 committed="<<ok
             <<" sameOptions="<<(before==s.options(1))<<"\n";
    return ok && fibre && student.job.type==Lesson;
}

static bool remoteLease(){
    Storm s(731,false,2);
    // Isolate one stand. Only the second person can see the new reservation.
    for(auto& tree:s.trees) tree.pos={90,90};
    s.trees[0].pos={0,0};
    s.rebuild();
    auto& p=s.people[0];
    s.observe(p);
    p.pos={31,0};
    s.observe(p);
    s.observe(s.people[1]);
    Storm::Choice action{"gather",0};
    if(p.discovered.empty() || !offered(s,1,action)) return false;
    auto before=s.options(0);
    if(!s.commit(1,action,s.options(1))) return false;
    bool same=before==s.options(0);
    bool duplicate=s.commit(0,action,before);
    std::cout<<"sameOptions="<<same<<" duplicateReservation="<<duplicate<<"\n";
    return same && !duplicate && s.trees[0].owner==1;
}

static bool restoreGuard(){
    Storm live(97,false,8),invalid(731,false,1);
    invalid.people[0].task=Gather; // no stand reserved
    auto before=live.snapshot();
    bool accepted=live.restore(invalid.snapshot());
    std::cout<<"invalidGatherRestored="<<accepted<<"\n";
    return !accepted && before==live.snapshot();
}

struct Observation {
    double thirst,hunger,wet;
    bool outside,working;
};
struct Totals {
    int skipped=0,conflicts=0;
};
static Totals matrix(){
    int skipped=0,wetWorlds=0,failed=0,conflicts=0,conflictWorlds=0;
    for(int seed:{731,97,882}) for(int count:{1,8,30}) for(auto region:{Forest,Ridge,Marsh}){
        Storm s(seed,false,count,region);
        bool missed=false,conflict=false;
        for(int tick=1;tick<=7200;tick++){
            std::array<Observation,30> prior;
            for(int i=0;i<count;i++){
                auto& p=s.people[i];
                prior[i]={p.thirst,p.hunger,p.wet,!s.covered(i),p.job.type>=0 || p.task==Study};
            }
            s.step();
            for(int i=0;i<count;i++){
                auto& p=s.people[i];
                auto& b=prior[i];
                if(b.working && b.outside && !s.covered(i) && s.rain() && b.wet<1 &&
                   b.wet==p.wet && b.thirst==p.thirst && b.hunger==p.hunger){
                    if(!skipped) std::cout<<"First missed rain seed="<<seed<<" n="<<count<<" biome="
                        <<region<<" t="<<tick<<" actor="<<i+1<<" wet="<<p.wet<<"\n";
                    ++skipped;
                    missed=true;
                }
            }
            for(auto& a:s.agreements){
                if(a.kind!=Lesson || a.finished!=tick || a.outcome!=-1) continue;
                ++failed;
                for(auto it=s.events.rbegin();it!=s.events.rend() && it->at==tick;++it){
                    if(it->text!="fulfilled #"+std::to_string(a.id)) continue;
                    if(!conflicts) std::cout<<"First lesson conflict seed="<<seed<<" n="<<count
                        <<" biome="<<region<<" t="<<tick<<" agreement="<<a.id<<"\n";
                    ++conflicts;
                    conflict=true;
                    break;
                }
            }
        }
        wetWorlds+=missed;
        conflictWorlds+=conflict;
    }
    std::cout<<"missedRain="<<skipped<<" worlds="<<wetWorlds<<" failedLessons="<<failed
             <<" reportedFulfilled="<<conflicts<<" worlds="<<conflictWorlds<<"\n";
    return {skipped,conflicts};
}

static bool bothPartners(){
    for(int teacher:{0,1}) for(int urgent:{0,1}){
        Storm s(731,false,2);
        auto& a=s.people[teacher];
        auto& b=s.people[1-teacher];
        a.skills.set(Rope);
        b.social=1;
        b.fibre=1;
        if(!s.beginLesson(teacher,1-teacher,Rope)) return false;
        int promise=a.obligation;
        a.job.remaining=b.job.remaining=1;
        s.people[urgent].thirst=.957;
        s.step();
        if(s.fact(promise)->outcome!=-2 || a.obligation || b.obligation ||
           b.skills[Rope] || a.job.type>=0 || b.job.type>=0) return false;
    }
    return true;
}

static bool rejectsInconsistentJobs(){
    Storm live(97,false,1);
    auto previous=live.snapshot();
    auto rejected=[&](Storm damaged){
        return !live.restore(damaged.snapshot()) && live.snapshot()==previous;
    };
    Storm clean(731,false,2),bad=clean;
    bad.trees[0].owner=1;
    if(!rejected(bad)) return false;
    bad=clean;
    bad.people[0].bed=1;
    if(!rejected(bad)) return false;
    bad=clean;
    bad.people[0].task=Study;
    bad.people[0].trip=1;
    if(!rejected(bad)) return false;
    bad=clean;
    bad.people[0].job={77,-1,-1,4};
    if(!rejected(bad)) return false;
    bad=clean;
    bad.people[0].task=Deliver;
    if(!rejected(bad)) return false;
    auto& teacher=clean.people[0];
    auto& learner=clean.people[1];
    teacher.skills.set(Rope);
    learner.social=1;
    learner.fibre=1;
    if(!clean.beginLesson(0,1,Rope) || !live.restore(clean.snapshot())) return false;
    previous=live.snapshot();
    bad=clean;
    ++bad.people[1].job.remaining;
    if(!rejected(bad)) return false;
    bad=clean;
    bad.fact(teacher.obligation)->outcome=1;
    return rejected(bad);
}

static bool menuRoundTrips(){
    std::set<std::string> exercised;
    auto run=[&](Storm& world,int actor){
        auto before=world.options(actor);
        for(auto choice:world.menu(actor)){
            Storm copy=world;
            if(!copy.commit(actor,choice,before)){
                std::cout<<"unusable "<<choice.token()<<"\n";return false;
            }
            exercised.insert(choice.action);
            Storm changed=world;
            changed.people[actor].collapse=1;
            if(changed.commit(actor,choice,before)) return false;
            if(copy.inbox[1].sender!=0 || actor!=0) continue;
            auto reply=copy.options(1);
            if(!offered(copy,1,{"accept",1}) || !offered(copy,1,{"decline",1})) return false;
            auto stale=copy;
            stale.people[0].consent=false;
            if(stale.commit(1,{"accept",1},reply)) return false;
            if(!copy.commit(1,{"accept",1},reply)) return false;
            exercised.insert("accept");
        }
        return true;
    };
    for(bool demo:{false,true}) for(bool controlled:{false,true}){
        Storm s(731,demo,8);
        for(auto& actor:s.people) s.observe(actor);
        s.controlled.fill(controlled);
        auto& a=s.people[0];
        auto& b=s.people[1];
        b.social=1;
        a.provisions=1;
        a.skills.set(Rope);b.fibre=1;
        if(!run(s,0)) return false;
        a.wood=6;
        if(!run(s,0)) return false;
        a.wood=0;
        a.work=180;
        a.clues.set(Masonry);
        a.stone=1;
        if(!run(s,0)) return false;
        a.skills.set(Timber);b.skills.set(Masonry);b.stone=1;
        if(!run(s,0)) return false;
        a.skills.set();a.furniture.set(Hearth);
        a.sticks=2;
        if(!run(s,0)) return false;
        a.guest=1;b.bed=0;
        if(!run(s,1)) return false;
    }
    for(auto verb:{"drink","eat","rest","build","gather","sticks","reeds","stone","teach-Cordage",
                   "design","invite","haul","accept","offer-food","leave","decline","cook","sleep"})
        if(!exercised.contains(verb)){std::cout<<"uncovered "<<verb<<"\n";return false;}
    std::cout<<"actions="<<exercised.size()<<"\n";
    return true;
}

int main(){
    int failed=0;
    auto check=[&](bool ok,const char* name){
        std::cout<<(ok?"PASS ":"FAIL ")<<name<<"\n";
        failed+=!ok;
    };
    check(exposure(),"survival during decline");
    check(reeds(false),"normal reed trip");
    check(reeds(true),"classic demo action support");
    check(lessonOffer(1),"equipped learner");
    check(lessonOffer(0),"unequipped learner");
    check(remoteLease(),"perception and exclusive reservation");
    check(restoreGuard(),"restore invariants");
    check(bothPartners(),"emergency before shared completion in either order");
    check(rejectsInconsistentJobs(),"leases, beds, deliveries and linked work");
    check(menuRoundTrips(),"advertised and stale actions");
    auto results=matrix();
    check(!results.skipped,"offline exposure");
    check(!results.conflicts,"agreement history");
    return failed?1:0;
}
