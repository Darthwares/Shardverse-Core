#pragma once
#include "Region.h"

namespace Coast {
// All switches between fine and coarse terrain coincide with tile boundaries.
struct SoilTile {
    static constexpr int Span=16;
    double X,Y,DX,DY;
    double Nodes[9][9];
    explicit SoilTile(int i,int j):X(i*Span),Y(j*Span),
        DX(X>=-96 && X<96?2:8),DY(Y>=-96 && Y<96?2:8){
        for(int u=0;u<=Span/DX;++u)
            for(int v=0;v<=Span/DY;++v)
                Nodes[u][v]=Height(X+u*DX,Y+v*DY);
    }
    struct Sample { double z,gx,gy; };
    Sample At(double x,double y) const {
        const double a=(x-X)/DX,b=(y-Y)/DY;
        const int i=std::clamp(int(a),0,int(Span/DX)-1),j=std::clamp(int(b),0,int(Span/DY)-1);
        const double u=a-i,v=b-j;
        const double lo=Nodes[i][j],hi=Nodes[i+1][j+1];
        const double mid=u>v?Nodes[i+1][j]:Nodes[i][j+1];
        return {lo*(1-std::max(u,v))+hi*std::min(u,v)+mid*std::abs(u-v),
                (u>v?mid-lo:hi-mid)/DX,(u>v?hi-mid:mid-lo)/DY};
    }
};
}
