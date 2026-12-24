#include "../Source/Genisis/Storage/Replay.h"
#include <iostream>
int main(int argc,char** argv){
    if(argc!=2) return 2;
    std::ifstream input(argv[1],std::ios::binary);
    Storm s;
    bool ok=Clearing::Replay::play(input,s);
    std::cout<<(ok?"MATCH":"DIVERGED")<<" t="<<s.time<<" validated="<<s.modelDecisions<<" decisions="<<s.decisions<<"\n";
    return !ok;
}
