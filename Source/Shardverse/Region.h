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
