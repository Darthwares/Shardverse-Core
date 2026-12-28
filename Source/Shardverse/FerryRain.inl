// Shared by the Squall material and native checks. Coordinates in cm.
// Follow a drop upwind. A sample inside the hollow boat implies the
// trajectory crossed the boards overhead, even above the gunwale.
if (abs(Along)>850.f || abs(Across)>460.f || Height>195.f || Height< -1000.f) return 1.f;
float cover=0.f;
for(int index=0;index<5;++index){
    float z=max(Height,-83.f+65.f*index);
    float x=abs(Along+DriftX*(z-Height))/550.f;
    float y=abs(Across+DriftY*(z-Height));
    float taper=1.f-pow(x,2.4f);
    float width=188.f*max(0.f,taper);
    float ratio=y/max(1.f,width);
    float top=193.f*sqrt(max(0.f,1.f-ratio*ratio))-83.f*x*x*x*x;
    float depth=min(width-y,top-z);
    cover=max(cover,depth);
}
return 1.f-min(1.f,cover*.25f);
