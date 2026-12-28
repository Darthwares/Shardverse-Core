#pragma once
#include "Region.h"
#include <cstdint>

namespace Coast {
// Stable metre-space field shared by the material bake and the forest pass.
// Jitter the ice-scoured rock bands independently of the woodland margins.
inline double Lattice(int x,int y){
    std::uint32_t n=std::uint32_t(x)*0x1f123bb5u+std::uint32_t(y)*0x5f356495u;
    n^=n>>16; n*=0x7feb352du; n^=n>>15; n*=0x846ca68bu; n^=n>>16;
    return n/4294967295.;
}
inline double Vein(double x,double y,double span){
    x/=span; y/=span;
    const int i=int(std::floor(x)),j=int(std::floor(y));
    const double a=Ease(0,1,x-i),b=Ease(0,1,y-j);
    return (1.-b)*((1.-a)*Lattice(i,j)+a*Lattice(i+1,j))
            +b*((1.-a)*Lattice(i,j+1)+a*Lattice(i+1,j+1));
}
// Trail gives an axis offset. Use a conservative bound on the path
// derivatives so the full rock footprint clears bends and roadside groups.
inline bool OffRoad(double x,double y,double radius){
    return std::hypot(x,y)>radius+82. && Trail(x,y)>2.7*(radius+17.);
}
struct Habitat { double rock,wood,light; };
inline Habitat Cover(double x,double y){
    const double h=Height(x,y);
    const double gx=(Height(x+4,y)-Height(x-4,y))*.125;
    const double gy=(Height(x,y+4)-Height(x,y-4))*.125;
    const double grade=std::hypot(gx,gy);
    const double patch=Vein(x+84,y-51,55)*.61+Vein(x,y,19)*.27+Vein(x,y,6)*.12;
    const double seam=.38*(Vein(x,y,11)-.5)+.25*(Vein(x-9,y+16,4)-.5);
    const double band=.08*std::sin(.39*h+.035*x+seam*3);
    const double land=Ease(-2,3,h)*Ease(32,76,std::hypot(x,y));
    const double rock=land*Ease(.34,.76,grade+seam+band+.12*Ease(110,230,h));
    const double wood=land*(1.-rock)*Ease(.36,.68,patch-.065*gx)*.94;
    return {rock,wood,.2+.8*Vein(x+178,y-47,94)};
}
}
