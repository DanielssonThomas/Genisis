#pragma once
#include <bitset>
#include <array>
#include <vector>
#include <random>
#include <string>
#include <sstream>
#include <algorithm>
#include <cmath>

namespace Clearing {
enum Biome { Forest, Ridge, Marsh, Surprise };
enum Climate { Fair, Shower, Gale, Frost };
enum Technique { Branches, Rope, Pack, Masonry, Timber, Fire, Meal, Footings, TechniqueCount };
enum Item { Lean, Hut, Cabin, Hearth, Roll, Rack, Mat, Post, Pot, Hanging, Screen, ItemCount };
enum Meeting { Kept, Broken, Gift, Sorry, Invite, Camp, Chat, Ask, Depart, Design, Lesson };
struct Definition {
    std::string id;
    int wood,stone,fibre,capacity;
    double footprint,protection,comfort;
    std::string tag;
};
using Kit=std::array<Definition,ItemCount>;
inline Kit defaults(){
    return {{
        {"lean",6,0,0,2,3.8,.65,.25,"plain"},
        {"hut",3,0,2,2,4,.85,.45,"enclosed"},
        {"cabin",4,4,2,2,4,1,.65,"raised"},
        {"hearth",1,2,0,0,1,.1,.18,"warm"},
        {"roll",0,0,2,1,1,0,.2,"soft"},
        {"rack",2,0,0,0,1,0,.04,"ordered"},
        {"mat",0,0,1,0,1,0,.06,"woven"},
        {"post",1,0,0,0,.4,0,.02,"carved"},
        {"pot",0,1,1,0,.5,0,.03,"flowers"},
        {"hanging",0,0,1,0,1,0,0,"colour"},
        {"screen",2,0,1,0,2,.22,0,"sheltered"}
    }};
}
struct Recipe {
    const char* name;
    int prerequisite,sticks,stone,fibre,seconds;
    const char* clue;
};
inline constexpr Recipe recipes[]={
    {"Lean-to",-1,0,0,0,0,"Branches interlock under load"},
    {"Cordage",-1,0,0,1,12,"The strands twist together under tension"},
    {"Pack",Rope,0,0,2,20,"Cords hold a loop"},
    {"Shaped stone",-1,0,1,0,14,"Flakes leave sharp edges"},
    {"Joinery",Branches,1,0,0,16,"A notch holds a beam"},
    {"Fire",Masonry,1,1,0,18,"Striking stone gives sparks"},
    {"Cook",Fire,1,0,0,14,"Heat softens roots"},
    {"Raised design",-1,0,0,0,40,"Stone would lift a frame"}
};
struct Bond {
    double trust=0,thanks=0,anger=0;
    int breach=0,apology=0;
    std::vector<int> evidence;
};
struct Job {
    int type=-1,other=-1,skill=-1,remaining=0;
};
struct Agreement {
    int id,kind,from,to,started,finished=0;
    // 0 pending, 1 honoured, -1 refused, -2 broken
    int outcome=0;
};
struct Identity {
    int id=0,style=0,rolls=0;
    std::string name;
    bool female=false,locked=false;
    double strength=50,dexterity=50,stamina=50,skill=30,colour=1,giving=.5,forgive=.5;
    void randomize(unsigned seed,int index,bool equal){
        id=index+1;
        auto draw=[&](unsigned channel){
            std::mt19937 stream(seed+id*73471u+channel*3121u+rolls*7927u);
            return stream()%10000/10000.;
        };
        static constexpr const char* names[]={"Ash","Kit","Sage","Rowan","Finch","River","Reed","Robin","Flint","Lake","Fern","Ember"};
        name=names[int(draw(1)*12)];
        female=draw(2)<.5;
        style=int(draw(3)*4)*2+int(female);
        strength=(equal?27.5:female?25:30)+55*draw(4);
        dexterity=(equal?27.5:female?30:25)+55*draw(5);
        stamina=25+60*draw(6);
        skill=10+65*draw(7);
        colour=draw(8)<.5?-1:1;
        giving=draw(9);
        forgive=draw(10);
    }
};
struct Life : Identity {
    // Implemented by Person once needs and carried stock are available.
    std::array<Bond,30> ties{};
    std::bitset<TechniqueCount> skills{1},clues;
    int trials[TechniqueCount]{},failures[TechniqueCount]{},teacher[TechniqueCount]{};
    int stone=0,fibre=0,sticks=0,injury=0,collapse=0,detours=0,visits=0;
    int house=Lean,host=-1,proposal=-1,trip=0,nextTalk=0,finishedMeal=0;
    int obligation=0,roomTime=0,riverTrips=0,styleRoof=0,styleWall=0,styleFloor=0,styleTrim=0;
    bool pack=false,tool=false,consent=true,localRain=false;
    double mood=.5,comfort=0,protection=0,crowding=0,joy=0;
    std::bitset<ItemCount> furniture;
    Job job;
    std::vector<std::string> story;
    std::string status,goal="Find a dry place",symptom;
    void remember(std::string event){
        if(!story.empty() && story.back()==event) return;
        if(story.size()>=12) story.erase(story.begin());
        story.push_back(event);
    }
    double beauty(const Life& room) const {
        return room.furniture[Hanging]?.18*colour:0;
    }
    double thirst=0,hunger=0,tired=0,social=0,trust=.5;
    int load=0;
    int nextStudy=0,slowUntil=0,provisions=0;
    bool divert=false;
    int bankSide=0;
    double spaceLeft() const {return (pack?15.:4.)-volume();}
    // This text is assembled exclusively from the speaker's own observations.
    std::string brief(const Identity& addressed,const std::string& request) const {
        std::ostringstream s;
        s<<name<<" | "<<goal.substr(0,170)<<" | "<<status.substr(0,100)
         <<" | "<<symptom<<" | "<<(localRain?"raining":"no local rain");
        if(addressed.id!=id && addressed.id>0 && addressed.id<=30){
            auto& link=ties[addressed.id-1];
            s<<" | "<<addressed.name<<" / "<<(link.anger>.15?"wary":link.trust>0?"trusted":"uncertain");
        }
        for(int j=int(story.size())-1;j>=0 && j>=int(story.size())-3;j--) s<<" | "<<story[j].substr(0,72);
        s<<" | "<<request.substr(0,96)<<" | walk, drink, forage, rest, talk";
        for(int k=0;k<TechniqueCount;k++) if(skills[k]) s<<", "<<recipes[k].name;
        return s.str().substr(0,850);
    }
    double effective() const {
        return std::max(5.,strength-injury-tired*16-hunger*6-thirst*9);
    }
    int hands() const {return load==3?2:load;}
    double mass() const {return 6.*load+pack*1.2+tool*1.4+stone*1.5+fibre*.15+sticks*.55;}
    double volume() const {return stone*.6+fibre*.6+sticks*.9;}
    double risk(int units,double slope,bool shared) const {
        double demand=(mass()-6*load+units*6)*(shared?.55:1.)+std::max(0.,slope)*5;
        double capacity=3+effective()*.26+skill*.045+stamina*.025+tool*2;
        return std::clamp((demand/capacity-.46)*.65+tired*.13,0.,.94);
    }
    double assist(int other) const {
        auto& link=ties[other];
        return social+trust+giving*.15+link.trust+link.thanks-link.anger-tired;
    }
    bool ready(int k) const {
        auto& r=recipes[k];
        return (r.prerequisite<0||skills[r.prerequisite]) &&
               sticks>=r.sticks && stone>=r.stone && fibre>=r.fibre;
    }
    void consume(int k){
        auto& r=recipes[k];
        sticks-=r.sticks; stone-=r.stone; fibre-=r.fibre;
        trials[k]++;
    }
    void discover(int k,int mentor=-1){
        skills.set(k);
        teacher[k]=mentor;
        remember(std::string("Learned ")+recipes[k].name);
        if(k==Rope) clues.set(Pack);
        if(k==Masonry) clues.set(Fire);
        if(k==Fire) clues.set(Meal);
        if(k==Pack) pack=true;
        if(k==Masonry) tool=true;
    }
};
}
