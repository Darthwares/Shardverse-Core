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
    {0,3,WatchCourt::West,WatchCourt::Walk,WatchCourt::East,WatchCourt::Walk, 2,1.45}
};
struct Visit {
    double x,y,turn,metres,speed;
    bool walking,lit;
};
inline Visit Watch(const Round& r,double seconds,int signals,double opened=-1.){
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
    // Nessa steps off the main patrol to inspect her winding gear. Begin
    // only at a fresh pause so a beacon can never move her mid-stride.
    const double job=part-leg;
    if(r.site==1 && signals>0 && !back && job>=0. && job<9. &&
       (opened<0. || seconds-job>=opened)){
        const double out=std::clamp(job-.9,0.,1.4);
        const double home=std::clamp(job-6.7,0.,1.4);
        const double angle=-90.*Ease(0.,.9,job)+90.*Ease(2.3,3.2,job)
            +90.*Ease(5.8,6.7,job)-90.*Ease(8.1,9.,job);
        const bool moving=(job>=.9 && job<2.3) || (job>=6.7 && job<8.1);
        return {r.bx+out-home,r.by,angle,job<6.7?out:home,1.,moving,true};
    }
    // Ansel counts the west panes between rounds. The walk takes the
    // same time with the fire out, even if someone lights it mid-stride.
    if(r.site==0 && back && job>=0.){
        constexpr double stride=1.25;
        constexpr double trip=(WatchCourt::Walk-WatchCourt::Vigil)/stride;
        const double out=std::clamp(job-.75,0.,trip);
        const double home=std::clamp(job-5.75,0.,trip);
        const double turn=180.+90.*Ease(0.,.75,job)+180.*Ease(4.35,5.75,job)
            -90.*Ease(5.75+trip,6.5+trip,job);
        const bool moving=(job>=.75 && job<.75+trip) || (job>=5.75 && job<5.75+trip);
        return {r.ax,r.ay-stride*(out-home),turn,stride*(job<5.75?out:home),stride,
                moving,night||sky.Storm>.55||signals>=r.signal};
    }
    const double facing=(back?1.:0.)+Ease(period*.5-wait-1.1,period*.5-wait,part);
    return {r.ax+(r.bx-r.ax)*along,r.ay+(r.by-r.ay)*along,facing*180.,travelled,
            r.speed,part>=0. && part<leg,night||sky.Storm>.55||signals>=r.signal};
}
}
