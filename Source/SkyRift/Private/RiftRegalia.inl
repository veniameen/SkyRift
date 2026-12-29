// Bind-space ornaments. All measurements are cm in the cast's +Y forward frame.
// The actor owns the registered primitives and they retain their MIDs. A fighter
// refreshes just the illumination and the long free ends during combat.
#include "ProceduralMeshComponent.h"
#include "Components/RectLightComponent.h"

namespace RiftFiligree
{
#include "RiftRelief.inl"

using V=FVector;
using C=FLinearColor;
using P=FVector2D;

static double Relief(bool Boss,double X,double Z)
{
    const auto* Table=Boss?BossBrow:HeroBrow;
    const double U=FMath::Clamp(FMath::Abs(X)*2.,0.,12.);
    const double W=FMath::Clamp(Z*2.+8.,0.,22.);
    const int I=FMath::Min(11,int(U)),J=FMath::Min(21,int(W));
    auto Row=[&](int R){return FMath::Lerp(Table[R][I],Table[R][I+1],U-I);};
    return FMath::Lerp(Row(J),Row(J+1),W-J);
}

template<class T> static T Curve(T A,T B,T D,T E,double T0)
{
    const double R=1.-T0;
    return A*(R*R*R)+B*(3.*T0*R*R)+D*(3.*T0*T0*R)+E*(T0*T0*T0);
}

// A shared section per finish, no separate scene primitives for individual lines.
struct Sheet
{
    TArray<V> Positions,Normals;
    TArray<P> Finish,Detail;
    TArray<C> Colours;
    TArray<int32> Faces;
    int Add(V Pos,V Normal,C Colour,P UV,P UV1)
    {
        Normals.Add(Normal); Finish.Add(UV); Detail.Add(UV1); Colours.Add(Colour);
        return Positions.Add(Pos);
    }
    void Join(int K,int Step)
    {
        Faces.Append({K-Step-1,K-Step,K,K-Step-1,K,K-1});
    }
    void Submit(UProceduralMeshComponent* Component,int Section)
    {
        if (!Faces.IsEmpty())
            Component->CreateMeshSection_LinearColor(Section,Positions,Faces,Normals,Finish,Detail,{},{},Colours,{},false,false);
    }

    // M_Arc interpolates soft width in UV0.x and linear radiance in UV1.y.
    // Taper both radiance and width so the ends die into the lit surface.
    template<class Path>
    void Brush(Path Line,double Width,C Colour,double Energy,int Steps=24,V Axis=V::RightVector,double Shape=.82)
    {
        for(int I=0;I<=Steps;I++)
        {
            const double T=double(I)/Steps;
            const V At=Line(T);
            const V Dir=(Line(FMath::Min(1.,T+.002))-Line(FMath::Max(0.,T-.002))).GetSafeNormal();
            const V Across=V::CrossProduct(Axis,Dir).GetSafeNormal();
            const double Scale=FMath::Pow(FMath::Max(.0001,FMath::Sin(UE_DOUBLE_PI*T)),Shape);
            for(int J=-1;J<=1;J++)
            {
                const int K=Add(At+Across*(J*Width*Scale),Axis,Colour,P(J,0),P(0,Energy*(.075+.925*FMath::Sqrt(Scale))));
                if(I && J>-1) Join(K,3);
            }
        }
    }

    // Tapered ridged leaf or folded blade. The beveled ridge reflects the key
    // and a thin foil along each side catches the opposing rim.
    template<class Path>
    void Blade(Path Line,double Width,double Camber,C Edge,C Inlay,double Light,V Axis,int Steps=23)
    {
        constexpr double Cut[]={-1.,-.83,-.69,-.18,.0,.15,.68,.85,1.};
        constexpr double Rise[]={0.,.45,.28,.78,1.,.80,.24,.46,0.};
        constexpr double Slope[]={-2.,-.3,.2,-.55,0.,.55,-.2,.3,2.};
        for(int I=0;I<=Steps;I++)
        {
            const double T=double(I)/Steps;
            const V At=Line(T),Dir=(Line(FMath::Min(1.,T+.003))-Line(FMath::Max(0.,T-.003))).GetSafeNormal();
            const V Across=V::CrossProduct(Axis,Dir).GetSafeNormal();
            const V Up=V::CrossProduct(Dir,Across);
            const double S=.002+FMath::Pow(FMath::Sin(UE_DOUBLE_PI*(.15+.85*T)),.84)*(1.-.4*T);
            for(int J=0;J<9;J++)
            {
                const bool bTrim=J<2||J>6||J==4;
                const V N=(Up+Across*Slope[J]).GetSafeNormal();
                int K=Add(At+(Across*(Width*Cut[J])+Up*(Camber*Rise[J]))*S,N,bTrim?Edge:Inlay,
                            P(bTrim?.81:.37,bTrim?.26:.34),P(bTrim?Light:.025,1));
                if(I && J) Join(K,9);
            }
        }
    }
};

// Fitted to the four corneas of the final FBX meshes over a UV radius of .18.
// The neutral cornea needs 0.024 cm of clearance. The hero's lower lid fit
// also pulls the lower cornea forward. Ease the pigment out over that arc.
static void Iris(Sheet& Arc,bool Boss,int Sign,bool Awakening=false)
{
    const bool L=Sign>0;
    const V Origin=Boss?(L?V(3.488,10.8078,187.5292):V(-3.517,10.7665,187.5252))
                       :(L?V(3.3943,9.7858,172.7261):V(-3.4246,9.7579,172.7218));
    const double Size=Boss?.157:Awakening?.159:.166;
    constexpr double Radius[]={.30,.385,.42,.49,.56,.63,.74,.83,.872,.91,.94,1.};
    constexpr double Band[]={0.,.055,.46,.12,.19,.075,.15,.29,.45,.22,.025,0.};
    constexpr int N=128, M=12;
    FRandomStream Noise(Boss?3471:3863);
    const V Forward=V::RightVector;
    const C Rim=Boss?C(1,.004f,.103f):Awakening?C(1,.393f,.013f):C(1,.456f,.011f);
    const C Hot=Boss?C(1,.17f,.36f):Awakening?C(1,.658f,.034f):C(1,.85f,.082f);
    for(int I=0;I<=N;I++)
    {
        const double A=(I%N)*UE_DOUBLE_TWO_PI/N;
        const double Spike=(I==0||I==N)?.24:FMath::Pow(double(Noise.FRand()),2.8);
        const double Flare=FMath::Pow(FMath::Abs(FMath::Sin(A*4.5)),14.);
        for(int J=0;J<M;J++)
        {
            // Four dark rays meet inside the guardian's pupil. Close the rays
            // before the limbus so the outer iris stays perfectly round.
            const double Star=Boss?.26*FMath::Pow(FMath::Abs(FMath::Cos(2.*A)),12.):0.;
            const double Fovea=Awakening?.341:Star;
            const double R=(Radius[J]+Fovea*(1.-Radius[J]))*Size;
            const double Twist=A+.014*FMath::Sin(A*8.+J*.43)
                +(Boss?0.:.046*FMath::Sin(A*6.+J*1.21+Sign*.82));
            const double U=R*FMath::Cos(Twist),W=R*FMath::Sin(Twist);
            const double Gap=Boss?.024:.036+.112*rift::sstep(.006f,.13f,float(-W));
            const V At=Origin+V(U*(Boss?3.39:3.75)-Sign*.52*R*R,
                Gap-Sign*(Boss?.20:.22)*U+(Boss?.115:.136)*W-(Boss?8.15:8.95)*R*R,
                W*(Boss?3.33:3.69)+R*R*.32);
            const double Burst=Spike*(.26+.74*FMath::Square(FMath::Sin(J*.81+A*7.)))+.17*Flare;
            const float Heat=float(FMath::Clamp(.14+Burst*.76+(J==2?.27:.0),0.,1.));
            const C Tint=Rim*(1.f-Heat)+Hot*Heat;
            // Separate gold inclusions and dark spokes, with a deeper pupil.
            const double Grain=FMath::Square(FMath::Sin(43.*A+J*1.32+Spike*3.4+Sign*.7));
            const double Strength=Band[J]*(Boss?(.72+Burst*4.3):
                (.036+Burst*7.9)*(.095+4.37*Grain*Grain*Grain)*(J<4?.186:1.));
            int K=Arc.Add(At,Forward,Tint,{0,0},{0,Strength});
            if(I && J) Arc.Join(K,M);
        }
    }
}

[[maybe_unused]] static void Seal(Sheet& Arc,bool Boss)
{
    const double Z=Boss?187.4:172.7;
    const C Tip=Boss?C(1,.033f,.02f):C(1,.64f,.135f);
    const C Shade=Boss?C(.91f,.004f,.02f):C(1,.30f,.026f);
    for(int Sign:{-1,1})
    {
        // The lotus is cut from three negative shapes. The guardian has a
        // sharpened fork and fissures below his eyes instead of the petals.
        auto Ink=[&](P A,P B,P D,P E,double W,double Gain,bool bHalo=false)
        {
            auto At=[&](double T)
            {
                P Q=Curve(A,B,D,E,T);
                return V(Sign*Q.X,Relief(Boss,Q.X,Q.Y)+(Q.Y<0?.299:.184),Z+Q.Y);
            };
            Arc.Brush(At,W*(A.Y<0?1.57:1.05),Tip,Gain);
            if(bHalo)Arc.Brush(At,W*4.15,Shade,Gain*.15);
        };
        if(!Boss)
        {
            // A central flame inside a cut crystal with an open centre.
            // Offset the veins between the arches, like beaten gold leaf.
            Ink({.0,1.76},{.11,2.14},{.17,2.25},{.0,2.77},.115,.76,true);
            Ink({0,2.57},{.015,2.91},{.13,3.04},{0,3.40},.041,.89);
            Ink({0,3.43},{.12,3.89},{.24,3.78},{0,4.18},.077,1.04,true);
            Ink({.18,1.55},{.84,2.46},{.58,2.95},{.32,3.36},.054,.76);
            Ink({.44,2.76},{.82,3.43},{.40,3.88},{.79,4.62},.067,.89,true);
            Ink({.73,2.87},{.81,3.33},{1.17,3.43},{1.19,3.99},.066,.80);
            Ink({.83,2.21},{1.66,1.88},{1.66,2.39},{2.47,2.76},.039,.78);
            Ink({1.08,2.55},{1.67,2.95},{1.43,3.48},{2.38,4.12},.046,.65);
            Ink({1.62,2.59},{2.62,3.96},{2.83,3.36},{3.80,4.04},.042,.71);
            Ink({2.27,2.39},{3.90,2.16},{4.24,2.79},{5.06,2.62},.038,.62);
            Ink({0,1.25},{.24,2.07},{1.15,2.65},{0,3.54},.125,.98,true);
            Ink({0,1.43},{.11,2.17},{.47,2.30},{.04,2.92},.056,.78);
            Ink({.08,1.55},{1.26,2.86},{1.13,1.34},{2.92,3.36},.122,.99,true);
            Ink({.74,2.08},{1.24,2.16},{.65,3.17},{1.96,3.94},.127,1.);
            Ink({.92,2.31},{1.52,2.22},{1.66,3.34},{2.43,3.30},.055,.66);
            Ink({1.65,2.24},{2.13,2.86},{4.01,2.48},{4.81,3.70},.076,.78,true);
            Ink({2.56,2.66},{3.29,3.53},{4.36,3.11},{4.33,4.39},.058,.62);
            Ink({2.75,2.73},{3.69,2.65},{4.75,2.26},{5.61,3.10},.056,.76);
            Ink({.26,1.21},{.63,1.63},{.78,1.63},{1.25,1.75},.048,.82);
            Ink({.24,2.0},{1.31,1.25},{2.54,1.84},{1.74,2.64},.054,.76);
            Ink({1.74,2.64},{1.39,2.97},{1.17,2.43},{1.73,2.16},.075,.94);
            Ink({4.6,-1.23},{3.56,-1.24},{4.14,-2.14},{3.12,-2.26},.069,.96,true);
            Ink({5.14,-1.71},{4.01,-1.57},{4.71,-2.95},{3.94,-2.65},.095,.92);
            Ink({5.49,-2.14},{4.89,-3.22},{4.17,-2.54},{3.85,-3.59},.081,.91,true);
            // Paired curls leave an open centre on each side of the lotus.
            Ink({.0,.07},{.19,.67},{-.23,.98},{.0,1.38},.069,.86,true);
            Ink({.07,.95},{.62,1.58},{1.26,.78},{1.14,2.14},.052,.96);
            Ink({1.21,1.56},{2.67,1.79},{3.29,3.06},{2.07,3.25},.063,1.05);
            Ink({2.07,3.25},{1.35,3.19},{1.81,2.34},{2.27,2.86},.061,1.);
            Ink({1.77,1.24},{3.58,1.48},{4.26,3.01},{2.42,3.65},.043,1.);
            Ink({2.22,1.32},{3.29,1.44},{4.01,2.12},{4.99,2.11},.041,.91);
            Ink({1.46,3.43},{1.54,4.18},{2.71,3.6},{2.77,4.21},.039,1.);
            Ink({3.37,2.48},{3.66,3.18},{4.59,2.81},{4.19,2.59},.052,.88);
            Ink({4.03,-.83},{4.52,-1.62},{5.51,-.61},{5.22,-2.36},.05,.80,true);
            Ink({4.58,-1.19},{4.42,-1.83},{5.48,-2.00},{4.55,-3.14},.074,.89,true);
            Ink({4.78,-1.77},{4.07,-2.13},{4.29,-2.86},{3.73,-3.26},.036,.63);
        }
        else
        {
            Ink({.17,1.49},{.53,2.13},{1.50,2.80},{1.66,3.57},.089,.82);
            Ink({.1,2.44},{.73,3.18},{.22,3.62},{.84,4.65},.095,.84,true);
            Ink({.0,2.93},{.19,3.36},{.21,3.98},{.0,4.64},.092,1.02);
            Ink({1.39,2.54},{2.69,2.46},{3.41,3.66},{4.77,3.30},.053,.66);
            Ink({0,1.13},{.26,1.58},{.54,2.55},{1.29,3.50},.162,.94,true);
            Ink({.09,1.26},{.71,2.60},{2.15,2.01},{2.91,3.66},.156,.94,true);
            Ink({.57,2.01},{1.87,2.10},{1.57,3.47},{2.12,3.88},.077,.68);
            Ink({.08,2.2},{.44,2.66},{.05,3.16},{0,3.75},.133,1.);
            Ink({2.12,2.77},{3.54,2.67},{3.52,3.18},{5.91,3.92},.075,.74);
            Ink({3.06,-.93},{3.42,-1.81},{4.33,-1.48},{3.52,-2.71},.064,.72);
            Ink({3.41,-1.58},{4.11,-2.11},{3.05,-2.5},{3.3,-3.56},.092,.94);
            Ink({3.58,-2.14},{4.56,-2.09},{4.72,-2.95},{5.11,-3.53},.041,.71);
            Ink({3.89,-.64},{4.27,-1.68},{5.66,-1.48},{4.91,-2.91},.087,1.,true);
            Ink({4.29,-1.14},{4.35,-1.97},{3.76,-1.96},{4.23,-3.71},.062,.76);
            Ink({4.85,-1.53},{5.37,-1.34},{5.57,-1.64},{5.94,-1.52},.048,.65);
        }
        FRandomStream Dust(Sign>0?317:1267);
        for(int J=0;J<27;J++)
        {
            const double X=Dust.FRandRange(.04f,4.67f);
            const double H=2.61+.135*X+.27*FMath::Sin(X*3.)+Dust.FRandRange(-.21f,.54f);
            const double W=Dust.FRandRange(.055f,.50f);
            auto Ray=[&](double T)
            {
                const double U=X+T*W;
                const double Y=H+T*W*(1.81-.24*X);
                return V(U*Sign,Relief(Boss,U,Y)+.20,Z+Y);
            };
            Arc.Brush(Ray,J%3?.015:.023,Tip,J%3?.44:.68,7);
        }

    }
}

#include "RiftInkSeal.inl"
#include "RiftPearlSeal.inl"
#include "RiftFighterLocks.inl"
#include "RiftInkGroom.inl"
#include "RiftCuirass.inl"
#include "RiftInkTorso.inl"
#include "RiftPearlTorso.inl"
#include "RiftInkPauldrons.inl"
#include "RiftInkGirdle.inl"
#include "RiftPearlBracer.inl"
#include "RiftGuardArmor.inl"
#if __has_include("RiftPearlSleeveGrid.inl")
#include "RiftPearlSleeve.inl"
#endif
#include "RiftInkBoots.inl"
#include "RiftInkHem.inl"

#include "RiftDiadem.inl"
#include "RiftGuardSeal.inl"

// Long free wisps complement the skinned and physically driven ponytail.
// These are fine translucent threads only, animated as an inextensible fan
// around the pin. The wind drives each fan with its own weight and phase.
static void Plume(Sheet& Light,bool Boss,int Sign)
{
    FRandomStream Noise(Sign>0?5701:2470);
    for(int J=0;J<28;J++)
    {
        const double Group=double(J%4)/3.;
        const double Spread=Noise.FRandRange(-1.f,1.f);
        const double Reach=Noise.FRandRange(.81f,1.19f);
        const double Phase=Noise.FRand()*UE_DOUBLE_PI;
        const double Fall=Noise.FRandRange(-4.f,5.f);
        const double Bend=Noise.FRandRange(-3.2f,2.4f);
        const double Curl=Noise.FRandRange(-3.8f,4.7f);
        // The major guide follows a cubic profile. Fine fibres stay close
        // at the root and separate late. No sharp mirrored bends in profile.
        auto Strand=[&](double T)
        {
            const double Wave=FMath::Sin(7.7*T+Phase)*T;
            const double X=5.1+Group*1.6+Spread*.48;
            const V At=Boss ?
                Curve(V(X,0.,-.7),V(11.6+Group*3.,-4.,-2.7+Group*3.3),
                      V(18.1+Group*8.4,-13.,1.+Group*13.4),
                      V((28.4+Group*14.1)*Reach,-38.7*Reach,5.6+Group*15.1),T) :
                Curve(V(X,.6,1.),V(8.9+Group*1.9,-8.+Bend,-2.+Group*1.3+Fall),
                      V(10.5+Group*6.5+Bend,-20.+Fall,-15.4+Group*8.6+Fall),
                      V((10.4+Group*10.1)*Reach+Curl,-41.*Reach,-47.3*Reach+Group*10.7+Fall),T);
            const double Wavelet=Boss?0.:T*(Bend*FMath::Sin(T*6.+Group*2.)+Curl*FMath::Sin(T*5.2+Phase)*.48);
            return V(Sign*(At.X+.84*Wave+Spread*T*2.5+Wavelet),At.Y+Spread*T,
                     At.Z+T*(Spread*3.+1.97*FMath::Sin(T*6.4+Group*4.8))+.58*Wave);
        };
        const C Colour=Boss?(J%3?C(1,.044f,.017f):C(1,.135f,.051f)) :
                          (J%3?C(1,.765f,.47f):C(1,.974f,.85f));
        const V Plane(0,.91,.41);
        Light.Brush(Strand,J%3?.08:.22,Colour,J%3?.067:.043,42,Plane);
        if(J<8)Light.Brush(Strand,1.02+Group*.93,Colour,.034,38,Plane);
    }
    // A soft edge on each temple with fine flyaways at the parting.
    for(int J=0;J<19;J++)
    {
        const double K=Noise.FRandRange(-.49f,.65f);
        const double H=Noise.FRandRange(1.31f,2.68f);
        const double Lean=Noise.FRandRange(-.28f,1.25f);
        auto Lock=[&](double T)
        {
            const V At=Curve(V(3.43+K,12.41+(Boss?1.06:.0),H+1.6),
                             V(6.6+K,12.9+(Boss?1.1:.0),H+1.2),
                             V(6.12+Lean,13.21,-4.75+H),V(7.71+Lean,12.86,-8.-H*3.),T);
            return V(At.X*Sign,At.Y,At.Z+(Boss?-1.:.0));
        };
        const C Tone=Boss?C(1,.06f,.024f):C(.99f,.85f,.64f);
        Light.Brush(Lock,J%3?.048:.126,Tone,.092,26);
    }
}
}

struct FRiftRegalia
{
#if !UE_BUILD_SHIPPING
    FRiftDirectManny DirectBody;
    RiftFigureStand::FCombatSkin CombatSkin;
#endif
    using V=FVector;
    using C=FLinearColor;
    using MID=UMaterialInstanceDynamic;
    using Mesh=UProceduralMeshComponent;
    TWeakObjectPtr<MID> Eyes,Mark,Fan,Enamel,Gilt;
    TWeakObjectPtr<Mesh> Wisps[2],Diadem,AwakenedSeal,InkLeaf;
    TArray<TWeakObjectPtr<UPrimitiveComponent>> HairTones[2];
    // Keep both colour chains resident across changes of costume. The same
    // facial rig, normal maps and LOD materials remain on the actor.
    TStrongObjectPtr<UTexture2D> FaceTone[2];
    // The baked eye bypasses the pre-bake sclera multiplier. Preserve each
    // eye's own texture so that a restart restores the living eye exactly.
    TArray<TPair<TWeakObjectPtr<MID>, TWeakObjectPtr<UTexture>>> GuardEyes;
    TStrongObjectPtr<UTexture2D> GuardShade;
    FRiftLipFold Lip;
    TArray<TWeakObjectPtr<MID>> Complexion;
    TArray<TWeakObjectPtr<Mesh>> Wardrobe[2];
    struct GuardYoke
    {
        TWeakObjectPtr<Mesh> Plate;
        FTransform Bind;
        TArray<FVector> Lining;
    };
    GuardYoke Yoke[2][2];

    // The inside blade is hinged at the clavicle. Slide out only when a
    // raised arm would put its edge through the temple on an overhead blow.
    void ClearTemple(USkeletalMeshComponent* Skin,bool Flame)
    {
        const FVector Centre=Skin->GetSocketLocation(TEXT("head"));
        for(auto& Bracket:Yoke[int(Flame)])
        {
            if(!Bracket.Plate.IsValid())continue;
            auto* Plate=Bracket.Plate.Get();
            const auto Socket=Skin->GetSocketTransform(Plate->GetAttachSocketName());
            const FVector Local=(Bracket.Bind*Socket).InverseTransformPosition(Centre);
            double Distance2=100.;
            FVector Nearest=Local;
            for(const auto& P:Bracket.Lining)
            {
                const double D=FVector::DistSquared(Local,P);
                if(D<Distance2){Distance2=D;Nearest=P;}
            }
            const double Gap=FMath::Sqrt(Distance2);
            const double Travel=FMath::Clamp(8.81-Gap,0.,4.7);
            const double Ease=rift::sstep(0.f,.75f,float(Travel));
            const auto Step=Bracket.Bind.TransformVector((Nearest-Local).GetSafeNormal()*(Travel*Ease));
            Plate->SetRelativeLocation(Bracket.Bind.GetLocation()+Step);
        }
    }
    TWeakObjectPtr<USkeletalMeshComponent> Torso, Robe;
    TWeakObjectPtr<MID> Tracery;
    TWeakObjectPtr<URectLightComponent> CollarBounce;
    TWeakObjectPtr<URectLightComponent> PearlHeart,PearlReturn;
    // Both looks share the skinned panels. Retain the original material on
    // the mesh asset and reapply the dyes only when the costume changes.
    void DyeSilk(USkeletalMeshComponent* Suit,bool Pale)
    {
        const int32 Fabric=Suit->GetMaterialIndex("Look_Indigo");
        const auto& Slots=Suit->GetSkeletalMeshAsset()->GetMaterials();
        if(!Slots.IsValidIndex(Fabric))return;
        UMaterialInterface* Satin=Slots[Fabric].MaterialInterface;
        if(!Satin)return;
        Accent.Reset();
        for(FName Slot:Suit->GetMaterialSlotNames())
        {
            const int32 Index=Suit->GetMaterialIndex(Slot);
            if(Index<0)continue;
            const bool Panel=Slot=="Look_Celadon"||Slot=="Look_Mist";
            const bool Braid=Slot=="Look_Wave"||Slot=="Look_Cloud";
            const bool Clasp=Slot=="Look_Argent"||Slot=="Look_Moon";
            const bool Leg=Slot=="Look_Indigo",Inside=Slot=="Look_Teal";
            const bool Boot=Slot=="Look_Leather",Toe=Slot=="Look_Steel"||Slot=="Look_Silver";
            if(!(Panel||Braid||Clasp||Leg||Inside||Boot||Toe))continue;
            auto* Dye=Cast<MID>(Suit->GetMaterial(Index));
            if(!Dye)Dye=Suit->CreateDynamicMaterialInstance(Index);
            if(!Dye)continue;
            Dye->ClearParameterValues();
            if(Pale)
            {
                if(Panel)
                {
                    Dye->SetVectorParameterValue(TEXT("Dye"),C(.194f,.084f,.028f));
                    Dye->SetVectorParameterValue(TEXT("Inlay"),C(.895f,.455f,.089f));
                    Dye->SetScalarParameterValue(TEXT("Rough"),.45f);
                    Dye->SetScalarParameterValue(TEXT("Power"),.08f);
                }
                if(Braid||Clasp)
                {
                    Dye->SetVectorParameterValue(TEXT("Inlay"),C(.945f,.565f,.164f));
                    Dye->SetScalarParameterValue(TEXT("Metal"),.47f);
                    Accent.Add(Dye);
                }
                continue;
            }
            auto Silk=[&](C Ground,C Thread,float Rough,float Metal,float Power)
            {
                Dye->SetVectorParameterValue(TEXT("Dye"),Ground);
                Dye->SetVectorParameterValue(TEXT("Inlay"),Thread);
                Dye->SetScalarParameterValue(TEXT("Rough"),Rough);
                Dye->SetScalarParameterValue(TEXT("Metal"),Metal);
                Dye->SetScalarParameterValue(TEXT("Power"),Power);
            };
            if(Panel||Inside)
            {
                for(const FName Param:{FName("Inlay_Rough_Height"),FName("Relief")})
                {
                    UTexture* Pattern=nullptr;
                    if(Satin->GetTextureParameterValue(FMaterialParameterInfo(Param),Pattern)&&Pattern)
                        Dye->SetTextureParameterValue(Param,Pattern);
                }
                if(Inside)Silk(C(.059,.007,.013),C(.152,.028,.022),.51f,.05f,.17f);
                else Silk(C(.046,.032,.048),C(.156,.095,.086),.39f,.04f,.25f);
                Dye->SetScalarParameterValue(TEXT("Fuzz"),.22f);
            }
            else if(Leg)Silk(C(.047,.021,.036),C(.194,.079,.049),.49f,.039f,.27f);
            else if(Boot)Silk(C(.043,.019,.022),C(.136,.072,.044),.32f,.11f,.16f);
            else if(Toe||Clasp)Silk(C(.37,.14,.037),C(.992,.626,.148),.212f,.84f,.32f);
            else if(Slot=="Look_Cloud")Silk(C(.42,.161,.032),C(1.,.776,.286),.235f,.62f,.34f);
            else Silk(C(.091,.027,.014),C(.982,.546,.121),.34f,.45f,.34f);
        }
    }
    void Dress(bool Pale)
    {
        for(const auto& EyeSlot:GuardEyes)
            if(EyeSlot.Key.IsValid()&&EyeSlot.Value.IsValid()&&GuardShade.Get())
            {
                EyeSlot.Key->SetTextureParameterValue(TEXT("Sclera Basecolor Baked"),
                    Pale?static_cast<UTexture*>(GuardShade.Get()):EyeSlot.Value.Get());
                EyeSlot.Key->SetScalarParameterValue(TEXT("Strip radiance"),Pale?.16f:4.8f);
            }
        if(UTexture2D* Colour=FaceTone[int32(Pale)].Get())
            for(const auto& Material:Complexion)
                if(Material.IsValid())Material->SetTextureParameterValue(TEXT("Basecolor Baked"),Colour);
        for(int Form=0;Form<2;++Form)
            for(auto& Piece:Wardrobe[Form])
                if(Piece.IsValid())Piece->SetVisibility(Form==int(Pale));
        if(PearlHeart.IsValid())PearlHeart->SetVisibility(Pale);
        if(PearlReturn.IsValid())PearlReturn->SetVisibility(Pale);
        if(CollarBounce.IsValid())
        {
            CollarBounce->SetLightColor(Pale?C(1.f,.521f,.118f):C(1.f,.51f,.37f),false);
            CollarBounce->SetIntensity(Pale?.027f:.0145f);
        }
        if(Robe.IsValid()&&Torso.IsValid())
        {
            // Only the jacket uses the upper spine hierarchy. The animated
            // robe panels and long ties have independent chains on the pelvis.
            Robe->HideBoneByName(TEXT("spine_02"),PBO_None);
            Robe->HideBoneByName(TEXT("head"),PBO_None);
            DyeSilk(Robe.Get(),Pale);
            Torso->SetVisibility(true,false);
        }
    }
    FTransform Scalp;
    float Wind=0.f;
    float LastWindTime=-1.f;
    bool bPlatinum=false;
    TWeakObjectPtr<UPointLightComponent> Bounce;
    TArray<TWeakObjectPtr<MID>> Hair,Accent;
    FTransform FanMount;
    float Previous=-1.f;
    float PreviousEyes=-1.f;

    void Fit(ASkyRiftFighter* Actor,bool Boss)
    {
        using namespace RiftFiligree;
        UMaterialInterface* Jade=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Rift/M_Jade.M_Jade"));
        UMaterialInterface* Plasma=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Rift/M_Arc.M_Arc"));
        if (!Jade || !Plasma) return;
        auto Make=[&]()
        {
            MID* Ink=MID::Create(Plasma,Actor);
            Ink->SetScalarParameterValue(TEXT("Energy"),0.f);
            return Ink;
        };
        Eyes=Make(); Mark=Make(); Fan=Make(); Enamel=Make();
        auto Inverse=[](USkeletalMeshComponent* Source,FName Bone)
        {
            const auto& Skeleton=Source->GetSkeletalMeshAsset()->GetRefSkeleton();
            const int32 Index=Skeleton.FindBoneIndex(Bone);
            return Index==INDEX_NONE ? FTransform::Identity :
                   FAnimationRuntime::GetComponentSpaceTransformRefPose(Skeleton,Index).Inverse();
        };
        auto Mount=[&](USkeletalMeshComponent* Source,FName Bone,const FTransform& Local,
                       Sheet* Solid,Sheet* Glow,MID* Mat)
        {
            auto* Item=NewObject<Mesh>(Actor,NAME_None,RF_Transient);
            Item->SetupAttachment(Source,Bone);
            Item->SetRelativeTransform(Local);
            Item->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Item->SetGenerateOverlapEvents(false);
            Item->SetCanEverAffectNavigation(false);
            Item->SetCastShadow(false);
            Item->SetBoundsScale(1.13f);
            if(Solid) { Solid->Submit(Item,0); Item->SetMaterial(0,Jade); }
            if(Glow) { Glow->Submit(Item,Solid?1:0); Item->SetMaterial(Solid?1:0,Mat); }
            Item->RegisterComponent();
            return Item;
        };
        USkeletalMeshComponent* Body=Actor->Body;
        USkeletalMeshComponent* Face=Actor->Face;
        const FTransform Head=Inverse(Face,"head");
        Sheet Metal,Embers,Veins,GuardPaint;
        if(Boss)
        {
            GuardCrown(Metal,Embers);
            GuardSeal(Metal,GuardPaint,Veins);
            Diadem=Mount(Face,"head",Head,&Metal,&Embers,Enamel.Get());
        }
        else PearlSeal(Veins);
        AwakenedSeal=Mount(Face,"head",Head,Boss?&GuardPaint:nullptr,&Veins,Mark.Get());
        if(Boss)AwakenedSeal->SetVisibility(false);
        if(!Boss)
        {
            Sheet Needle;
            InkSeal(Needle);
            Gilt=Make();
            Gilt->SetScalarParameterValue(TEXT("Energy"),1.f);
            InkLeaf=Mount(Face,"head",Head,nullptr,&Needle,Gilt.Get());
            AwakenedSeal->SetVisibility(false);
        }
        UMaterialInterface* Fibre=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Rift/M_Warrior.M_Warrior"));
        Scalp=FTransform(V(0,0,Boss?187.4:172.7))*Head;
        if(Fibre)
        {
            // Different headwear is part of the costume skeletal mesh. The
            // costume's "head" only weights the old crown, pin and tail rings.
            // Never hide a bone on the actor body or the facial rig.
            for(USkeletalMeshComponent* Suit:Actor->Clothing)
                if(Suit && Cast<URiftFighterChains>(Suit->GetAnimInstance()) && Suit->DoesSocketExist("head"))
                    Suit->HideBoneByName("head",PBO_None);
            auto Install=[&](FSilk& Layer,int Index,int Form)
            {
                for(int Tone=Form;Tone<(Boss?Form+1:2);++Tone)
                {
                    const auto& Native=Tone==0?Actor->Grooms:Actor->PearlGrooms;
                    if(Native.Num()==5)
                    {
                        // Keep the five original pivot paths, but never render
                        // polygon locks behind an active strand groom.
                        HairTones[Tone].Add(Native[HairTones[Tone].Num()].Get());
                        continue;
                    }
                    auto* Item=NewObject<Mesh>(Actor,NAME_None,RF_Transient);
                    Item->SetupAttachment(Face,TEXT("head"));
                    Item->SetRelativeTransform(Scalp);
                    Item->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                    Item->SetGenerateOverlapEvents(false);
                    Item->SetCanEverAffectNavigation(false);
                    // The rear curtain casts the silhouette. Fine flyaways are
                    // subpixel in play and should not dither a cheek in close-up.
                    Item->SetCastShadow(Index==1);
                    Item->SetVisibility(Tone==0);
                    Item->SetMaterial(0,Fibre);
                    Layer.Bake(Item,!Boss && Tone==1);
                    Item->RegisterComponent();
                    HairTones[Tone].Add(Item);
                }
            };
            for(int Form=0;Form<(Boss?2:1);++Form)
            {
                FSilk Base(Boss);
                Base.Blaze=Form==1;
                Base.Root();
                Install(Base,-1,Form);
                for(int Sign:{-1,1})
                {
                    FSilk Temple(Boss),Fall(Boss);
                    Temple.Blaze=Fall.Blaze=Form==1;
                    Temple.Frame(Sign);
                    Fall.Train(Sign);
                    Install(Temple,0,Form);
                    Install(Fall,1,Form);
                }
            }
            UE_LOG(LogTemp,Display,TEXT("Rift comb %s fitted %d groups, %d pale"),
                Boss?TEXT("Boss"):TEXT("Hero"),HairTones[0].Num(),HairTones[1].Num());
        }
        if(Boss)
        {
            GuardArmor::Fit(Actor,Body,Inverse,Mount,Make,Wardrobe);
            for(int Look=0;Look<2;Look++)for(const auto& Part:Wardrobe[Look])
            {
                if(!Part.IsValid())continue;
                const auto Anchor=Part->GetAttachSocketName();
                if(Anchor!="clavicle_l"&&Anchor!="clavicle_r")continue;
                auto& Bracket=Yoke[Look][Anchor=="clavicle_l"?0:1];
                Bracket.Plate=Part;
                Bracket.Bind=Part->GetRelativeTransform();
                if(const auto* Section=Part->GetProcMeshSection(0))
                    for(int32 I=0;I<Section->ProcVertexBuffer.Num();I+=6)
                    {
                        const FVector P=Section->ProcVertexBuffer[I].Position;
                        if(P.Z>150. && FMath::Abs(P.X)<24.)Bracket.Lining.Add(P);
                    }
            }
        }
        else
        {
            Torso=Body;
            // Face and body meet across the clavicle. MetaHuman's body
            // texture already includes the chest section of the head atlas.
            // Match the post-bake response on both sides of this junction.
            for(int32 Slot=0;Slot<Body->GetNumMaterials();++Slot)
            {
                const auto* Skin=Body->GetMaterial(Slot);
                if(!Skin || !Skin->GetName().Contains(TEXT("Body_Baked")))continue;
                if(auto* ChestSkin=Body->CreateDynamicMaterialInstance(Slot))
                {
                    ChestSkin->SetVectorParameterValue(TEXT("Basecolor Global Multiply Post-Bake"),C(1.1f,1.12f,1.24f));
                    ChestSkin->SetScalarParameterValue(TEXT("Micro Skin Normal Strength"),.075f);
                    ChestSkin->SetScalarParameterValue(TEXT("Normal Global Strength Post-Bake"),.218f);
                    ChestSkin->SetScalarParameterValue(TEXT("Scatter Distance Global Multiply Post-Bake"),1.29f);
                    UE_LOG(LogTemp,Display,TEXT("Rift matched torso skin slot=%d"),Slot);
                }
            }
            for(USkeletalMeshComponent* Suit:Actor->Clothing)
                if(Suit && Cast<URiftFighterChains>(Suit->GetAnimInstance()) && Suit->DoesSocketExist("spine_02"))
                    Robe=Suit;
            Tracery=Make();
            Tracery->SetScalarParameterValue(TEXT("Energy"),1.02f);
#if !UE_BUILD_SHIPPING
            int32 InkSlot=0,PearlSlot=0;
            if(Robe.IsValid()&&RiftFigureStand::Costume().Valid())
            {
                const auto& Fit=RiftFigureStand::Costume();
                Robe->SetRelativeScale3D(Fit.Param(56));
                Robe->SetRelativeLocation(Fit.Param(57));
            }
#endif
            auto Wear=[&](FName Joint,auto Forge,bool bArmour=false,int Form=0)
            {
                if(!Body->DoesSocketExist(Joint))return;
                Sheet Solid,Wash;
                Forge(Solid,Wash);
#if !UE_BUILD_SHIPPING
                if(Form==0&&RiftFigureStand::Clothed())
                {
                    const auto& Fit=RiftFigureStand::Costume();
                    Fit.Fit(Solid,InkSlot);
                    Fit.Fit(Wash,InkSlot);
                    UE_LOG(LogTemp,Display,TEXT("Rift wardrobe slot=%d joint=%s solid=%d wash=%d fitted=%d"),
                        InkSlot,*Joint.ToString(),Solid.Positions.Num(),Wash.Positions.Num(),int32(Fit.Valid()));
                    ++InkSlot;
                }
                else if(Form==1&&RiftFigureStand::Clothed())
                {
                    const auto& Fit=RiftFigureStand::Costume();
                    // The awakened outfit shares the sash and uses open cuffs.
                    if(PearlSlot>=3)
                    {
                        const int32 Slot=PearlSlot==3?3:13;
                        Fit.Fit(Solid,Slot,PearlSlot==5);
                        Fit.Fit(Wash,Slot,PearlSlot==5);
                    }
                    UE_LOG(LogTemp,Display,TEXT("Rift pearl wardrobe slot=%d joint=%s solid=%d wash=%d fitted=%d"),
                        PearlSlot,*Joint.ToString(),Solid.Positions.Num(),Wash.Positions.Num(),int32(Fit.Valid()));
                    ++PearlSlot;
                }
#endif
                Mesh* Piece=Mount(Body,Joint,Inverse(Body,Joint),
                    Solid.Faces.IsEmpty()?nullptr:&Solid,Wash.Faces.IsEmpty()?nullptr:&Wash,Tracery.Get());
#if !UE_BUILD_SHIPPING
                if(RiftFigureStand::FCombatSkin::Active())
                {
                    using Kind=RiftFigureStand::FCombatSkin::Mode;
                    const int32 Slot=(Form?PearlSlot:InkSlot)-1;
                    if(Slot>=0&&Slot<3)CombatSkin.Attach(Piece);
                    else if(Slot==3)CombatSkin.Attach(Piece,Kind::Belt);
                    else if(!Form&&(Slot==5||Slot==9))CombatSkin.Attach(Piece,Kind::Shoulder,Slot==9);
                }
#endif
                if(bArmour)Piece->SetLightingChannels(true,false,true);
                Wardrobe[Form].Add(Piece);
            };
            // Diffuse return off the raised gold around the collar. Aim down,
            // relative to the upper spine. The face stays above the emitter.
            auto* Return=NewObject<URectLightComponent>(Actor,NAME_None,RF_Transient);
            Return->SetupAttachment(Body,TEXT("spine_05"));
            Return->SetMobility(EComponentMobility::Movable);
            Return->SetRelativeTransform(FTransform(FRotator(-88.,-90.,0.),V(-2.2,6.45,157.6))*Inverse(Body,"spine_05"));
            Return->SetCastShadows(false);
            Return->SetIntensityUnits(ELightUnits::Candelas);
            Return->SetLightColor(C(1.f,.51f,.37f),false);
            Return->SetSourceWidth(18.f);
            Return->SetSourceHeight(6.f);
            Return->SetSpecularScale(.086f);
            Return->SetVolumetricScatteringIntensity(0.f);
            Return->SetAttenuationRadius(23.8f);
            Return->SetIntensity(.0145f);
            Return->RegisterComponent();
            CollarBounce=Return;
            // Broad reflection about the golden sternum, plus a much
            // weaker return on the lower jaw. Both travel with the ribs.
            auto Radiance=[&](V Position,V Aim,float Width,float Height,float Range,float Candela,C Hue)
            {
                auto* Glow=NewObject<URectLightComponent>(Actor,NAME_None,RF_Transient);
                Glow->SetupAttachment(Body,TEXT("spine_05"));
                Glow->SetMobility(EComponentMobility::Movable);
                Glow->SetRelativeTransform(FTransform((Aim-Position).Rotation(),Position)*Inverse(Body,"spine_05"));
                Glow->SetCastShadows(false);
                Glow->SetIntensityUnits(ELightUnits::Candelas);
                Glow->SetLightColor(Hue,false);
                Glow->SetSourceWidth(Width);
                Glow->SetSourceHeight(Height);
                Glow->SetSpecularScale(.04f);
                Glow->SetVolumetricScatteringIntensity(0.f);
                Glow->SetAttenuationRadius(Range);
                Glow->SetIntensity(Candela);
                Glow->SetVisibility(false);
                Glow->RegisterComponent();
                return Glow;
            };
            PearlHeart=Radiance({0.,20.,144.},{0.,7.1,143.5},25.f,17.f,29.f,.079f,C(1.f,.552f,.108f));
            PearlReturn=Radiance({-.7,13.,150.8},{0.,4.1,161.4},14.f,10.f,18.f,.0063f,C(1.f,.851f,.73f));
            Wear("neck_01",InkNeck);
            Wear("spine_05",InkChest,true);
            Wear("spine_02",InkBelly,true);
            Wear("pelvis",InkGirdle);
            // The awakened look has no jacket. The luminous paths travel over
            // the same neck and pectoral surface as the dark engraved suit.
            Wear("neck_01",PearlNeck,false,1);
            Wear("spine_05",PearlClavicles,false,1);
            Wear("spine_04",PearlChest,true,1);
            Wear("pelvis",InkGirdle,true,1);
            if(Robe.IsValid())for(int Panel=0;Panel<2;++Panel)
            {
                auto Seam=MakeShared<InkBrocade::Embroidery>();
                Seam->Index=Panel;
                bool Complete=true;
                for(int K=0;K<6;++K)
                {
                    const FName Bone(*FString::Printf(TEXT("dyn_panel_%02d_%02d"),Panel?3:0,K));
                    Seam->Bone[K]=Robe->GetBoneIndex(Bone);
                    Complete&=Seam->Bone[K]!=INDEX_NONE;
                    Seam->Inverse[K]=Inverse(Robe.Get(),Bone);
                }
                if(!Complete)continue;
                Seam->Embroider();
                Mesh* Patch=Mount(Robe.Get(),NAME_None,FTransform::Identity,&Seam->Mesh,nullptr,nullptr);
                Wardrobe[0].Add(Patch);
                const TWeakObjectPtr<Mesh> Item(Patch);
                const auto Suit=Robe;
                Robe->RegisterOnBoneTransformsFinalizedDelegate(FOnBoneTransformsFinalizedMultiCast::FDelegate::CreateWeakLambda(
                    Patch,[Item,Suit,Seam](){
                        if(Item.IsValid()&&Item->IsVisible()&&Suit.IsValid())Seam->Follow(*Suit.Get(),*Item.Get());
                    }));
                UE_LOG(LogTemp,Display,TEXT("Rift silk panel=%d stitches=%d"),Panel,Seam->Mesh.Positions.Num()/3);
            }
            Wear("upperarm_r",InkSleeve,true);
            for(int Side:{-1,1})
            {
                Wear(Side>0?"clavicle_l":"clavicle_r",[Side](Sheet& Plate,Sheet& Light){InkShoulder(Plate,Light,Side);},true);
                Wear(Side>0?"lowerarm_l":"lowerarm_r",[Side](Sheet& Plate,Sheet& Light){InkBracer(Plate,Light,Side);},true);
                Wear(Side>0?"lowerarm_l":"lowerarm_r",[Side](Sheet& Plate,Sheet& Light){PearlBracer(Plate,Light,Side);},true,1);
#if __has_include("RiftPearlSleeveGrid.inl")
                if(Mesh* Arm=PearlUpperArm(Body,Side,Mount,Tracery.Get()))
                {
                    Wardrobe[1].Add(Arm);
#if !UE_BUILD_SHIPPING
                    CombatSkin.Attach(Arm);
#endif
                    UE_LOG(LogTemp,Display,TEXT("Rift animated arm %d"),Side);
                }
#endif
                Wear(Side>0?"calf_l":"calf_r",[Side](Sheet& Plate,Sheet& Light){InkGreave(Plate,Light,Side);},true);
                Wear(Side>0?"foot_l":"foot_r",[Side](Sheet& Plate,Sheet& Light){InkToe(Plate,Light,Side);},true);
            }
        }
        FanMount=FTransform(V(0,-4.,Boss?193.1:177.6))*Head;
        for(int Sign:{-1,1})
        {
            const FName Joint=Sign>0?"FACIAL_L_Eye":"FACIAL_R_Eye";
            Sheet Strands;
            if(Boss && Face->DoesSocketExist(Joint))
            {
                for(int Tone=0;Tone<2;++Tone)
                {
                    Sheet Disc,Fire;
                    GuardIris(Disc,Fire,Sign,Tone==1);
                    auto* Lens=Mount(Face,Joint,Inverse(Face,Joint),&Disc,&Fire,Eyes.Get());
                    Lens->SetVisibility(Tone==0);
                    Wardrobe[Tone].Add(Lens);
                }
            }
            else if(!Boss && Face->DoesSocketExist(Joint))
            {
                Sheet IrisLight,Inner;
                Iris(IrisLight,false,Sign);
                Wardrobe[0].Add(Mount(Face,Joint,Inverse(Face,Joint),nullptr,&IrisLight,Eyes.Get()));
                Iris(Inner,false,Sign,true);
                Wardrobe[1].Add(Mount(Face,Joint,Inverse(Face,Joint),nullptr,&Inner,Eyes.Get()));
            }
            Plume(Strands,Boss,Sign);
            Wisps[Sign>0?1:0]=Mount(Face,"head",FanMount,nullptr,&Strands,Fan.Get());
        }

        if(!Boss)Dress(false);
        // Soft light from the glowing motif. At 7 cm, .013 cd gives under
        // three additional lux before source-radius and distance falloff.
        auto* Lamp=NewObject<UPointLightComponent>(Actor,NAME_None,RF_Transient);
        Lamp->SetupAttachment(Face,TEXT("head"));
        Lamp->SetRelativeLocation(Head.TransformPosition(V(0,Boss?19.9:18.2,Boss?188.2:173.42)));
        Lamp->SetCastShadows(false);
        Lamp->SetSpecularScale(.26f);
        Lamp->SetIntensityUnits(ELightUnits::Candelas);
        Lamp->SetSourceRadius(3.f);
        Lamp->SetAttenuationRadius(16.f);
        Lamp->SetVolumetricScatteringIntensity(0.f);
        Lamp->SetLightColor(Boss?C(1,.012f,.088f):C(1,.49f,.096f),false);
        Lamp->SetIntensity(0.f);
        Lamp->RegisterComponent();
        Bounce=Lamp;

        UTexture2D* Pigment=PortraitPigment(Boss,false,Boss?nullptr:&Lip,Boss?&FaceTone[1]:nullptr);
        FaceTone[0].Reset(Pigment);
        if(!Boss)FaceTone[1].Reset(PortraitPigment(false,true,&Lip));
        for(int32 I=0;I<Face->GetNumMaterials();++I)
        {
            auto* Mat=Face->GetMaterial(I);
            if(!Mat)continue;
            const FString Name=Mat->GetName();
            if(Name.Contains(TEXT("Skin_Baked_LOD")))
                if(auto* Dye=Face->CreateDynamicMaterialInstance(I))
                {
                    if(Pigment)Dye->SetTextureParameterValue(TEXT("Basecolor Baked"),Pigment);
                    Complexion.Add(Dye);
                    Dye->SetVectorParameterValue(TEXT("Basecolor Global Multiply Post-Bake"),
                        Boss?C(1.119f,1.064f,1.034f):C(1.1f,1.12f,1.24f));
                    Dye->SetScalarParameterValue(TEXT("Micro Skin Normal Strength"),Boss?.136f:.075f);
                    Dye->SetScalarParameterValue(TEXT("Normal Global Strength Post-Bake"),Boss?.25f:.218f);
                    Dye->SetScalarParameterValue(TEXT("Scatter Distance Global Multiply Post-Bake"),Boss?1.24f:1.29f);
                }
            if(Name.Contains(TEXT("Eyelashes")))
            {
                if(auto* Dye=Face->CreateDynamicMaterialInstance(I))
                {
                    Dye->SetScalarParameterValue(TEXT("Opacity"),.89f);
                    Dye->SetScalarParameterValue(TEXT("Exp"),1.27f);
                    Dye->SetScalarParameterValue(TEXT("HairMelanin"),.83f);
                }
            }
            if(Name.Contains(TEXT("EyeL_Baked")) || Name.Contains(TEXT("EyeR_Baked")))
                if(auto* Dye=Face->CreateDynamicMaterialInstance(I))
                {
                    Dye->SetScalarParameterValue(TEXT("Pupil Dilation"),Boss?.85f:.955f);
                    Dye->SetScalarParameterValue(TEXT("Strip radiance"),Boss?4.8f:11.6f);
                    Dye->SetScalarParameterValue(TEXT("Corneal Limbus Density"),Boss?1.23f:.90f);
                    if(Boss)
                    {
                        Dye->SetVectorParameterValue(TEXT("Sclera Color Multiply"),C(.063f,.022f,.032f));
                        if(UTexture* Living=Dye->K2_GetTextureParameterValue(TEXT("Sclera Basecolor Baked")))
                        {
                            if(!GuardShade.Get())GuardShade.Reset(GuardScleraPigment());
                            GuardEyes.Emplace(Dye,Living);
                        }
                    }
                    Dye->SetScalarParameterValue(TEXT("Iris Normal Strength"),1.19f);
                }
        }
        for(UGroomComponent* Comb:Actor->Grooms)
            for(FName Slot:{FName(TEXT("Ink")),FName(TEXT("Tail")),FName(TEXT("Brows"))})
            {
                const int Index=Comb->GetMaterialIndex(Slot);
                if(Index==INDEX_NONE)continue;
                MID* Dye=Cast<MID>(Comb->GetMaterial(Index));
                if(!Dye) Dye=Comb->CreateDynamicMaterialInstance(Index);
                if(!Dye)continue;
                if(Slot==TEXT("Brows"))
                {
                    // Beard and lashes share one slot. Keep contrast while softening
                    // the hard transition between chin hair and the jaw.
                    Dye->SetScalarParameterValue(TEXT("Gray Hair Value Min"),Boss?.012f:.005f);
                    Dye->SetScalarParameterValue(TEXT("Gray Hair Value Max"),Boss?.033f:.013f);
                }
                else Hair.Add(Dye);
            }
        if(Boss)for(USkeletalMeshComponent* Suit:Actor->Clothing)
        {
            for(FName Slot:Suit->GetMaterialSlotNames())
            {
                const FString Key=Slot.ToString();
                if(!Key.StartsWith(TEXT("Look_"))) continue;
                const bool bPale=Key==TEXT("Look_Celadon") || Key==TEXT("Look_Mist");
                const bool bAccent=Key==TEXT("Look_Ember") || Key==TEXT("Look_Talisman") ||
                                   Key==TEXT("Look_Stitch") || Key==TEXT("Look_Cord");
                if(!bPale && !bAccent) continue;
                auto* Dye=Suit->CreateDynamicMaterialInstance(Suit->GetMaterialIndex(Slot));
                if(!Dye)continue;
                if(bPale)
                {
                    Dye->SetVectorParameterValue(TEXT("Dye"),C(.194f,.084f,.028f));
                    Dye->SetVectorParameterValue(TEXT("Inlay"),C(.895f,.455f,.089f));
                    Dye->SetScalarParameterValue(TEXT("Rough"),.45f);
                    Dye->SetScalarParameterValue(TEXT("Power"),.08f);
                }
                if(bAccent)Accent.Add(Dye);
            }
        }
    }

    void Animate(const rift::Duel& D,bool Boss,float Pressure)
    {
        if(!Eyes.IsValid())return;
        using rift::sstep;
        const float Age=Boss?D.cutaway():D.ult();
        const float Phase=Boss ? (D.phase2?sstep(.105f,.462f,Age):0.f) :
                         sstep(.006f,.21f,Age);
        const float Open=Boss ? sstep(.165f,.46f,Age) : sstep(.064f,.187f,Age);
        const float Eye=Boss ? FMath::Max(.142f,Open*Phase):FMath::Max(.57f,Open*Phase*sstep(5.83f,3.8f,Age));
        const bool bPale=Boss ? (D.phase2 && Age>.25f) : (Age>=.0f && D.state!=rift::State::Title);
        const bool bSwap=bPale!=bPlatinum;
#if !UE_BUILD_SHIPPING
        if(Gilt.IsValid()&&RiftAtelier::Active())
            Gilt->SetScalarParameterValue(TEXT("Energy"),RiftAtelier::Desk().Now().Ink);
#endif
        if(bSwap)
        {
            Dress(bPale);
            if(Boss&&AwakenedSeal.IsValid())AwakenedSeal->SetVisibility(bPale);
            for(int Tone=0;Tone<2;++Tone)
                for(auto& Piece:HairTones[Tone])
                    if(Piece.IsValid())Piece->SetVisibility(Tone==int(bPale));
            if(Diadem.IsValid())Diadem->SetVisibility(!bPale);
            if(!Boss && InkLeaf.IsValid() && AwakenedSeal.IsValid())
            {
                InkLeaf->SetVisibility(!bPale);
                AwakenedSeal->SetVisibility(bPale);
            }
            bPlatinum=bPale;
        }
        // Give the two temples a small, fast oscillation. The longer mantle
        // clears the shoulders on moving forward and yields to casting pressure.
        const float Dt=D.clock-LastWindTime;
        Wind=LastWindTime<0 || Dt<0 ? Pressure : rift::lerp(Wind,Pressure,rift::damp(7.5f,Dt));
        LastWindTime=D.clock;
        for(int Side=0;Side<2;Side++)for(int Row=0;Row<2;Row++)
        {
            const int Tone=int(bPale);
            const int Index=1+Side*2+Row;
            if(!HairTones[Tone].IsValidIndex(Index))continue;
            if(auto* HairPart=HairTones[Tone][Index].Get())
            {
                const double Drift=FMath::Sin(3.64*D.clock+Side*1.71+Row*.66);
                const double Lean=FMath::Sin(2.09*D.clock+Side*1.39);
                const double Wake=Wind*(Boss?.58:1.);
                const double Sign=Side?1.:-1.;
                const double Sway=Row?(2.14*Drift+Sign*Wake*6.6):(.91*Drift+Sign*Wake*1.34);
                const double Lift=Row?(1.9*Lean+(Boss?-7.4:10.4)*Wake):(.72*Lean+Wake*1.26);
                const V Pivot(Sign*(Row?3.7:4.7),Row?1.4:10.8,Row?7.3:6.4);
                // Let the two outer flame fans roll independently around their roots.
                const double FanPitch=Boss&&bPale&&Row ? 2.35*FMath::Sin(4.21*D.clock+1.79*Side)
                    +.96*FMath::Sin(6.7*D.clock+Side)+Sign*Wake*3.1 : 0.;
                const FQuat Turn=FRotator(FanPitch,Sway,Lift).Quaternion();
                HairPart->SetRelativeTransform(FTransform(Turn,Pivot-Turn.RotateVector(Pivot))*Scalp);
            }
        }
        if(Eye!=PreviousEyes||bSwap)
        {
            Eyes->SetScalarParameterValue(TEXT("Energy"),Eye*(Boss?(bPale?7.2f:3.93f):bPale?3.81f:4.7f));
            PreviousEyes=Eye;
        }
        if(Phase!=Previous)
        {
            Previous=Phase;
            Mark->SetScalarParameterValue(TEXT("Energy"),Boss?.0f+Phase*2.79f:1.93f+Phase*1.21f);
            Enamel->SetScalarParameterValue(TEXT("Energy"),.24f+Phase*2.7f);
            Fan->SetScalarParameterValue(TEXT("Energy"),Phase*(Boss?.58f:.36f));
            if(Bounce.IsValid())Bounce->SetIntensity((Boss?.0027f:.006f)*Phase);
            for(auto& Dye:Accent)if(Dye.IsValid())
                Dye->SetScalarParameterValue(TEXT("Power"),Boss?.10f+Phase*.98f:.105f+Phase*.47f);
            auto Blend=[Phase](C Start,C End){return Start*(1.f-Phase)+End*Phase;};
            for(auto& Dye:Hair)if(Dye.IsValid())
            {
                Dye->SetVectorParameterValue(TEXT("Gray Hair Tint 1"),Boss?
                    Blend(C(.56f,.50f,.44f),C(.94f,.008f,.034f)):
                    Blend(C(.608f,.748f,1),C(.85f,.689f,.444f)));
                Dye->SetVectorParameterValue(TEXT("Gray Hair Tint 2"),Boss?
                    Blend(C(.79f,.73f,.66f),C(1,.05f,.012f)):
                    Blend(C(.744f,.862f,1),C(1,.963f,.841f)));
                Dye->SetScalarParameterValue(TEXT("Gray Hair Value Min"),Boss?.0025f+.051f*Phase:.008f+.153f*Phase);
                Dye->SetScalarParameterValue(TEXT("Gray Hair Value Max"),Boss?.009f+.15f*Phase:.020f+.286f*Phase);
            }
        }
        for(int I=0;I<2;I++)if(auto* Item=Wisps[I].Get())
        {
            if(Item->IsVisible()!=(Phase>0))Item->SetVisibility(Phase>0);
            if(Phase>0)
            {
                const double Lift=4.2*FMath::Sin(3.74*D.clock+I*.67);
                const double Spread=(I?1.:-1.)*(2.51*FMath::Sin(2.26*D.clock+I)-5.*(1.-Phase));
                Item->SetRelativeTransform(FTransform(FRotator(0.,Spread,Lift))*FanMount);
            }
        }
    }
};
