#pragma once
#include "Region.h"

namespace Coast {
// Local metres for outposts and world metres for the market. A watch lasts
// two game hours. Night rounds leave longer pauses under shelter between trips.
struct Round {
    int site,signal;
    double ax,ay,bx,by,offset,speed;
};
inline constexpr Round Rounds[]={
    {-1,1,-24,-1.45,-5.5,-1.45, 4,1.39},
    {-1,2,2.5,-1.45,11,-1.45, 20,1.26},
    {1,1,6,2,6,8.5, 8,1.10},
    {2,2,-13,-5,-5,1.4, 13,1.17},
    {0,3,-8,-7,7,-7, 2,1.45}
};
struct Visit {
    double x,y,turn,metres,speed;
    bool walking,lit;
};
inline Visit Watch(const Round& r,double seconds,int signals){
    const auto sky=Climate(seconds);
    const bool night=sky.Light<.08;
    // Change frequency only at watch boundaries. No phase jumps while moving.
    const double watch=std::floor(seconds/240.)*240.;
    const auto shift=Climate(watch+120.);
    const double period=shift.Light<.08?80.:shift.Storm>.5?60.:40.;
    const double cycle=std::fmod(seconds-watch,period);
    // Stagger each route inside the slack at the start and end of its cycle.
    const double wait=r.offset*.21;
    const double t=cycle-wait;
    const double length=std::hypot(r.bx-r.ax,r.by-r.ay);
    const double leg=length/r.speed;
    const bool back=t>=period*.5;
    const double part=t-(back?period*.5:0.);
    const double travelled=std::clamp(part*r.speed,0.,length);
    const double along=back?1.-travelled/length:travelled/length;
    const double facing=(back?1.:0.)+Ease(period*.5-wait-1.1,period*.5-wait,part);
    return {r.ax+(r.bx-r.ax)*along,r.ay+(r.by-r.ay)*along,facing*180.,travelled,
            r.speed,part>=0. && part<leg,night||sky.Storm>.55||signals>=r.signal};
}
}
