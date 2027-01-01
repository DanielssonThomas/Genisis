#pragma once
namespace Clearing {
// Slot order is part of the wildlife and food records.
struct GameProduct {
    const char* species;
    const char* meat;
    int servings,hides,bones;
};
inline constexpr GameProduct gameProducts[]={
    {"Hare","Hare meat",1,1,1},
    {"Boar","Boar meat",3,2,4},
    {"Bear","Bear meat",4,3,5},
    {"Deer","Deer meat",3,2,3},
    {"Fox","Fox meat",1,1,2}
};
}