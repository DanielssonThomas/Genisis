// The canopy stays pickable when the last fruit is gone. Produce is a
// separate instance, switched by the stand's ordinary stock revision.
namespace Orchard {
static void build(PlantSpecies id,Shape& body,Shape& produce){
    auto radial=[](double angle,double span,double height){
        return V(span*cos(angle),span*sin(angle),height);
    };
    if(id==PlantSpecies::Coconut || id==PlantSpecies::Banana){
        const bool palm=id==PlantSpecies::Coconut;
        const double height=palm?570:280;
        V crown(palm?44:0,0,height);
        body.Beam({0,0,-25},crown,palm?19:24,palm?0x956239:0x84a83c,8,.6);
        for(int i=0;i<11;++i){
            double a=2.4*i;
            V ridge=crown+radial(a,palm?126:96,45+12*(i%4));
            V end=crown+radial(a,palm?250:171,-100+38*(i%5));
            V wing=radial(a+1.57,palm?28:40,0);
            int tint=i%2?0x529e34:0x80b849;
            body.Beam(crown,ridge,4,0x829537,5,.55);
            body.Beam(ridge,end,3,0x829537,5,.1);
            for(double side:{1.,-1.}){
                V edge=ridge+wing*side;
                body.Face(crown,edge,ridge,tint);
                body.Face(ridge,edge,end,tint);
                body.Face(crown,ridge,edge,tint);
                body.Face(ridge,end,edge,tint);
            }
            if(palm && i<6) produce.Crown(crown+radial(a,31,-31-i*4),{16,16,19},0xa67b39,7);
            if(!palm){
                V bunch=crown+V(0,39,-40-i*4);
                produce.Beam(bunch,bunch+radial(a,22,12),6,0xffcf27,5,.7);
            }
        }
        return;
    }
    const bool plum=id==PlantSpecies::Plum,mango=id==PlantSpecies::Mango;
    const int leaf=plum?0x774565:mango?0x307e48:0x70a83c;
    const int fruit=plum?0xb58cff:mango?0xffa520:0xe32d24;
    const double height=plum?255:mango?390:290;
    body.Beam({0,0,-32},{0,0,height*.75},mango?25:16,0x704024,8,.65);
    for(int branch=0;branch<7;++branch){
        double angle=branch*2.4;
        double span=plum?52:mango?113:84;
        V tip=radial(angle,span,height+branch*(plum?18:8));
        body.Beam({0,0,height*.43},tip,10,0x74452b,6,.45);
        body.Crown(tip,{span+9,span+9,plum?82.:mango?110.:67.},leaf+branch*0x020300,8);
        for(int n=0;n<3;++n){
            V stem=tip+radial(angle+.7*(n-1),span*.81,plum?-58:mango?-76:-46);
            produce.Crown(stem,{10,10,mango?18.:11.},fruit,6);
        }
    }
}
}
