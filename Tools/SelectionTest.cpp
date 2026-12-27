#include "../Source/Genisis/Selection/Target.h"
#include <cassert>
#include <iostream>

int main(){
    using namespace Picking;
    Hit near{{Subject::Resident,4},2,102,true};
    Hit behind{{Subject::Resident,1},1,161,true};
    Hit small{{Subject::Wildlife,0},3,42,false};
    Hit neighbour{{Subject::Wildlife,2},4,12,false};
    Hit trunk{{Subject::Woodland,0},1,112,true};
    assert(near<behind && behind<small && small<neighbour && near<trunk);
    assert(!retain(behind,near) && !retain(small,near));
    assert(retain({{Subject::Resident,1},2.4,110,true},near));
    assert(tolerance(480)==3 && tolerance(1080)==5.4 && tolerance(2160)==9);
    Target loose{Subject::Supply,2,4}, shelf{Subject::Supply,2,1};
    assert(loose!=shelf && loose!=near.target && !Target{});
    std::cout<<"Selection order, hover and pixel tolerance PASS\n";
}
