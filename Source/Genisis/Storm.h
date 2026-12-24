#pragma once
#include "Watershed.h"
#include "Record.h"
#include <array>
#include <cstdlib>
#include <map>
#include <set>
#include <bitset>
#include <vector>
#include <random>
#include <cmath>
#include <string>
#include <algorithm>

namespace Clearing {
enum Task { Think, Drink, Eat, Rest, Gather, Deliver, Lift, Carry, Build, Sleep, Study };
struct Person : Life {
    Point pos,site;
    double wet=0,cold=0;
    Task task=Think;
    int helped=-1,helpedAt=0;
    int wood=0,source=-1,partner=-1,bed=-1,until=0,retry=0,memory=0,work=0;
    bool seen=false;
    std::bitset<4> known;
    std::vector<int> discovered;
    std::vector<bool> discoveredMask;
    std::array<std::string,4> landmarks{};
    int guest=-1,priorityUntil=0;
    bool firstUse=false;
    int mealAt=0;
    double taste=0;
    std::string reason;
    std::string last;
};
struct Tree {
    Point pos;
    int stock=6,owner=-1;
};
struct Storm : Watershed {
    Kit kit=defaults();
    bool equal=false,legacy=false;
    // External profile namespace. Excluded from deterministic gameplay and replay.
    std::string profileId;
    int revision=0,pathRequests=0;
    std::vector<Agreement> agreements;
    std::mt19937 rng;
    std::mt19937 trialsRng{1731};
    std::vector<Person> people;
    std::vector<Tree> trees=std::vector<Tree>(90);
    std::array<Point,4> resources{{{-16,4},{9,-14},{18,6},{-10,15}}};
    int pairs=0;
    std::string feed[6];
    double roll(){return rng()%10000/10000.;}
    // Append-only stand IDs. Dropped stock is indexed as soon as it lands.
    std::map<std::pair<int,int>,std::vector<int>> cells;
    int stockRevision=0;
    static int cell(double value){return int(std::floor(value/26.));}
    void indexStand(int k){
        auto pos=trees[k].pos;
        cells[{cell(pos.x),cell(pos.y)}].push_back(k);
    }
    void rebuild(){
        cells.clear();
        for(int k=0;k<int(trees.size());k++) indexStand(k);
        for(auto& p:people){
            p.discoveredMask.assign(trees.size(),false);
            for(int k:p.discovered) p.discoveredMask[k]=true;
        }
        recipients.fill(0);
        for(int j=0;j<size();j++) if(inbox[j].sender>=0) recipients[inbox[j].sender]|=1u<<j;
    }
    void drop(Person& p){
        trees.push_back({p.pos,p.load,-1});
        indexStand(int(trees.size())-1);
        ++stockRevision;
        p.load=0;
    }
    void generateWoodland(){
        for(auto& tree:trees) tree.pos={roll()*240-120,roll()*240-120};
    }
    Storm(unsigned key=731,bool demo=true,int count=8,Biome choice=Forest,bool same=false):rng(key){
        seed=key;
        trialsRng.seed(seed+1000);
        equal=same;
        legacy=count==8 && demo && choice==Forest;
        biome=choice==Surprise?Biome(std::mt19937(key+69)()%3):choice;
        people.resize(std::clamp(count,1,30));
        start=demo?300:180+int(roll()*420);
        end=start+240;
        generateWoodland();
        if(!legacy){
            resources[3]=biome==Marsh?Point{-7,12}:Point{-10,15};
            resources[2]=biome==Ridge?Point{13,6}:Point{18,6};
            if(biome==Marsh) resources[1]={7,-11};
            for(auto& tree:trees){
                if(!reachable(tree.pos)) tree.pos.y=channel(tree.pos.x)+6;
                if(region(tree.pos)==Forest) tree.stock=9;
            }
        }
        for(int i=0;i<size();i++){
            auto& p=people[i];
            p.pos={double(i%4)*2-3,double(i/4)*3};
            p.site={double(i%4)*7-11,i<4?-6.:9.};
            p.randomize(seed,i,equal);
            if(i>=8){
                p.pos={double(i%6)-3,double(i/6)-2};
                p.site={double(i%6)*7-18,((i/6)%2?-1.:1.)*(15+6*((i-6)/12))};
            }
            if(!legacy && i>=8){
                int cell=i-8;
                p.site={double(cell%6)*6-15,(cell/6)%2?15.+6*(cell/12):-13.-6*(cell/12)};
            }
            if(biome==Marsh && low(p.site)) p.site.x=-4;
            trees[i].pos={p.site.x,p.site.y*3};
            if(i>=8 || !reachable(trees[i].pos) || (!legacy && p.pos.distance(trees[i].pos)>25)){
                trees[i].pos={p.pos.x*5-6,p.pos.y*5};
                if(!reachable(trees[i].pos)) trees[i].pos={-8,3};
                if(i<8) regeneration="Moved a buried stand to the near bank";
            }
            p.styleRoof=p.style%3;
            p.styleTrim=i%3;
            p.styleWall=p.style/3;
            p.styleFloor=i%2;
            if(biome==Ridge) trees[i].stock=4;
            p.social=legacy?roll():p.giving*.47+(std::mt19937(seed+p.id*1109u)()%1000)*.00053;
            p.taste=p.social*.1;
            p.thirst=roll()*.6;
            p.hunger=roll()*.6;
            // All starts and essentials are inside the open bank of the stream.
            for(auto node:resources) if(p.pos.distance(node)>26 || !reachable(node)){
                regeneration="Starting supplies inaccessible / moved to near bank";
                resources={{{-16,4},{9,-14},{18,6},{-10,15}}};
                break;
            }
        }
        rebuild();
    }
    int size() const {return int(people.size());}
    #include "Community.inl"
    #include "Choices.inl"
    #include "Journal.inl"
    int roofs() const {
        int n=0;
        for(auto& p:people) n+=p.work==180;
        return n;
    }
    void note(int i,std::string msg){
        int topic=Needs;
        if(msg.starts_with("roof") || msg.starts_with("finished")) topic=Shelter;
        if(msg.starts_with("declines")) topic=Refused;
        if(msg.starts_with("left") || msg.starts_with("moves")) topic=Moves;
        if(msg.starts_with("discovered") || msg.starts_with("joint design") || msg=="supervised success") topic=Learning;
        if(msg.find("pole")!=std::string::npos || msg.find("help")!=std::string::npos) topic=Cooperation;
        // Keep the latest life change of each kind beyond the twelve recent entries.
        if(topic==Shelter || topic==Moves || topic==Learning || msg=="pole delivered together"){
            auto& landmark=people[i].landmarks[topic==Shelter?0:topic==Moves?1:topic==Learning?2:3];
            landmark=std::to_string(time)+"s "+msg;
        }
        if(topic!=Needs || msg.starts_with("collapsed") || msg.starts_with("strained"))
            logEvent(i,topic,msg,people[i].partner);
        for(int j=5;j>0;j--) feed[j]=feed[j-1];
        people[i].last=msg;
        if(msg!="drank" && msg!="ate berries" && msg!="picked branch" && msg!="branch delivered") people[i].remember(msg);
        feed[0]=std::to_string(time)+"s   "+people[i].name+" #"+std::to_string(i+1)+"  "+msg;
    }
    void release(int i){
        auto& p=people[i];
        if(p.source>=0){
            auto& tree=trees[p.source];
            tree.owner=-1;
        }
        // A solo carrier relinquishes its stand at pickup, before the delivery.
        if(p.load) drop(p);
        p.source=-1;
        p.task=Think;
        p.retry=time+60;
        if(p.partner<0) return;
        auto& q=people[p.partner];
        q.partner=p.partner=-1;
        q.task=Think;
        q.bed=-1;
        p.guest=-1;
        p.firstUse=false;
        q.trust*=.6;
        interact(int(&q-people.data()),i,Broken);
        closePromise(i,-2);
        note(i,"promise abandoned");
    }
    static constexpr double sightRange=26;
    void observe(Person& p){
        constexpr double sight=sightRange;
        for(int k=0;k<4;k++) if(p.pos.distance(resources[k])<=sight) p.known.set(k);
        auto first=p.discovered.size();
        p.discoveredMask.resize(trees.size());
        for(int x=cell(p.pos.x)-1;x<=cell(p.pos.x)+1;x++)
            for(int y=cell(p.pos.y)-1;y<=cell(p.pos.y)+1;y++){
                auto it=cells.find({x,y});
                if(it==cells.end()) continue;
                for(int k:it->second){
                    if(p.discoveredMask[k]) continue;
                    if(p.pos.distance(trees[k].pos)>sight) continue;
                    p.discovered.push_back(k);
                    p.discoveredMask[k]=true;
                }
            }
        std::sort(p.discovered.begin()+first,p.discovered.end());
        p.seen=true;
    }
    int place(int i) const {
        auto& p=people[i];
        if(p.bed>=0 && people[p.bed].work==180) return p.bed;
        return p.work==180 && time>=p.priorityUntil?i:-1;
    }
    bool covered(int i) const {
        int roof=place(i);
        return roof>=0 && people[i].pos.distance(people[roof].site)<1;
    }
    bool canHaul(int i,int j,int id) const {
        auto& p=people[i];
        auto& q=people[j];
        return i!=j && id>=0 && trees[id].stock>=3 && !flooded(trees[id].pos) && !flooded(p.site) &&
            p.work<180 && p.wood<=3 && p.guest<0 && p.bed<0 && q.bed<0 && q.work<180 &&
            available(j) && q.task==Think && p.consent && p.pos.distance(q.pos)<=12;
    }
    void startHaul(int i,int j,bool firstUse){
        auto& p=people[i];
        auto& q=people[j];
        p.firstUse=firstUse;
        p.obligation=promise(i,j,Ask);
        p.guest=j;
        q.bed=i;
        p.partner=j;
        q.partner=i;
        p.task=q.task=Lift;
        p.until=time+90;
        note(j,"accepts bed for help");
    }
    void plan(int i){
        auto& p=people[i];
        if(p.load){p.task=Deliver;return;}
        if(!legacy && p.hunger<.68 && p.thirst<.68 && p.tired<.72 && pursue(i)) return;
        double best=-100;
        auto score=[&](Task task,double value){
            if(value>best){best=value;p.task=task;}
        };
        if(p.known[0]) score(Drink,p.thirst*2-p.pos.distance(resources[0])*.005);
        if(p.known[1]) score(Eat,p.taste+p.hunger*2-p.pos.distance(resources[1])*.005);
        score(Rest,p.tired*2);
        if(place(i)>=0) score(Sleep,.35+p.wet+p.tired*2+(!legacy?p.comfort*.22+p.joy-p.crowding:0));
        else if(p.work==180) score(Rest,.4);
        else if(p.wood==6) score(Build,1.4);
        else {
            int id=nearestWood(i);
            if(id>=0){
                auto& t=trees[id];
                double cost=p.pos.distance(t.pos)*(1+.4*p.localRain+p.wet*.2)+t.pos.distance(p.site)*(1+mud);
                score(Gather,1.14+p.cold+.2*p.social-cost*.007+.12*(p.guest>=0)+.1*p.localRain);
            }
            if(p.task!=Gather || id<0) return;
            auto& tree=trees[id];
            if(!reserveWood(i,id)){p.task=Think;return;}
            if(time<p.retry||p.social<.35||tree.stock<3||p.bed>=0||p.wood>3||p.guest>=0) return;
            for(int j=0;j<size();j++){
                auto& q=people[j];
                if(controlled[j] || !canHaul(i,j,id)) continue;
                note(i,"offers bed for pole haul");
                double willingness=q.assist(i)-q.pos.distance(tree.pos)*.008;
                if(!q.consent || willingness<.55){
                    note(j,"declines");
                    int refusal=promise(i,j,Ask);
                    fact(refusal)->outcome=-1;
                    fact(refusal)->finished=time;
                    continue;
                }
                bool first=false;
                if(willingness<.85){
                    note(j,"asks for first use");
                    if(p.social<.65) continue;
                    first=true;
                }
                startHaul(i,j,first);
                break;
            }
        }
    }
    // Five deterministic cohorts per simulated second, then ordered survival and actions.
    int phaseIndex=0;
    void sense(){
        for(int i=phaseIndex;i<size();i+=5) observe(people[i]);
        ++phaseIndex;
    }
    void step(){
        while(phaseIndex<5) sense();
        phaseIndex=0;
        advanceWeather();
        for(int i=0;i<size();i++) metabolism(i);
        // Both partners must clear emergencies before either advances shared work.
        std::array<bool,30> recovering{};
        for(int i=0;i<size();i++) recovering[i]=emergency(i);
        for(int i=0;i<size();i++){
            auto& p=people[i];
            if(recovering[i]) continue;
            bool occupied=live(i);
            if(!controlled[i] && !legacy && p.work>=180 && p.guest>=0 && time%40==0 &&
               p.pos.distance(people[p.guest].pos)<4 && people[p.guest].ties[i].breach &&
               p.forgive>.5) interact(p.guest,i,Sorry);
            if(occupied) continue;
            if(p.partner>=0 && p.source<0) continue;
            if(p.task==Think && controlled[i] && !waiting[i] && !fallback[i] && boundary(i)) continue;
            if(p.task==Think && (waiting[i] || awaitingAnswer(i)) && !urgent(p)) continue;
            if(p.task==Think){
                if(controlled[i] && urgent(p)){
                    p.task=p.thirst>=.96 && p.thirst>=p.hunger?Drink:p.hunger>=.96?Eat:Rest;
                } else plan(i);
                if(p.job.type<0) switch(p.task){
                    case Drink: p.reason="Thirst / nearest spring"; break;
                    case Eat: p.reason="Hunger / berries"; break;
                    case Sleep: p.reason="Recover under roof"; break;
                    case Study: break;
                    case Build: p.reason=p.guest>=0?"Finish promised bed":"Finish dry place"; break;
                    case Rest: p.reason="Fatigue"; break;
                    default: p.reason="Need cover / collect wood"; break;
                }
                decision(i,fallback[i]?"Fallback":controlled[i]?"Emergency":"Rules",p.reason);
                if(p.job.type>=0) continue;
            }
            double speed=1.3*(legacy?1.:.77+p.stamina*.004-p.tired*.15)/(1+mud*(p.pos.y>0?.7:.15)+p.cold*.4);
            auto arrive=[&](Point goal){return navigate(p,goal,speed);};
            switch(p.task){
            case Drink: if(arrive(resources[0])){p.riverTrips++;p.thirst=0;p.task=Think;note(i,"drank");} break;
            case Eat: if(arrive(resources[1])){p.hunger=0;p.provisions=1;p.task=Think;note(i,"ate berries");} break;
            case Rest: if((p.tired-=.011)<=0){p.tired=0;p.task=Think;} break;
            case Sleep:
                if(place(i)<0){p.task=Think;break;}
                if(arrive(people[place(i)].site)) p.tired=std::max(0.,p.tired-.025);
                if(!legacy && p.tired<.16 && (!p.localRain || p.cold<.3) && time%20==0) p.task=Think;
                if(p.thirst>.72||p.hunger>.75){
                    p.task=p.thirst>.72?Drink:Eat;
                    p.reason=p.task==Drink?"Thirst interrupted sleep":"Hunger interrupted sleep";
                    decision(i,"Emergency",p.reason);
                }
                break;
            case Gather:
            case Lift:{
                auto& tree=trees[p.source];
                bool ready=arrive(tree.pos);
                if(p.partner>=0){
                    auto& q=people[p.partner];
                    if(!navigate(q,tree.pos,speed)||!ready) break;
                    q.task=p.task=Carry;
                    p.load=3;
                } else {
                    if(!ready) break;
                    p.load=1;
                    p.task=Deliver;
                    tree.owner=-1;
                    p.source=-1;
                }
                tree.stock-=p.load;
                ++stockRevision;
                if(!legacy && haulFailed(i)) break;
                note(i,p.load==3?"lifted pole":"picked branch");
                break;
            }
            case Deliver:
            case Carry:{
                bool done=navigate(p,p.site,speed*(p.partner>=0?.9:.65));
                if(p.partner>=0){
                    auto& q=people[p.partner];
                    q.pos=p.pos;
                    if(!done) break;
                    q.task=Think;
                    q.helped=i;
                    q.reason="Earn dry bed";
                    q.helpedAt=time;
                    q.memory++;
                    q.trust=std::min(1.,q.trust+.15);
                    interact(i,p.partner,Kept);
                    closePromise(i,1);
                    p.partner=q.partner=-1;
                    trees[p.source].owner=-1;
                    p.source=-1;
                    pairs++;
                }
                if(done){
                    p.wood+=p.load;
                    p.clues.set(Timber);
                    p.memory++;
                    note(i,p.load==3?"pole delivered together":"branch delivered");
                    p.load=0;
                    p.task=Think;
                }
                break;
            }
            case Build:
                if(arrive(p.site)&&(p.work=std::min(180,p.work+1+int(!legacy && p.skill>60 && time%4==0)))==180){
                    if(p.firstUse) p.priorityUntil=time+30;
                    if(p.guest>=0) interact(p.guest,i,Kept);
                    note(i,p.firstUse?"roof ready / guest first":"roof finished");
                    p.task=Think;
                }
                break;
            default: break;
            }
        }
    }
};
}
using Clearing::Storm;
