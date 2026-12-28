#pragma once
#include "Region.h"
#include <array>
#include <queue>
#include <vector>

// All positions and costs are in metres. The four roads form a circuit with
// short spurs to the market and the net yard. Precompute routes from each
// keeper so late arrivals can pick up a shared quest from anywhere.
namespace Coast {
enum class Road { Gate, Turn, Strand, Register, High, Ridge, Yard };
struct Sign { double x,y; Road road; };
class Directions {
    struct Junction {
        Sign point;
        std::vector<int> links;
        std::array<int,3> next{-1,-1,-1};
        std::array<double,3> cost{1e9,1e9,1e9};
    };
    std::vector<Junction> nodes;
    void link(int a,int b){
        nodes[a].links.push_back(b);
        nodes[b].links.push_back(a);
    }
    int add(int previous,double x,double y,Road road){
        int i=int(nodes.size());
        nodes.push_back({{x,y,road},{}});
        if(previous>=0) link(previous,i);
        return i;
    }
    void solve(int stage,int target){
        using Entry=std::pair<double,int>;
        std::priority_queue<Entry,std::vector<Entry>,std::greater<Entry>> todo;
        nodes[target].cost[stage]=0;
        todo.emplace(0.,target);
        while(!todo.empty()){
            auto [cost,i]=todo.top();
            todo.pop();
            if(cost>nodes[i].cost[stage]) continue;
            auto a=nodes[i].point;
            for(int j:nodes[i].links){
                auto b=nodes[j].point;
                double d=cost+std::hypot(a.x-b.x,a.y-b.y);
                if(d>=nodes[j].cost[stage]) continue;
                nodes[j].cost[stage]=d;
                nodes[j].next[stage]=i;
                todo.emplace(d,j);
            }
        }
    }
public:
    Directions(){
        const int gate=add(-1,-31.5,0,Road::Gate);
        int i=gate;
        for(int y=3;y<=39;y+=3) i=add(i,-31.5,y,Road::Turn);
        i=add(i,-25.,43.,Road::Strand);
        i=add(i,-19,47.5,Road::Strand);
        for(int j=1;j<5;j++) i=add(i,-19+(19+Strand(56))*j/5.,47.5+8.5*j/5.,Road::Strand);
        for(int y=56;y<=1104;y+=4) i=add(i,Strand(y),y,Road::Strand);
        const int fork=i;
        for(int y=1108;y<=1160;y+=4) i=add(i,Strand(y),y,Road::Yard);
        const int nets=i;
        i=fork;
        for(int x=-56;x>=-1160;x-=4) i=add(i,x,Fork(x),Road::Register);
        const int beds=i;
        for(double y=Fork(-1160)-4;y>Ridge(-1160)+2;y-=4) i=add(i,-1160,y,Road::High);
        const int tower=i=add(i,-1160,Ridge(-1160),Road::High);
        for(int x=-1156;x<=-36;x+=4) i=add(i,x,Ridge(x),Road::Ridge);
        link(i,gate);
        solve(0,nets);
        solve(1,beds);
        solve(2,tower);
    }
    Sign toward(double x,double y,int stage) const {
        if(stage<0 || stage>=3) return {x,y,Road::Gate};
        // The nearest open exit from the market lies west, even if the
        // player is standing directly behind a building on the north bank.
        if(x>-29 && y>-30 && y<24) return nodes.front().point;
        int best=0;
        double r=1e30;
        for(int i=0;i<int(nodes.size());++i){
            const Sign p=nodes[i].point;
            const double d=(p.x-x)*(p.x-x)+(p.y-y)*(p.y-y);
            if(d<r){ best=i; r=d; }
        }
        while(nodes[best].next[stage]>=0){
            const Sign p=nodes[best].point;
            const bool corner=std::hypot(p.x+54,p.y-1104)<22 || std::hypot(p.x+1160,p.y-Ridge(-1160))<22 || std::hypot(p.x+1160,p.y-Fork(-1160))<22 || (p.y<80 && p.x>-45);
            if(std::hypot(p.x-x,p.y-y)>=(corner?3.5:12.)) break;
            best=nodes[best].next[stage];
        }
        return nodes[best].point;
    }
};
}
