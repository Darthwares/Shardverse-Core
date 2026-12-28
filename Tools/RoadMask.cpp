// Bake stone exposure in world coordinates. 50 cm per texel.
// clang++ -O3 -std=c++20 Tools/RoadMask.cpp -o /tmp/road && /tmp/road >/tmp/T_LanternRoad.tga
#include "../Source/Shardverse/Habitat.h"
#include <cstdio>
using namespace Coast;
// Planting uses the full road reservation. Only the baked surface wears
// through. The wagons keep two winding tracks clear of moss on the high pass.
static double StoneExposure(double x,double y){
    const double bed=RoadCoverage(x,y);
    if(!bed || x>-250.) return bed;
    const double crest=Ridge(-1160.);
    const double pass=Ease(250,480,-x)*(1.-Ease(1310,1440,-x));
    const double branch=std::min(y-crest,Fork(-1160.)-y);
    const double drift=.58*(Vein(x,y,12.)-.5);
    const double lane=branch>6. && std::abs(x+1160.)<6.
        ? std::abs(x+1160.+drift)
        : std::abs((y-Ridge(x))/std::hypot(1.,1.08*std::cos(.004*x))+drift);
    if(lane>=5.) return bed;
    const double yard=Ease(6.,18.,std::hypot(x+1160.,std::min(std::abs(y-crest),std::abs(y-Fork(-1160.)))));
    const double moss=.22+.73*Vein(x,y,7.);
    const double track=Ease(.08,.65,std::abs(lane-.86));
    const double wash=Ease(.55,.89,Vein(x+.7*y,y,1.65));
    return bed*(1.-pass*yard*std::min(.89,moss*track+.45*wash));
}
int main(){
    constexpr int N=4096;
    const unsigned char header[18]={0,0,3,0,0,0,0,0,0,0,0,0,0,16,0,16,8,32};
    std::fwrite(header,1,18,stdout);
    for(int j=0;j<N;j++){
        unsigned char row[N];
        for(int i=0;i<N;i++) row[i]=std::lround(255*StoneExposure(-1664+(i+.5)*.5,-448+(j+.5)*.5));
        std::fwrite(row,1,N,stdout);
    }
}
