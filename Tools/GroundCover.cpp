// clang++ -O3 -std=c++20 Tools/GroundCover.cpp -o /tmp/cover
// /tmp/cover > /tmp/BellwaterGround/T_Watershed.tga
#include "../Source/Shardverse/Habitat.h"
#include <cstdio>
int main(){
    // Top-left origin, BGR pixels. One texel covers 2 x 2 metres.
    constexpr int side=2048;
    const unsigned char header[18]={0,0,2,0,0,0,0,0,0,0,0,0,0,8,0,8,24,32};
    if(std::fwrite(header,1,18,stdout)!=18) return 1;
    for(int j=0;j<side;++j){
        unsigned char row[side*3];
        for(int i=0;i<side;++i){
            const double x=i*2+1-side,y=j*2+1-side;
            const auto p=Coast::Cover(x,y);
            // Broken turf clings to the ledges. Distort the stone lookup at
            // two smaller scales without extra texture fetches in the game.
            const double fissure=Coast::Vein(x+35,y+11,13);
            const double chip=Coast::Vein(x-37,y,6);
            const double light=std::clamp(p.light+.28*(fissure-.5)+.105*(chip-.5),0.,1.);
            const double turf=Coast::Ease(.44,.78,.65*fissure+.35*chip);
            const double bare=p.rock*(1.-.87*turf);
            row[3*i]=std::lround(light*255);
            // Rock is the last blend, so store the fraction of exposed soil
            // occupied by woodland rather than applying its weight twice.
            row[3*i+1]=std::lround(p.wood/std::max(.000001,1.-bare)*255);
            row[3*i+2]=std::lround(bare*255);
        }
        if(std::fwrite(row,1,sizeof(row),stdout)!=sizeof(row)) return 1;
    }
    return std::fflush(stdout)!=0;
}
