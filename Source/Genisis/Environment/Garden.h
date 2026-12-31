#pragma once

namespace Clearing {
enum class Crop { Empty, Peas, Taro };
struct Garden {
    Crop crop=Crop::Empty;
    double x=0,y=0;
    int labor=0,required=0,ripeAt=0,practice=0;
    bool tool=false;
    PlantSpecies mainCrop() const {return crop==Crop::Peas?PlantSpecies::Pea:PlantSpecies::Taro;}
    PlantSpecies companion() const {return crop==Crop::Peas?PlantSpecies::Turnip:PlantSpecies::Bean;}
    const char* name() const {
        return crop==Crop::Peas?"Peas with turnips":crop==Crop::Taro?"Taro with beans":"Idle";
    }
    void clear(){
        const int experience=practice;
        *this={};
        practice=experience;
    }
};
}
