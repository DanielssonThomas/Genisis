#pragma once
#include <sstream>
#include <iomanip>
#include <bitset>
#include <type_traits>

namespace Clearing {
// Length-prefixed sequences and quoted strings; no pointers or ABI-dependent object dumps.
struct Record {
    std::stringstream data;
    bool reading=false;
    Record(){data<<std::setprecision(17);}
    explicit Record(const std::string& value):data(value),reading(true){}
    template<typename... T> void operator()(T&... values){(field(values),...);}
    template<typename T> void field(T& v){
        if constexpr(std::is_enum_v<T>){
            int n=int(v);
            field(n);
            if(reading) v=T(n);
        } else if(reading) data>>v;
        else data<<v<<' ';
    }
    void field(std::string& value){
        if(reading) data>>std::quoted(value);
        else data<<std::quoted(value)<<' ';
    }
    template<typename T,size_t N> void field(T (&v)[N]){
        for(auto& x:v) field(x);
    }
    template<typename T,typename F> void list(std::vector<T>& v,F visit,unsigned limit=200000){
        unsigned n=unsigned(v.size());
        field(n);
        if(!data || n>limit){data.setstate(std::ios::failbit);return;}
        if(reading) v.resize(n);
        for(auto& x:v){
            visit(x);
            if(!data) return;
        }
    }
    template<typename T> void field(std::vector<T>& v){
        list(v,[this](T& element){field(element);});
    }
};
}
