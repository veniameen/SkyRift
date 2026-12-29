// Member functions of Stage. Effects use metres and linear RGB, independent of engine time.
// M_Arc carries additive hairs and sparks. M_FX_Silk carries softer turbulent wakes.
Mesh silk, airLens, mantle, debris;
enum class Mist { Jade, Red, Ash, Breath, Kiln, Sunfall, Count };
struct Emission { Mist kind; V p; float age; };
std::vector<Emission> emitters;
struct Hand { bool valid=false; std::array<V,5> tips{}; V middlePad{}; };
std::array<Hand,4> hands{}; // hero R,L then enemy R,L
static constexpr V sunGold{1.f,.409f,.041f},hotPearl{1.f,.82f,.48f};
static constexpr V jade{.028f,1.f,.72f}, frost{.57f,1.f,.946f}, cinnabar{1,.039f,.013f};
static constexpr V coal{.14f,.001f,.016f}, porcelain{1.f,.61f,.48f};
void particles(Mist kind,V p,float age){
    if(age>=0)emitters.push_back({kind,p,age+.001f});
}
static V ortho(V axis){
    return unit(cross(axis,fabsf(axis.y)<.94f?Y:Z));
}
// Feather foreground ribbons across a fighter's face and upper body. Test
// at the actor's depth so the clearance scales with distance and the lens.
void featherMesh(Mesh& dst,size_t first,V eyes,float minimum,bool additive){
    const V chest=eyes-Y*.49f-u.eye;
    const float depth=dot(chest,u.forward);
    if(depth<.12f)return;
    for(size_t i=first;i<dst.v.size();++i){
        auto& v=dst.v[i];
        V ray=v.p-u.eye;
        const float z=dot(ray,u.forward);
        if(z<.01f||z>depth+.33f)continue;
        V offset=ray*(depth/z)-chest;
        float distance=sq(dot(offset,u.right)/.44f)+sq(dot(offset,u.up)/.91f);
        const float f=lerp(minimum,1.f,sstep(.39f,1.52f,distance));
        if(additive)v.c=v.c*f;
        else v.opacity*=f;
    }
}
void clearSilhouette(size_t first,V eyes,float minimum){
    featherMesh(silk,first,eyes,minimum,false);
}
void clearLight(size_t first,V eyes,float minimum){
    featherMesh(fx,first,eyes,minimum,true);
}
static void joinRows(Mesh& dst,int a,int b,int edges){
    for(int k=0;k<edges;++k){
        dst.tri(a+k,a+k+1,b+k);
        dst.tri(b+k,a+k+1,b+k+1);
    }
}
static void section(Mesh& dst,V p,V x,V y,float r,V color,float h,int sides,float alpha=1){
    for(int k=0;k<=sides;k++){
        const V n=x*cosf(k*tau/sides)+y*sinf(k*tau/sides);
        dst.v.push_back({p+n*r,n,color,h,float(k)/sides,0,alpha});
    }
}
void thread(V a,V b,float ra,float rb,V ca,V cb,float u0=0,float u1=1,int sides=5){
    const V z=unit(b-a),x=ortho(z),y=cross(z,x);
    int base=int(silk.v.size());
    section(silk,a,x,y,ra,ca,u0,sides);
    section(silk,b,x,y,rb,cb,u1,sides);
    joinRows(silk,base,base+sides+1,sides);
}
// Rotate the cross section with the curve, including when a stroke bends away from the view.
template<class Point,class Radius,class Color>
void stroke(int count,Point at,Radius width,Color tint,int sides=5,Mesh* dest=nullptr){
    Mesh& dst=dest?*dest:silk;
    V p=at(0.f),previous=p,axis=ortho(unit(at(1.f/count)-p));
    for(int j=0;j<=count;++j){
        const float h=float(j)/count;
        const V next=j<count?at(float(j+1)/count):p;
        const V tangent=unit(next-previous);
        axis=unit(axis-tangent*dot(tangent,axis));
        if(dot(axis,axis)<.5f)axis=ortho(tangent);
        const int base=int(dst.v.size());
        section(dst,p,axis,cross(tangent,axis),width(h),tint(h),h,sides);
        if(j)joinRows(dst,base-sides-1,base,sides);
        previous=p;p=next;
    }
}
// A few directed splinters pick out silhouettes between the Niagara plumes.
void mote(V p,V direction,float length,float width,V color){
    if(width<.0002f||length<.0003f)return;
    V a=unit(direction),x=ortho(a)*(.5f*width),y=cross(a,x);
    int k=int(silk.v.size());
    silk.v.push_back({p-a*(.71f*length),-a,color*.14f,0,0});
    silk.v.push_back({p+a*(.29f*length),a,color,1,.5f});
    for(int i=0;i<3;i++){
        V q=x*cosf(i*tau/3)+y*sinf(i*tau/3);
        silk.v.push_back({p+q,unit(q),color,.63f,i/3.f});
        silk.tri(k,k+2+i,k+2+(i+1)%3); silk.tri(k+1,k+2+(i+1)%3,k+2+i);
    }
}
// Offset folds of the air around a front. Broken crests travel at unequal speeds.
void wave(V center,V normal,float radius,float width,V color,float phase){
    if(radius<.01f||width<.0001f)return;
    const V n=unit(normal),x=ortho(n),y=cross(n,x);
    auto knot=[&](float a){
        float r=radius+width*(.43f*sinf(9*a+phase)+.28f*sinf(13*a-phase));
        return center+(x*cosf(a)+y*sinf(a))*r+n*(width*.38f*cosf(5*a+phase));
    };
    const float screenRadius=radius/fxPixel(center);
    const int sectors=screenRadius<85.f?32:screenRadius<156.f?40:48;
    stroke(sectors,[&](float h){return knot(h*tau);},[&](float h){return width*(1.12f+.36f*sinf(6*h*tau+phase));},
           [&](float){return color;},4,&airLens);
    for(int j=0;j<7;j++){
        float a=j*tau/7+.22f*phase;
        stroke(7,[&](float h){return knot(a+h*(.33f+.52f*rnd(j+1)));},
            [&](float h){return width*(.015f+.136f*sinf(h*pi));},
            [&](float h){return color*((1-h)*(.85f+.93f*rnd(3*j)));},3);
    }
}
// One output pixel at the authored 1080p reference. This sets the hierarchy
// in the shot, independently of internal resolution and the TSR fraction.
float fxPixel(V p)const{
    return std::max(.03f,dot(p-u.eye,u.forward))/(540.f*std::max(.01f,u.focal));
}
// Broad additive return stretched towards the viewer on the paving.
// The irregular high-frequency glints use the same local dye and angle.
void floorGlint(V p,float width,float depth,V color){
    p=flat(p)+Y*.018f;
    if(len(flat(p))>13.85f||dot(p-u.eye,u.forward)<.48f)return;
    V away=unit(flat(p-u.eye));
    V a=cross(away,Y)*width,b=away*depth;
    fx.quad({p-a-b,{-1,-1,1},color},{p+a-b,{1,-1,1},color},
            {p+a+b,{1,1,1},color},{p-a+b,{-1,1,1},color});
}
// A curved, pleated fringe. UV1.x selects a soft, noise-eroded, narrow HDR vein.
template<class Point,class Span>
void fringe(int count,Point at,Span extent,V color,float fadeOut=1.f){
    for(int i=0;i<=count;i++){
        float h=float(i)/count;
        V p=at(h),w=extent(h);
        V d=unit(at(std::min(1.f,h+.01f))-at(std::max(0.f,h-.01f)));
        V normal=unit(cross(d,w));
        if(len(normal)<.5f)normal=u.forward;
        const int row=int(silk.v.size());
        for(float f:{-1.f,-.29f,.0f,.26f,1.f}){
            float taper=sstep(0,.14f,h)*sstep(1,.8f,h);
            silk.v.push_back({p+w*f+normal*(.19f*f*f*len(w)),normal,color,h,.5f+f*.5f,1.f,taper*lerp(1,fadeOut,h)});
        }
        if(i)joinRows(silk,row-5,row,4);
    }
}
#include "RiftFxLight.inl"
#include "RiftFxRend.inl"
