// Bake signed road coverage in world coordinates. 50 cm per texel.
// clang++ -O3 -std=c++20 Tools/RoadMask.cpp -o /tmp/road && /tmp/road >/tmp/T_LanternRoad.tga
#include "../Source/Shardverse/Region.h"
#include <cstdio>
using namespace Coast;
int main(){
    constexpr int N=4096;
    const unsigned char header[18]={0,0,3,0,0,0,0,0,0,0,0,0,0,16,0,16,8,32};
    std::fwrite(header,1,18,stdout);
    for(int j=0;j<N;j++){
        unsigned char row[N];
        for(int i=0;i<N;i++) row[i]=std::lround(255*RoadCoverage(-1664+(i+.5)*.5,-448+(j+.5)*.5));
        std::fwrite(row,1,N,stdout);
    }
}
