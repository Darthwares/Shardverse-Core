// Bake signed road coverage in world coordinates. 50 cm per texel.
// clang++ -O3 -std=c++20 Tools/RoadMask.cpp -o /tmp/road && /tmp/road >/tmp/T_LanternRoad.tga
#include "../Source/Shardverse/Region.h"
#include <cstdio>
using namespace Coast;
static double coverage(double x,double y){
    const double spine=std::clamp(y,56.,1514.);
    const double tangent=(Strand(spine+.1)-Strand(spine-.1))*5;
    const double turn=std::clamp((y-39.)/17.,0.,1.);
    const double north=y<56?-31.5+turn*(31.5+Strand(56)):Strand(spine);
    double d=std::hypot((x-north)/std::hypot(1.,y<56?1.6:tangent),y-std::clamp(y,33.,1514.));
    const double fork=std::clamp(x,-1160.,-54.);
    d=std::min(d,std::hypot((y-Fork(fork))/std::hypot(1.,1.08*std::cos(fork*.006)),x-fork));
    const double ridge=std::clamp(x,-1480.,-33.);
    d=std::min(d,std::hypot((y-Ridge(ridge))/std::hypot(1.,5*(Ridge(ridge+.1)-Ridge(ridge-.1))),x-ridge));
    d=std::min(d,std::hypot(x+1160.,y-std::clamp(y,Ridge(-1160.),Fork(-1160.))));
    d=std::min(d,std::hypot(x-std::clamp(x,-33.,-14.),y));
    d=std::min(d,std::hypot(x+31.5,y-std::clamp(y,0.,34.)));
    if(d>5.) return 0.;
    // Worn shoulders, widened at the two keeper yards.
    const double yard=1.-Ease(1.,6.,std::hypot(x+1160.,std::min(std::abs(y-Ridge(-1160.)),std::abs(y-Fork(-1160.)))));
    const double edge=d-.15*std::sin(x*1.29+y*.83)-.17*std::cos(y*.44-x*.62)-yard;
    return .66*(1-Ease(1.45,2.45,edge))+.34*(1-Ease(1.,3.75,edge));
}
int main(){
    constexpr int N=4096;
    const unsigned char header[18]={0,0,3,0,0,0,0,0,0,0,0,0,0,16,0,16,8,32};
    std::fwrite(header,1,18,stdout);
    for(int j=0;j<N;j++){
        unsigned char row[N];
        for(int i=0;i<N;i++) row[i]=std::lround(255*coverage(-1664+(i+.5)*.5,-448+(j+.5)*.5));
        std::fwrite(row,1,N,stdout);
    }
}
