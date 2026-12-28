#include "../Source/Shardverse/TideRules.h"
#include <cassert>
#include "../Source/Shardverse/WestGate.h"
#include "../Source/Shardverse/Habitat.h"
#include "../Source/Shardverse/Region.h"
#include "../Source/Shardverse/SoilTile.h"
#include "../Source/Shardverse/RoadDirections.h"
#include "../Source/Shardverse/WatchSchedule.h"
using namespace Tide;
static float RainAt(float Along,float Across,float Height,float DriftX=0.f,float DriftY=0.f)
{
    using std::max; using std::min; using std::pow; using std::abs; using std::sqrt;
#include "../Source/Shardverse/FerryRain.inl"
}
int main()
{
    assert(RainAt(0,0,175)==0 && RainAt(0,0,207)==1);
    assert(RainAt(500,132,-100)==1 && RainAt(500,15,-100)==0);
    assert(RainAt(0,205,-220,0,-.2f)==0 && RainAt(0,175,-220,0,.2f)==1);
    assert(RainAt(0,0,-220,.18f,.13f)==0 && RainAt(0,400,-220,.18f,.13f)==1);
    // Verify both triangle orientations and both sides of the 2 m / 8 m seams.
    for(int i:{-73,-7,-6,0,5,6,73}) for(int j:{-7,-6,0,5,6,72}){
        const Coast::SoilTile tile(i,j);
        for(int a=0;a<16;++a) for(int b=0;b<16;++b){
            const double x=16*i+a+.27,y=16*j+b+.61;
            const auto sample=tile.At(x,y);
            const double dx=x>=-96 && x<96?2:8,dy=y>=-96 && y<96?2:8;
            const double left=std::floor(x/dx)*dx,bottom=std::floor(y/dy)*dy;
            auto check=[&](double u,double v){
                const double plane=sample.z+sample.gx*(u-x)+sample.gy*(v-y);
                assert(std::abs(plane-Coast::Height(u,v))<1e-8);
            };
            check(left,bottom);
            check(left+dx,bottom+dy);
            if((x-left)/dx>(y-bottom)/dy) check(left+dx,bottom);
            else check(left,bottom+dy);
        }
    }
    for(int x=-1150;x<-100;x+=7){
        assert(Coast::RoadCoverage(x,Coast::Ridge(x))>.99);
        assert(Coast::RoadCoverage(x,Coast::Fork(x))>.99);
    }
    for(int i=0;i<7;++i){
        const double x=Coast::Orchard::TreeX(i);
        const double y=Coast::Orchard::TreeY(i);
        for(double offset:{y-Coast::Orchard::Row,Coast::Orchard::Row-y}){
            assert(Coast::Orchard::Visit(x,Coast::Orchard::Row+offset));
            assert(Coast::RoadCoverage(x,Coast::Orchard::Row+offset)==0.);
        }
    }
    for(double x=Coast::Orchard::End+1.;x<=Coast::Strand(Coast::Orchard::Row);x+=.25)
        assert(Coast::RoadCoverage(x,Coast::Orchard::Row)>.99);
    int wood=0,rock=0,meadow=0;
    for(int x=-1400;x<=1400;x+=25) for(int y=-1400;y<=1400;y+=25){
        const auto p=Coast::Cover(x,y);
        assert(p.rock>=0 && p.wood>=0 && p.rock+p.wood<=1.000001);
        assert(p.light>=.2 && p.light<=1.);
        if(std::hypot(x,y)<32 || Coast::Height(x,y)<=-2)
            assert(p.rock==0 && p.wood==0);
        else if(p.rock>.55) ++rock;
        else if(p.wood>.55) ++wood;
        else ++meadow;
    }
    assert(wood>500 && rock>500 && meadow>500);
    int empty=0, lights=0;
    for(int row=0;row<3;++row){
        assert(Gate::Inside(Gate::Rows[row],0));
        for(int k=-2;k<=2;++k){
            assert(Gate::Center(k)-Gate::LanternHeight*.5>295.);
            assert(Gate::Center(k)==Gate::Center(-k));
            if(Gate::Lost(row,k)) ++empty;
            else ++lights;
        }
    }
    assert(empty==1 && lights==14 && Gate::Lost(2,0));
    for(const auto& route:Coast::Rounds){
        auto previous=Coast::Watch(route,0.,0);
        bool dayOff=false,nightLit=false;
        int departures=0;
        for(int n=1;n<=2880*20;n++){
            const double time=n*.05;
            const auto v=Coast::Watch(route,time,0);
            const auto sky=Coast::Climate(time);
            assert(std::hypot(v.x-previous.x,v.y-previous.y)<=route.speed*.05+.00001);
            assert(std::abs(std::remainder(v.turn-previous.turn,360.))<13.);
            if(sky.Light<-.1){ assert(v.lit); nightLit=true; }
            dayOff|=sky.Light>.6 && !v.lit;
            if(v.walking && !previous.walking) ++departures;
            const auto answered=Coast::Watch(route,time,route.signal);
            assert(answered.lit && answered.y==v.y);
            if(route.site!=1) assert(answered.x==v.x);
            else {
                auto prior=Coast::Watch(route,time-.05,1);
                assert(std::hypot(answered.x-prior.x,answered.y-prior.y)<=.05501);
                assert(std::abs(std::remainder(answered.turn-prior.turn,360.))<13.);
                assert(answered.x>=6. && answered.x<=7.401);
            }
            previous=v;
        }
        const int legs=route.site==0?4:2;
        assert(dayOff && nightLit && departures>=36*legs && departures<=72*legs);
    }
    const auto& ansel=Coast::Rounds[4];
    assert(ansel.site==0);
    int visits=0;
    bool atGlass=false;
    for(int n=0;n<2880*20;++n){
        auto v=Coast::Watch(ansel,n*.05,3);
        const bool here=v.y<Coast::WatchCourt::Vigil+.01 && !v.walking;
        if(here && !atGlass) ++visits;
        atGlass=here;
        assert(v.y>=Coast::WatchCourt::Vigil && v.y<=Coast::WatchCourt::Walk);
        assert(Coast::RoadCoverage(-1160+v.x,Coast::Ridge(-1160.)+v.y)>.99);
    }
    assert(visits>=36 && visits<=72);
    const auto& nessa=Coast::Rounds[2];
    assert(Coast::Watch(nessa,12,0).x==6.);
    assert(Coast::Watch(nessa,12,1,11).x==6.);
    assert(std::abs(Coast::Watch(nessa,12,1,6).x-7.4)<.001);
    const Coast::Directions directions;
    // Rejoining in the market or at an earlier keeper must lead to the
    // requested keeper without doubling back at the fork or the west gate.
    const double keepers[][2]={{Coast::Strand(1160)+2.5,1160},{-1157.5,Coast::Fork(-1160)},{-1157.5,Coast::Ridge(-1160)}};
    for(int i=0;i<3;i++){
        assert(directions.toward(0,0,i).road==Coast::Road::Gate);
        for(int start=-1;start<i;start++){
            double x=start<0?0:keepers[start][0], y=start<0?0:keepers[start][1];
            int steps=0;
            while(std::hypot(x-keepers[i][0],y-keepers[i][1])>15.5){
                auto next=directions.toward(x,y,i);
                const double length=std::hypot(next.x-x,next.y-y);
                assert(length>0.5 && ++steps<4000);
                x+=(next.x-x)/length;
                y+=(next.y-y)/length;
                if(x< -50 || y>60) assert(Coast::Trail(x,y)<3.);
            }
        }
    }
    for(int index=0;index<=2;index++){
        assert(ValidHistory(3,1,2,1,index) && ValidHistory(3,2,2,3,index));
        assert(ValidHistory(3,2,2,0,index)==(index==0));
        assert(Mend(1,index,255)==(index<2));
        assert(!Mend(1,index,256) && !Mend(0,index,1) && !Mend(3,index,-1));
    }
    assert(!ValidHistory(3,2,2,1,3) && !ValidHistory(3,2,2,1,-1));
    assert(!ValidHistory(2,1,0) && !ValidHistory(3,0,1) && !ValidHistory(3,2,3));
    for(int choice:{1,2}){
        for(int n=0;n<=3;n++){
            assert(ValidHistory(3,choice,2,n));
            assert(LightSignal(choice,2,n,320)==(n<3));
            assert(!LightSignal(choice,2,n,321) && !LightSignal(choice,1,n,0));
        }
        assert(!ValidHistory(3,choice,1,1) && !ValidHistory(3,choice,2,4));
        assert(!LightSignal(choice,2,-1,0) && !LightSignal(choice,2,1,-1));
        assert(ValidHistory(3,choice,2) && ReadName(choice,0,320));
        assert(!ReadName(choice,1,321) && !ReadName(choice,2,0));
    }
    assert(!ReadName(0,0,0));
    assert(Coast::Height(78,0)<-4 && Coast::Height(-1160,Coast::Ridge(-1160))>130);
    assert(Coast::Climate(480).Light>0.99 && Coast::Climate(1920).Light<-.99);
    bool seaFog=false, squall=false;
    for(int second=0;second<2880;second++){
        const auto sky=Coast::Climate(second);
        assert(sky.Hour>=0 && sky.Hour<24);
        assert(std::abs(Coast::Climate(second+2880).Storm-sky.Storm)<1e-6);
        seaFog|=sky.Mist>.95;
        squall|=sky.Storm>.95;
    }
    assert(seaFog && squall);
    auto checkTrail=[](auto route,int length){
        double previous=0;
        for(int i=0;i<=length;i++){
            const double h=route(i);
            assert(h>=-.1 && (i==0 || std::abs(h-previous)<.65));
            previous=h;
        }
    };
    checkTrail([](int i){return Coast::Height(-i,Coast::Ridge(-i));},1160);
    checkTrail([](int i){return Coast::Height(Coast::Strand(i),i);},1160);
    checkTrail([](int i){return Coast::Height(-i,Coast::Fork(-i));},1160);
    checkTrail([](int i){return Coast::Height(-1160,i+Coast::Ridge(-1160));},int(Coast::Fork(-1160)-Coast::Ridge(-1160)));
    int verdict = 0;
    assert(!Decide(4, 2, 20, verdict) && !Decide(4, 3, 501, verdict) && !Decide(6, 3, 100, verdict));
    assert(Decide(5, 3, 150, verdict) && !Decide(4, 3, 150, verdict) && verdict == 2);
    verdict = 0;
    assert(Decide(4, 3, 0, verdict) && verdict == 1);
    for (int p = 0; p < 4; ++p)
        for (int i = 0; i < 4; ++i)
        {
            Clock c;
            int m = 100, h = 50;
            bool friendTarget = Friendly(p, i);
            assert(!c.Cast(p, i, 0, m, h, 0, friendTarget, false));
            assert(!c.Cast(p, i, 0, m, h, 0, !friendTarget, true));
            assert(!c.Cast(p, i, 0, m, h, Book[p][i].Range + 1, friendTarget, true));
            assert(c.Cast(p, i, 0, m, h, 0, friendTarget, true));
            assert((friendTarget ? h > 50 : h < 50) && m == 100 - Book[p][i].Cost);
            assert(!c.Cast(p, i, .99f, m, h, 0, friendTarget, true));
            if (Book[p][i].Cooldown > 1)
                assert(!c.Cast(p, i, 1, m, h, 0, friendTarget, true));
        }
    Clock a, b;
    int m = 100, h = 100, n = 100;
    assert(a.Cast(Blades, 0, 0, m, h, 50, false, true));
    assert(a.Cast(Blades, 1, 1, m, h, 50, false, true) && a.Charge == 1 && h == 67);
    assert(a.Cast(Blades, 3, 2, m, h, 50, false, true) && h == 33 && !a.Charge);
    assert(b.Cast(Rift, 0, 0, n, h, 50, false, true, false) && b.Charge == 1);
    assert(b.Cast(Rift, 1, 1, n, h, 50, false, true) && !h);
    assert(!a.Cast(Blades, 0, 4, m, h, 0, false, true));
    h = 100;
    assert(b.Cast(Rift, 0, 2, n, h, 50, false, true));
    assert(b.Cast(Rift, 1, 4, n, h, 50, false, true, false) && h == 74);
    Clock g, v;
    assert(g.Cast(Grove, 0, 0, m, h, 10, false, true) && g.Root == 2);
    assert(g.Cast(Grove, 0, 1, m, h, 10, false, true) && g.LinkHeal == 9);
    assert(g.Cast(Grove, 0, 2, m, h, 10, false, true) && !g.Charge && h == 17);
    assert(v.Cast(Veil, 0, 0, n, h, 20, false, true) && v.LinkHeal == 6);
    assert(v.Cast(Veil, 2, 1, n, h, 10, true, true) && h == 34 && !v.Charge);
    h = 99;
    assert(v.Cast(Veil, 3, 3, n, h, 0, true, true) && h == 100);
    assert(!v.Cast(Veil, 2, 4, n, h, 0, true, true));
    n = 0;
    assert(!v.Cast(Veil, 1, 6, n, h, 0, false, true));
}
