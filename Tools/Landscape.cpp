// Build the mesh source with the same elevation function used by runtime dressing.
// clang++ -std=c++20 -O2 Tools/Landscape.cpp -o ./bake && ./bake > Region.bin
#include "../Source/Shardverse/Region.h"
#include <cstdio>
#include <vector>
int main(){
    constexpr int side=577;
    auto axis=[](int i){int k=i-side/2;return std::abs(k)<=48 ? k*2 : (k>0?1:-1)*(96+8*(std::abs(k)-48));};
    for(int i=0;i<side;i++)for(int j=0;j<side;j++){
        double x=axis(i), y=axis(j);
        double h=Coast::Height(x,y);
        if(x>=-28 && x<=58 && std::abs(y)<=32) h=std::min(h,-.44);
        float vertex[]={(float)x,(float)h,(float)y};
        std::fwrite(vertex,sizeof(float),3,stdout);
    }
}
