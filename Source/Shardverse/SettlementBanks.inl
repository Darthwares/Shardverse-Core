// Short beds follow the last bend into each village. Keep the town square,
// the keeper and the central ten metres free for groups and night patrols.
{
    FRandomStream Beds(7683);
    auto Draw=[&](double A,double B){return Beds.FRandRange(A,B);};
    auto Along=[](int Site,double T){
        if(Site==0) return FVector(-1160,Coast::Ridge(-1160)+T,0);
        if(Site==1) return FVector(Coast::Strand(1160-T),1160-T,0);
        return FVector(-1160+T,Coast::Fork(-1160+T),0);
    };
    auto OpenBed=[](int Site,FVector Pos){
        if(FVector::Dist2D(Pos,Outposts[Site])<10.) return false;
        if(Coast::Trail(Pos.X,Pos.Y)<3.1) return false;
        for(const auto& Plot:Plots){
            if(Plot.Site!=Site) continue;
            const FVector Offset=Pos-Outposts[Site]-FVector(Plot.X,Plot.Y,0);
            const FVector Local=FRotator(0,Plot.Yaw,0).UnrotateVector(Offset);
            if(Plot.Entrance==EEntry::House && Local.X>0 && Local.X<9.5 && FMath::Abs(Local.Y-1.)<1.65) return false;
            if(FMath::Abs(Local.X)<Plot.Width*.5+.84 && FMath::Abs(Local.Y)<Plot.Depth*.5+.84) return false;
        }
        return true;
    };
    for(int Site=0;Site<3;++Site){
        for(double Side:{-1.,1.}){
            for(int N=0;N<9;++N){
                const double T=10.+N*3.8+Draw(-1.,1.);
                const FVector Tangent=(Along(Site,T+.2)-Along(Site,T-.2)).GetSafeNormal();
                const FVector Normal=FVector::CrossProduct(Tangent,FVector::UpVector)*Side;
                const FVector Anchor=Along(Site,T)+Normal*Draw(4.4,6.7);
                if(!OpenBed(Site,Anchor)) continue;
                const auto Local=Anchor-Outposts[Site];
                if((N==1 && Side<0) || (N==5 && Side>0))
                    Lantern(Site,Local.X,Local.Y,Site==0?198.:157.);
                Plant(Bush,Ground(Site,Local.X,Local.Y,-.08),Draw(.7,1.14));
                for(int J=0;J<23;++J){
                    const FVector Pos=Anchor+Tangent*Draw(-2.4,2.4)+Normal*Draw(-1.4,2.1);
                    if(!OpenBed(Site,Pos)) continue;
                    const auto Q=Pos-Outposts[Site];
                    const auto P=Ground(Site,Q.X,Q.Y,-.036);
                    if(J%3==0) Plant(Fern,P,Draw(.33,.78));
                    else if(J%3==1) Plant(Site==1?Iris:Poppy,P,Draw(.26,.55));
                    else Plant(Grass,P,Draw(2.1,4.8));
                }
            }
        }
    }
}
