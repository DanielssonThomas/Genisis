#pragma once
#include <array>
#include <random>
#include <cmath>
#include <string>
#include <algorithm>

namespace Clearing {
enum Task { Think, Drink, Eat, Rest, Gather, Deliver, Lift, Carry, Build, Sleep };
struct Point {
    double x=0,y=0;
    double distance(Point b) const { return std::hypot(x-b.x,y-b.y); }
    bool walk(Point b,double speed){
        double d=distance(b);
        if(d<=speed){ *this=b; return true; }
        x+=(b.x-x)*speed/d;
        y+=(b.y-y)*speed/d;
        return false;
    }
};
struct Person {
    Point pos,site;
    double thirst=0,hunger=0,tired=0,wet=0,cold=0,social=0,trust=.5;
    Task task=Think;
    int helped=-1,helpedAt=0;
    int wood=0,load=0,source=-1,partner=-1,bed=-1,until=0,retry=0,memory=0,work=0;
    bool seen=false;
    std::string last;
};
struct Tree {
    Point pos;
    int stock=6,owner=-1;
};
struct Storm {
    std::mt19937 rng;
    std::array<Person,8> people{};
    std::array<Tree,90> trees{};
    std::array<Point,4> resources{{{-16,4},{9,-14},{18,6},{-10,15}}};
    int time=0,pairs=0,start,end;
    double mud=0;
    std::string feed[6];
    double roll(){return rng()%10000/10000.;}
    Storm(unsigned seed=731,bool demo=true):rng(seed){
        start=demo?300:180+int(roll()*420);
        end=start+240;
        for(auto& tree:trees) tree.pos={roll()*240-120,roll()*240-120};
        for(int i=0;i<8;i++){
            auto& p=people[i];
            p.pos={double(i%4)*2-3,double(i/4)*3};
            p.site={double(i%4)*7-11,i<4?-6.:9.};
            trees[i].pos={p.site.x,p.site.y*3};
            p.social=roll();
            p.thirst=roll()*.6;
            p.hunger=roll()*.6;
        }
    }
    bool rain() const {return time>=start && time<end;}
    int roofs() const {
        int n=0;
        for(auto& p:people) n+=p.work==180;
        return n;
    }
    void note(int i,std::string msg){
        for(int j=5;j>0;j--) feed[j]=feed[j-1];
        people[i].last=msg;
        feed[0]=std::to_string(time)+"s   "+char('A'+i)+"  "+msg;
    }
    void release(int i){
        auto& p=people[i];
        if(p.source>=0){
            auto& tree=trees[p.source];
            if(p.load){tree.pos=p.pos;tree.stock+=p.load;p.load=0;}
            tree.owner=-1;
        }
        p.source=-1;
        p.task=Think;
        p.retry=time+60;
        if(p.partner<0) return;
        auto& q=people[p.partner];
        q.partner=p.partner=-1;
        q.task=Think;
        q.bed=-1;
        q.trust*=.6;
        note(i,"promise abandoned");
    }
    void plan(int i){
        auto& p=people[i];
        p.seen=true;
        if(p.load){p.task=Deliver;return;}
        double best=-100;
        auto score=[&](Task task,double value){
            if(value>best){best=value;p.task=task;}
        };
        score(Drink,p.thirst*2-p.pos.distance(resources[0])*.005);
        score(Eat,p.hunger*2-p.pos.distance(resources[1])*.005);
        score(Rest,p.tired*2);
        if(p.bed>=0 && people[p.bed].work==180) score(Sleep,.4+p.wet+p.tired*2);
        if(p.work==180) score(Sleep,.35+p.wet+p.tired*2);
        else if(p.wood==6) score(Build,1.4);
        else {
            double cost=1e6;
            int id=-1;
            for(int k=0;k<int(trees.size());k++){
                auto& t=trees[k];
                double d=p.pos.distance(t.pos);
                if(t.owner>=0||!t.stock||d>42) continue;
                double travel=d+t.pos.distance(p.site)*(1+mud);
                if(travel<cost){cost=travel;id=k;}
            }
            if(id>=0) score(Gather,1.24+p.cold+.2*p.social-cost*.007);
            if(p.task!=Gather) return;
            auto& tree=trees[id];
            tree.owner=i;
            p.source=id;
            if(time<p.retry||p.social<.35||tree.stock<3||p.bed>=0||p.wood>3||std::any_of(people.begin(),people.end(),[i](auto& other){return other.bed==i;})) return;
            for(int j=0;j<8;j++){
                auto& q=people[j];
                if(i==j||q.task!=Think||q.bed>=0||q.load||q.work==180||q.pos.distance(p.pos)>12) continue;
                note(i,"offers bed for pole haul");
                double willingness=q.social+q.trust-q.tired-q.pos.distance(tree.pos)*.008;
                if(willingness<.55){note(j,"declines");continue;}
                if(willingness<.85){
                    note(j,"asks for first use");
                    if(p.social<.65) continue;
                }
                q.bed=i;
                p.partner=j;
                q.partner=i;
                q.task=p.task=Lift;
                p.until=time+90;
                note(j,"accepts bed for help");
                break;
            }
        }
    }
    void step(){
        ++time;
        mud=std::clamp(mud+(rain()?.006:-.003),0.,1.);
        for(int i=0;i<8;i++){
            auto& p=people[i];
            bool dry=(p.task==Sleep || p.work==180) && p.pos.distance(people[p.bed>=0?p.bed:i].site)<1;
            p.wet=std::clamp(p.wet+(rain()&&!dry?.012:-.004),0.,1.);
            p.cold=std::clamp(p.cold+(dry?-.012:p.wet*.008-.002),0.,1.);
            p.tired=std::clamp(p.tired+.0016+p.wet*.002,0.,1.);
            p.thirst+=.004;
            p.hunger+=.003;
            if(p.partner>=0 && p.source<0) continue;
            if(p.partner>=0){
                auto& q=people[p.partner];
                if(time>p.until||std::max({p.thirst,q.thirst,p.tired,q.tired})>=.98){
                    release(i);
                    continue;
                }
            } else if(p.task!=Drink && p.thirst>=1) release(i);
            if(p.task==Think) plan(i);
            double speed=1.3/(1+mud*(p.pos.y>0?.7:.15)+p.cold*.4);
            auto arrive=[&](Point goal){return p.pos.walk(goal,speed);};
            switch(p.task){
            case Drink: if(arrive(resources[0])){p.thirst=0;p.task=Think;note(i,"drank");} break;
            case Eat: if(arrive(resources[1])){p.hunger=0;p.task=Think;note(i,"ate berries");} break;
            case Rest: if((p.tired-=.011)<=0){p.tired=0;p.task=Think;} break;
            case Sleep:
                if(arrive(people[p.bed>=0?p.bed:i].site)) p.tired=std::max(0.,p.tired-.025);
                if(p.thirst>.72||p.hunger>.75) p.task=p.thirst>.72?Drink:Eat;
                break;
            case Gather:
            case Lift:{
                auto& tree=trees[p.source];
                bool ready=arrive(tree.pos);
                if(p.partner>=0){
                    auto& q=people[p.partner];
                    if(!q.pos.walk(tree.pos,speed)||!ready) break;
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
                note(i,p.load==3?"lifted pole":"picked branch");
                break;
            }
            case Deliver:
            case Carry:{
                bool done=p.pos.walk(p.site,speed*(p.partner>=0?.9:.65));
                if(p.partner>=0){
                    auto& q=people[p.partner];
                    q.pos=p.pos;
                    if(!done) break;
                    q.task=Think;
                    q.helped=i;
                    q.helpedAt=time;
                    q.memory++;
                    q.trust+=.15;
                    p.partner=q.partner=-1;
                    trees[p.source].owner=-1;
                    p.source=-1;
                    pairs++;
                }
                if(done){
                    p.wood+=p.load;
                    p.memory++;
                    note(i,p.load==3?"pole delivered together":"branch delivered");
                    p.load=0;
                    p.task=Think;
                }
                break;
            }
            case Build:
                if(arrive(p.site)&&++p.work==180){note(i,"roof finished");p.task=Think;}
                break;
            default: break;
            }
        }
    }
};
}
using Clearing::Storm;



