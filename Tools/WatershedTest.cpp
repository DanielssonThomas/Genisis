#include "../Source/Genisis/Storm.h"
#include <cassert>
#include <fstream>
#include <iostream>
using namespace Clearing;

static void survey(unsigned key,bool maps,int version){
    Storm w(key,false,8,Forest,false,version);
    w.settle();
    auto land=w.terrain();
    if(version) for(int x=-499;x<500;x++){
        assert(land.surface(x)<land.surface(x-1));
        assert(fabs(w.relief(x,w.channel(x))-land.surface(x))<.0001);
        assert(fabs(w.channel(x)-w.channel(x-1))<4.);
    }
    Storm loaded;
    if(!version){
        Record old;
        old.data<<"Genisis 2 16 0 0 ";
        w.archive(old,16);
        assert(loaded.restore(old.data.str()+" EndOfCamp"));
    }else assert(loaded.restore(w.snapshot()));
    assert(loaded.snapshot()==w.snapshot() && loaded.terrainVersion==version);
    assert(loaded.woodland.size()==w.woodland.size());
    for(const auto& [cell,group]:w.woodland){
        const auto& copy=loaded.woodland.at(cell);
        assert(group.size()==copy.size());
        for(size_t i=0;i<group.size();++i) assert(copy[i].distance(group[i])==0.);
    }
    const int n=maps?500:100;
    const int stride=n*3;
    std::vector<unsigned char> image(n*stride*3);
    auto paint=[&](int i,int j,int r,int g,int b){
        int idx=3*(j*stride+i);
        image[idx]=static_cast<unsigned char>(r);
        image[idx+1]=static_cast<unsigned char>(g);
        image[idx+2]=static_cast<unsigned char>(b);
    };
    int total=0,same=0,biomes[3]={};
    for(int j=0;j<n;j++) for(int i=0;i<n;i++){
        double x=i*1000./n-500,y=j*1000./n-500;
        double height=w.relief(x,y);
        auto b=w.region({x,y});
        assert(std::isfinite(height) && height==loaded.relief(x,y));
        assert(b==loaded.region({x,y}) && loaded.channel(x)==w.channel(x));
        ++biomes[b];
        for(auto offset:{Point{349,0},Point{0,273}}){
            Point q{x+offset.x,y+offset.y};
            if(q.x>500 || q.y>500) continue;
            same+=w.region(q)==b;
            ++total;
        }
        if(!maps) continue;
        int h=int(std::clamp(72+height*.094,10.,250.));
        bool water=fabs(y-w.channel(x))<3;
        paint(i,j,h,h,h);
        if(b==Forest) paint(i+n,j,66,117,78);
        else if(b==Ridge) paint(i+n,j,190,154,119);
        else paint(i+n,j,63,131,144);
        paint(i+n*2,j,28,40,41);
        if(water) for(int l=0;l<3;l++) paint(i+n*l,j,76,191,255);
    }
    if(maps){
        for(const auto& [cell,group]:w.woodland) for(auto p:group)
            paint(2*n+std::clamp(int((p.x+500)*n/1000),0,n-1),std::clamp(int((p.y+500)*n/1000),0,n-1),177,205,97);
        std::ofstream out("Saved/Lake/Land"+std::to_string(key)+(version?".ppm":"old.ppm"),std::ios::binary);
        out<<"P6\n"<<stride<<" "<<n<<"\n255\n";
        out.write(reinterpret_cast<const char*>(image.data()),image.size());
        assert(out.good());
    }
    double match=double(same)/total;
    std::cout<<key<<" generator "<<version<<" periodic match "<<match<<" forest/ridge/marsh "<<biomes[0]<<" "<<biomes[1]<<" "<<biomes[2]<<std::endl;
    if(version){assert(match<.85);for(int count:biomes) assert(count>0);}
}
int main(int argc,char** argv){
    bool maps=argc==2 && std::string(argv[1])=="--maps";
    survey(731,maps,0);
    for(unsigned key:{731,473,882,97,1907}) survey(key,maps,1);
    Storm invalid;
    invalid.terrainVersion=5;
    Storm safe;
    assert(!safe.restore(invalid.snapshot()));
}
