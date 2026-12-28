#pragma once
#include <cmath>
#include <algorithm>

namespace Coast
{
// Metres. The old quay opens east into a tidal inlet. The pass follows the
// western watershed and descends to the northern fishing hamlet.
inline double Ease(double a,double b,double x)
{
    double t=std::clamp((x-a)/(b-a),0.,1.);
    return t*t*(3.-2.*t);
}
inline double Ridge(double x){return 270*std::sin(x*.004)*Ease(15,300,-x);}
inline double Strand(double y){return -160*std::sin(y*.006)*Ease(25,310,y);}
inline double Fork(double x){return 1160.+180.*std::sin(.006*x);}
inline double Trail(double x,double y)
{
    return std::min({std::hypot(y-Ridge(x),std::max(0.,x)),
           std::hypot(x-Strand(y),std::min(0.,y)),
           std::hypot(y-Fork(x),std::max(0.,x)),
           std::hypot(x+1160.,y-std::clamp(y,Ridge(-1160.),Fork(-1160.)))});
}
namespace Orchard {
    constexpr double Row=1098., End=-130.;
    constexpr double TreeX(int n){return -74.-8.*n;}
    constexpr double TreeY(int n){return Row+4.6+.5*std::sin(1.73*n);}
    inline bool Reserve(double x,double y){
        return x>=End-8 && x<=-63 && std::abs(y-Row)<12.;
    }
    inline bool Visit(double x,double y){
        return x>=End-5 && x<=-68 && std::abs(y-Row)<8.;
    }
}
namespace WatchCourt {
    constexpr double West=-8.,East=7.,Walk=-7.,Vigil=-10.;
    // Metres from the centre of the yard. The narrow western spur stops
    // between the offerings. The wider approach curves round Sen's post.
    inline double Approach(double t){return -.86*std::sin(t*3.141592653589793);}
    inline double Tread(double x,double y){
        const double cross=std::hypot(x-std::clamp(x,West,East),y-Walk);
        const double spur=std::hypot(x-West,y-std::clamp(y,Vigil,Walk));
        const double t=std::clamp(y/Walk,0.,1.);
        const double entry=std::hypot(x-Approach(t),y-t*Walk);
        return std::min({cross*1.52,spur*2.34,entry*1.19});
    }
}
inline double RoadCoverage(double x,double y){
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
    // Narrow worn tread climbing to the last tree.
    if(x>=Orchard::End-3 && x<-45 && std::abs(y-Orchard::Row)<4){
        const double aisle=std::hypot(x-std::clamp(x,Orchard::End+1.,Strand(Orchard::Row)),y-Orchard::Row);
        d=std::min(d,aisle*1.93);
    }
    if(std::abs(x+1160.)<14. && std::abs(y-Ridge(-1160.))<15.)
        d=std::min(d,WatchCourt::Tread(x+1160.,y-Ridge(-1160.)));
    if(d>5.) return 0.;
    // Worn shoulders, widened at the two keeper yards.
    const double yard=1.-Ease(1.,6.,std::hypot(x+1160.,std::min(std::abs(y-Ridge(-1160.)),std::abs(y-Fork(-1160.)))));
    const double edge=d-.15*std::sin(x*1.29+y*.83)-.17*std::cos(y*.44-x*.62)-yard;
    return .66*(1-Ease(1.45,2.45,edge))+.34*(1-Ease(1.,3.75,edge));
}
inline double Height(double x,double y)
{
    double radius=std::hypot(x,y);
    double reach=radius+85*std::sin(.007*x+.003*y)+60*std::cos(.008*y-.002*x);
    double pass=Ease(10,1120,-x);
    double ridge=pass*(186+45*std::sin(.005*y)+24*std::cos(.006*x));
    double hills=44+18*std::sin(x*.011+y*.006)+11*std::cos(y*.023)+6*std::sin(.033*x-.014*y)+2*std::sin(.115*x+.085*y);
    double road=Ease(6,112,Trail(x,y));
    double valley=13+8*std::sin(.009*y);
    double land=(ridge+valley+hills*road)*Ease(36,260,radius);
    double inlet=Ease(24,92,x)*Ease(495,120,std::abs(y-120*std::sin(.006*x)*Ease(150,500,x)));
    return (land+18)*(1-Ease(1580,1950,reach))*(1-inlet)-18;
}
struct Sky
{
    double Hour,Light,Storm,Mist;
};
inline Sky Climate(double seconds)
{
    double hour=std::fmod(8.+seconds/120.,24.);
    double light=std::sin((hour-6.)*3.141592653589793/12.);
    double phase=seconds*(6.283185307179586/2880.);
    double cloud=std::sin(phase*4-1.5)+.28*std::sin(phase*11);
    return {hour,light,Ease(.08,.92,cloud),Ease(.15,.89,std::cos(phase*5+2.))};
}
}
