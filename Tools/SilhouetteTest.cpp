#include "../Source/Genisis/Lakeside/Identity.h"
#include <cassert>
#include <array>
#include <set>
#include <iostream>

int main(){
    using namespace LakeArt;
    auto traits=[](Silhouette s){
        return std::array<double,7>{s.height,s.build,s.shoulders,s.torso,s.face,s.bearing,s.cut};
    };
    for(unsigned seed:{731,473,882,97,1907}){
        std::set<std::array<double,7>> seen;
        for(unsigned id=0;id<30;++id){
            auto a=traits(Resident(seed,id));
            assert(a==traits(Resident(seed,id)));
            assert(a!=traits(Resident(seed+1,id)));
            assert(a[0]>=.927 && a[0]<=1.07301);
            for(int j=1;j<7;++j) assert(a[j]>=0 && a[j]<=1);
            assert(seen.insert(a).second);
        }
    }
    assert(Study(0).height==1 && Study(1).height<1 && Study(2).height>1);
    std::cout<<"PASS 150 stable render profiles across five seeds\n";
}
