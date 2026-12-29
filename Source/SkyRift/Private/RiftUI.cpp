#include "RiftUI.h"
#include "RiftCapturePipe.h"

#include "SkyDuel.h"
#include "RiftSpace.h"
#include "CanvasItem.h"
#include "CanvasTypes.h"
#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "EngineFontServices.h"
#include "Fonts/CompositeFont.h"
#include "Fonts/FontCache.h"
#include "GlobalRenderResources.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "Styling/CoreStyle.h"
#include "UObject/StrongObjectPtrTemplates.h"
#include "UObject/UObjectGlobals.h"
#include <cstdio>

namespace RiftCanvas
{
using namespace rift;
using Point = FVector2D;
constexpr int Ink=0x070b18, Gold=0xffde96, Brass=0xc69050, Paper=0xfff9e9;
constexpr int Ash=0xc2c5d5, Coral=0xff9380, Jade=0x8befdf, Lacquer=0xa8262a;

FLinearColor paint(int rgb,float alpha=1) {
    auto c=FLinearColor::FromSRGBColor(FColor((rgb>>16)&255,(rgb>>8)&255,rgb&255));
    c.A=alpha;
    return c;
}

struct Label {
    FString words;
    float x,y,size;
    int color;
    bool display,center;
    float limit,tracking;
};

struct InkBox {
    float x=1e6f,y=1e6f,right=-1e6f,bottom=-1e6f;
    float width() const { return right-x; }
    float height() const { return bottom-y; }
};

// Same runtime glyph metrics as FCanvasSimpleTextItem. Measure the quad of
// each non-space glyph, including side bearings, kerning and tracking.
InkBox measure(FCharacterList& list,const FSlateFontInfo& style,const FString& text,
               float track,float stretch) {
    InkBox box;
    float pen=0;
    TCHAR prev=0;
    const float line=list.GetMaxHeight();
    for (TCHAR ch:text) {
        const auto& g=list.GetCharacter(ch,style.FontFallback);
        if (g.Valid && g.BitmapRenderScale>0 && !FChar::IsWhitespace(ch)) {
            if (prev) pen+=int(list.GetKerning(prev,ch,style.FontFallback)*stretch);
            const float left=pen+g.HorizontalOffset*stretch;
            const float top=(line+g.GlobalDescender)/g.BitmapRenderScale-g.VerticalOffset;
            box.x=std::min(box.x,left);
            box.y=std::min(box.y,top);
            box.right=std::max(box.right,left+g.USize*g.BitmapRenderScale*stretch);
            box.bottom=std::max(box.bottom,top+g.VSize*g.BitmapRenderScale);
        }
        pen+=(g.XAdvance+track)*stretch;
        prev=ch;
    }
    return box;
}

struct Page {
    TStrongObjectPtr<UFont> font;
    TSharedPtr<const FCompositeFont> serif;
    TArray<FCanvasUVTri> triangles;
    TArray<Label> lines;
    std::FILE* log=nullptr;
    float w=1600,mid=800,scale=1,stamp=-2;
    bool opened=false,deniedFinisher=false;
    float denial=-99;

    ~Page() { if (log) std::fclose(log); }

    void setup(const char* root) {
        if (!font.IsValid()) {
            font.Reset(NewObject<UFont>(GetTransientPackage()));
            font->FontCacheType=EFontCacheType::Runtime;
            // Unmodified Cormorant v4.001 from googlefonts/Cormorant, commit
            // 6d210fd3550b7358ca62d6ba3e354ec1ec940813. Ship OFL.txt alongside it.
            const FString face=FPaths::ProjectDir()/TEXT("Art/NativeUI/CormorantGaramond-SemiBold.ttf");
            if (IFileManager::Get().FileExists(*face))
                serif=MakeShared<FCompositeFont>(FName(TEXT("Book")),face,EFontHinting::AutoLight,EFontLoadingPolicy::LazyLoad);
            else UE_LOG(LogTemp,Warning,TEXT("SkyRift: missing %s, using engine typeface"),*face);
            lines.Reserve(24);
            triangles.Reserve(640);
        }
        if (root && *root && !opened) {
            opened=true;
#if !UE_BUILD_SHIPPING
            log=RiftCapture::OpenPipe(TEXT("RiftLabelsPipe="));
#endif
            if (!log) log=std::fopen((std::string(root)+"/labels.csv").c_str(),"wx");
            if (log) {
                std::fprintf(log,"stamp,keyText,xLeft,yTop,width,height\n");
                UE_LOG(LogTemp,Display,TEXT("SkyRift HUD: Unreal Canvas, Cyrillic %s"),
                       serif.IsValid()?TEXT("Cormorant"):TEXT("Roboto fallback"));
            } else UE_LOG(LogTemp,Warning,TEXT("SkyRift: cannot start HUD capture"));
        }
    }

    void text(const FString& words,float x,float y,float size,int color=Paper,bool display=false,
              bool center=true,float limit=0,float tracking=0) {
        lines.Add(Label{words,x,y,size,color,display,center,limit,tracking});
    }

    void render(UCanvas& canvas) {
        if (triangles.Num()>0) {
            FCanvasTriangleItem art(triangles,GWhiteTexture);
            art.BlendMode=SE_BLEND_Translucent;
            canvas.DrawItem(art);
        }
        if (!lines.Num() || !FEngineFontServices::IsInitialized()) return;
        const auto cache=FEngineFontServices::Get().GetFontCache();
        if (!cache.IsValid()) return;
        const float dpi=std::max(.01f,canvas.Canvas->GetDPIScale());
        for (const auto& note:lines) {
            const float size=std::max(8.f,note.size*scale)*.75f/dpi;
            const auto info=note.display && serif.IsValid()
                ? FSlateFontInfo(serif,size,FName(TEXT("Book")))
                : FCoreStyle::GetDefaultFontStyle(FName(note.display?TEXT("Bold"):TEXT("Medium")),size);
            FCharacterList& glyphs=cache->GetCharacterList(info,dpi);
            const float tracking=note.tracking*scale;
            InkBox box=measure(glyphs,info,note.words,tracking,1);
            if (box.width()<=0 || box.height()<=0) continue;
            const float maxW=(note.limit>0?note.limit:w-64)*scale;
            const float stretch=std::min(1.f,maxW/box.width());
            if (stretch<1) box=measure(glyphs,info,note.words,tracking,stretch);
            const float left=roundf(note.x*scale-box.x-(note.center?.5f*box.width():0));
            const float top=roundf(note.y*scale-box.y-.5f*box.height());
            // The canvas runtime cache requires a UFont as well as a style.
            FCanvasTextStringViewItem item(Point(left/dpi,top/dpi),
                FStringView(*note.words,note.words.Len()),font.Get(),paint(note.color));
            item.SlateFontInfo=info;
            item.Scale.X=stretch;
            item.HorizSpacingAdjust=tracking;
            item.EnableShadow(paint(0x040411),Point(0,std::max(1.f,roundf(1.7f*scale))/dpi));
            canvas.DrawItem(item);
            if (log && item.DrawnSize.X>0) {
                const FString quoted=note.words.Replace(TEXT("\""),TEXT("\"\""));
                std::fprintf(log,"%.6f,\"%s\",%.3f,%.3f,%.3f,%.3f\n",double(stamp),
                    TCHAR_TO_UTF8(*quoted),double((left+box.x)/scale),double((top+box.y)/scale),
                    double(box.width()/scale),double(box.height()/scale));
            }
        }
        if (log) std::fflush(log);
    }

    void tri(Point a,Point b,Point c,FLinearColor ca,FLinearColor cb,FLinearColor cc) {
        auto& t=triangles.AddDefaulted_GetRef();
        t.V0_Pos=a*scale; t.V1_Pos=b*scale; t.V2_Pos=c*scale;
        t.V0_UV=t.V1_UV=t.V2_UV=Point(.5,.5);
        t.V0_Color=ca; t.V1_Color=cb; t.V2_Color=cc;
    }
    void quad(Point a,Point b,Point c,Point d,int color,float alpha=1) {
        const auto k=paint(color,alpha);
        tri(a,b,c,k,k,k); tri(c,d,a,k,k,k);
    }
    void wash(float x,float y,float width,float height,int color,float start,float end,bool across=false) {
        const Point a(x,y),b(x+width,y),c(x+width,y+height),d(x,y+height);
        const auto k=paint(color,start),l=paint(color,end);
        tri(a,b,c,k,across?l:k,l);
        tri(c,d,a,l,across?k:l,k);
    }
    void stroke(Point a,Point b,float width,int color,float alpha=1) {
        const auto v=(b-a).GetSafeNormal();
        const Point r=Point(v.Y,-v.X)*(.5f*width);
        quad(a-r,b-r,b+r,a+r,color,alpha);
    }
    void jewel(float x,float y,float r,int color,float alpha=1) {
        quad({x-r,y},{x,y-r},{x+r,y},{x,y+r},color,alpha);
    }
    void rule(float x,float y,float radius,int color=Gold,float alpha=.78f) {
        quad({x-radius,y},{x,y-1.16f},{x+radius,y},{x,y+1.16f},color,alpha);
    }
    void arc(float x,float y,float r,float a,float b,float width,int color,float alpha=1) {
        const int n=std::clamp(int(ceilf(fabsf(b-a)*r/3.2f)),2,120);
        const Point o(x,y);
        auto at=[](float angle){return Point(cosf(angle),sinf(angle));};
        auto p=at(a);
        for (int i=1;i<=n;++i) {
            const auto q=at(lerp(a,b,float(i)/n));
            const float inner=r-width*.5f,outer=r+width*.5f;
            quad(o+p*inner,o+p*outer,o+q*outer,o+q*inner,color,alpha);
            p=q;
        }
    }
    void lotus(float x,float y,float size,int color) {
        const Point base(x,y);
        for (int j=-2;j<=2;++j) {
            const float a=j*.59f, h=size*(1-.073f*std::abs(j));
            const Point axis(sinf(a),-cosf(a)),normal(-axis.Y,axis.X);
            auto at=[&](float t,float n){return base+axis*(h*t)+normal*(h*n);};
            quad(base,at(.59f,-.187f),at(1,0),at(.59f,.187f),color);
            quad(at(.22f,0),at(.56f,-.077f),at(.82f,0),at(.56f,.077f),Ink,.88f);
        }
        jewel(x,y+.06f*size,size*.12f,color);
    }

    void meter(float x,float y,float width,float amount,int color,float pulse) {
        auto blade=[&](float start,float end,float half,int tint,float alpha=1) {
            const float p=x+start,q=x+end,k=half*1.65f;
            quad({p,y-half},{q,y-half},{q-k,y+half},{p-k,y+half},tint,alpha);
        };
        blade(-3,width+3,7,Ink,.85f);
        blade(-2,width+2,6,Brass);
        blade(-1,width+1,4.7f,Ink);
        const float size=width*sat(amount);
        if (size>0) {
            blade(0,size,3.8f,color);
            blade(0,size,3.8f,Paper,pulse*.62f);
            stroke({x,y-2.5f},{x+size,y-2.5f},1,Paper,.46f);
            jewel(x+size-3,y,3.6f,Paper);
        }
        jewel(x-14,y,11,Ink);
        jewel(x-14,y,9,Gold);
        jewel(x-14,y,7,Ink);
        jewel(x-14,y,4,color);
    }

    void title(const Duel& d) {
        const float left=std::max(38.f,w*.073f), sweep=std::min(w*.76f,1150.f);
        wash(0,0,sweep,900,Ink,.95f,0,true);
        wash(0,900,w,-245,Ink,.94f,0);
        const float span=std::min(w*.40f,415.f);
        text(TEXT("ЛЕТОПИСЬ  БЕССМЕРТНЫХ"),left,232,16,Gold,false,false,span,4.4f);
        text(TEXT("Разлом"),left-4,328,135,Paper,true,false,span);
        text(TEXT("небес"),left+71,427,129,Paper,true,false,span-65);
        // Small vermilion seal with a rising lotus.
        const float cx=left+22, cy=434;
        jewel(cx,cy,32,Lacquer);
        jewel(cx,cy,27,Gold);
        jewel(cx,cy,25,Lacquer);
        lotus(cx,cy+9,21,Gold);
        rule(left+span*.49f,508,span*.53f);
        jewel(left+span*.47f,508,5,Gold);
        text(TEXT("Двор восходящего лотоса"),left,551,34,Gold,true,false,span+22);
        const float glow=.78f+.21f*sinf(d.clock*2.6f);
        wash(left-25,672,395,61,Ink,.52f,0,true);
        rule(left+153,733,184,Gold,glow);
        jewel(left-15,703,7,Gold,glow);
        text(TEXT("ENTER      Войти во двор"),left+8,703,27,Paper,false,false,w-left-66,1);
        text(TEXT("WASD    Ходьба        Мышь    Взгляд        P    Приёмы и пауза"),
             left,838,19,Ash,false,false,w-left-40);
    }

    void menu(const Duel& d) {
        wash(0,0,w,900,Ink,.81f,.89f);
        const float span=std::min(421.f,mid-26);
        if (!d.paused) {
            const bool won=d.state==State::Won;
            lotus(mid,237,42,won?Gold:Coral);
            text(won?TEXT("Небеса расколоты"):TEXT("Дух угас"),mid,328,87,Paper,true);
            rule(mid,401,span*.88f); jewel(mid,401,5,Gold);
            text(won?TEXT("Печать разрушена. Двор свободен."):
                TEXT("Уйди из алого круга рывком. Снаряды можно вернуть стражу."),
                mid,460,22,Gold);
            text(FString::Printf(TEXT("Попадания  %d       ·       Отражения  %d       ·       Уходы  %d"),
                 d.hits,d.parries,d.dodges),mid,521,20,Ash);
            text(TEXT("R     Повторить"),mid,645,27,Paper);
            rule(mid,674,112);
            return;
        }
        lotus(mid,92,32,Gold);
        text(TEXT("Искусство небесного клинка"),mid,154,58,Paper,true,true,span*2-12);
        rule(mid,216,span); jewel(mid,216,5,Gold);
        constexpr const TCHAR* keys[]={TEXT("W A S D   /   мышь"),TEXT("ЛКМ   /   J"),TEXT("ПКМ   /   K"),
            TEXT("Shift"),TEXT("E"),TEXT("F"),TEXT("Пробел   /   X"),TEXT("Tab"),TEXT("Q")};
        constexpr const TCHAR* moves[]={
            TEXT("Ходьба  ·  взгляд"),
            TEXT("Лёгкий клинок  ·  зажми и отпусти для копья"),
            TEXT("Печать  ·  отрази удар перед касанием"),
            TEXT("Рывок  ·  ЛКМ в уходе для ответного копья"),
            TEXT("Лотос  ·  копи энергию ударами, целься в стража"),
            TEXT("Взлететь  ·  приземлиться"),
            TEXT("Прыжок  ·  в полёте выше и ниже"),
            TEXT("Захватить цель  ·  вернуть свободный прицел"),
            TEXT("Разлом  ·  наведи на стража без печати")};
        for (int i=0;i<9;++i) {
            const float y=267.f+44*i;
            text(keys[i],mid-.65f*span,y,20,Gold,false,true,span*.58f);
            text(moves[i],mid-.285f*span,y,21,Paper,false,false,span*1.27f);
            jewel(mid-.35f*span,y,2.4f,Brass);
        }
        rule(mid,683,span); jewel(mid,683,5,Gold);
        text(TEXT("P    Продолжить          R    Начать заново          H    Скрыть интерфейс"),mid,737,21,Paper);
        text(TEXT("Золотая полоса — здоровье      ·      Бирюзовая — выносливость"),mid,793,19,Jade);
    }

    void target(const Duel& d,const UCanvas& canvas) {
        const int tint=d.lined()?Gold:Paper;
        const float r=16-6*d.drawStrength(), hit=sstep(.24f,.04f,d.t-d.hitAt);
        // Use the same point as Duel::fire even during shoulder changes and recoil.
        const auto sight=canvas.Project(RiftSpace::Cm(d.reticle()));
        const Point o(sight.X/scale,sight.Y/scale);
        for (int i=0;i<4;i++) {
            const float a=pi*.5f*i;
            const Point axis(cosf(a),sinf(a)),normal(-axis.Y,axis.X);
            auto at=[&](float t,float n){return o+axis*(r+t)+normal*n;};
            quad(at(-6,0),at(2,4.2f),at(7,0),at(2,-4.2f),Ink,.93f);
            quad(at(-3.2f,0),at(2,2.25f),at(5,0),at(2,-2.25f),tint);
            if (hit>0) {
                const Point line=(axis+normal)*.7071f;
                const float end=27-hit*8;
                stroke(o+line*(end-2),o+line*(end+14),6,Ink,hit*.9f);
                stroke(o+line*end,o+line*(end+12),3,Gold,hit);
            }
        }
        jewel(o.X,o.Y,4.4f,Ink);
        jewel(o.X,o.Y,2.45f,tint);
        if (d.sidestepped() && d.t-d.returnAt>.45f) {
            const float remainder=sat((d.retort-d.t)/.79f);
            arc(o.X,o.Y,r+15,-.5f*pi,-.5f*pi+tau*remainder,2.4f,Gold,.92f);
        }
        if (d.locked || d.charging) {
            arc(o.X,o.Y,r+11,0,tau,3.8f,Ink,.64f);
            if (d.locked) arc(o.X,o.Y,r+11,0,tau,1.3f,Paper,.63f);
            if (d.charging) {
                const float power=sat((d.t-d.holdAt)/.44f);
                arc(o.X,o.Y,r+11,-pi*.5f,-pi*.5f+power*tau,2.4f,power>=1?Jade:Gold);
            }
        }
        // Use the live camera, including hit recoil and lateral roll. Only
        // targets behind the camera need a separate directional projection.
        const V ray=d.ray(),right=cross(front(d.yaw),Y),up=cross(right,ray);
        const V rel=d.enemy+Y*1.16f-d.camera();
        const auto point=canvas.Project(RiftSpace::Cm(d.enemy+Y*1.16f));
        float dx=float(point.X)/scale-mid,dy=float(point.Y)/scale-450;
        const bool behind=dot(rel,ray)<=0;
        if (behind) {
            dx=std::copysign(std::max(.001f,len(flat(rel))),dot(rel,right));
            dy=-dot(rel,up)*.24f;
        }
        const float limit=std::max(fabsf(dx)/std::max(1.f,mid-55),fabsf(dy)/289.f);
        if (d.engaged && (behind || limit>1.f)) {
            const Point p(dx/limit,dy/limit),axis=p.GetSafeNormal(),normal(-axis.Y,axis.X);
            auto at=[&](float t,float n){return Point(mid,450)+p+axis*t+normal*n;};
            quad(at(18,0),at(-15,16),at(-9,0),at(-15,-16),Ink,.92f);
            quad(at(13,0),at(-12,12),at(-4,0),at(-12,-12),Coral);
            const auto back=at(-16,0);
            jewel(back.X,back.Y,4,Gold);
        } else if (d.locked && !behind) {
            const auto head=canvas.Project(RiftSpace::Cm(d.enemy+Y*2.7f));
            const float x=float(head.X)/scale,y=std::clamp(float(head.Y)/scale,121.f,673.f);
            quad({x-16,y-10},{x,y-3},{x+16,y-10},{x,y+11},Ink,.9f);
            quad({x-12,y-6},{x,y},{x+12,y-6},{x,y+8},Gold);
            jewel(x,y-9,4,Lacquer);
            jewel(x,y-9,2,Gold);
        }
    }

    void actionIcon(int i,float x,float y,int tint) {
        if (i==0) {
            arc(x,y,11,-pi*1.32f,pi*.32f,2,tint);
            jewel(x,y,8,tint);
            jewel(x,y,5,Ink);
            jewel(x,y,2,tint);
            stroke({x-8,y+7},{x,y+13},2,tint);
            stroke({x,y+13},{x+8,y+7},2,tint);
        } else if (i==1) {
            for (float dx:{-6.f,2.f}) {
                quad({x+dx-10,y+9},{x+dx+2,y-8},{x+dx+12,y-11},{x+dx+3,y-5},tint);
                quad({x+dx-10,y+9},{x+dx+3,y-5},{x+dx,y+4},{x+dx-6,y+6},tint,.86f);
            }
        } else if (i==2) {
            lotus(x,y+9,21,tint);
        } else {
            arc(x,y,10,-.44f,2.03f,2,tint);
            arc(x,y,10,pi-.44f,pi+2.03f,2,tint);
            quad({x-14,y+13},{x-2,y-2},{x+15,y-14},{x+2,y+2},tint);
        }
    }

    void abilities(const Duel& d) {
        const bool narrow=w<1160;
        const float spacing=narrow?.15f*w:142.f;
        const float first=narrow?w*.456f:w-560;
        const float rail=std::min(w*.23f,333.f);
        const float left=narrow?.052f*w:72;
        const float leftWidth=first-spacing*.55f-left;
        wash(0,900,w,-142,Ink,.97f,.56f);
        wash(0,758,w,-74,Ink,.56f,0);
        text(TEXT("Лунный клинок"),left,779,28,Paper,true,false,leftWidth);
        meter(left+4,811,rail,d.hp*.01f,d.hp<=25?Coral:0xf0bb5f,d.hurt());
        wash(left,827,rail,6,Ink,.94f,.94f);
        wash(left,828,rail*sat(d.stamina*.01f),4,d.t-d.energyAt<.6f?Coral:Jade,.94f,.94f);
        text(d.airborne?TEXT("Пробел / X   Высота     F   На землю"):TEXT("WASD   Ходьба     F   Взлететь"),
             left,865,18,Paper,false,false,leftWidth);

        constexpr const TCHAR* keys[]={TEXT("ПКМ"),TEXT("Shift"),TEXT("E"),TEXT("Q")};
        constexpr const TCHAR* names[]={TEXT("Печать"),TEXT("Рывок"),TEXT("Лотос"),TEXT("Разлом")};
        const bool free=d.t>=d.exhausted && d.t-d.damageAt>.273f && d.t-d.dashAt>.43f && d.t-d.castTime>.48f;
        const bool active[]={free && d.swing()>.69f && d.stamina>=18,
            d.stamina>=18 && d.t-d.dashAt>.66f && d.t-d.damageAt>.15f && (d.swing()>.53f || d.swing()<.16f),
            free && d.swing()>.72f && d.spirit>=.45f && d.t-d.castTime>2.65f && !d.ready(),
            d.ready() && d.targetError()<2.3f};
        for (int i=0;i<4;i++) {
            const float x=first+i*spacing, span=std::min(55.f,spacing*.42f);
            const int tint=active[i]?Gold:Ash;
            const float pulse=i==0?d.guard():i==1?d.dash():i==2?sstep(.77f,0,d.t-d.castTime):
                              d.ready()?.73f+.25f*sinf(d.t*5):0;
            if (pulse>0) arc(x,759,19,0,tau,2.4f,Gold,pulse);
            actionIcon(i,x,759,pulse>.5f?Paper:tint);
            text(keys[i],x,792,19,tint,false,true,span*2);
            rule(x,811,span,tint,active[i]?.96f:.54f);
            jewel(x,811,active[i]?4:2,tint);
            text(names[i],x,832,26,active[i]?Paper:Ash,true,true,span*2);
            if (i==2 || (i==1 && d.t-d.dashAt<.66f)) {
                const float fill=i==2?sat(d.spirit/.45f):sat((d.t-d.dashAt)/.66f);
                wash(x-span*.85f,854,span*1.7f,4,Ash,.36f,.36f);
                wash(x-span*.85f,854,span*1.7f*fill,4,i==2?Jade:Gold,1,1);
                if (i==2 && d.t-d.castTime<2.65f)
                    wash(x-span*.85f,863,span*1.7f*sat((d.t-d.castTime)/2.65f),2,Gold,1,1);
            }
        }
    }

    void hint(const Duel& d) {
        const TCHAR* prompt=nullptr;
        int color=Gold;
        if (d.denyAt!=denial) {
            denial=d.denyAt;
            deniedFinisher=(d.prev&Rift)!=0;
        }
        if (d.ready())
            prompt=d.targetError()<2.3f?TEXT("Q    Разрезать небеса"):TEXT("Наведи прицел на стража и нажми Q");
        else if (d.ai==Intent::Horizon && d.untill()>0) {
            prompt=d.airborne?TEXT("Пробел / X   Уйди с высоты удара"):TEXT("F    Взлети или уйди рывком");
            color=Coral;
        } else if (d.ai==Intent::Crush && d.untill()>0) {
            prompt=TEXT("Shift    Уйди из алого круга"); color=Coral;
        } else if (d.t-d.returnAt<.43f)
            prompt=TEXT("Ответное копьё");
        else if (d.sidestepped())
            prompt=TEXT("ЛКМ    Верни удар копьём");
        else if (d.t-d.parryAt<.76f)
            prompt=TEXT("Отражено    ·    ЛКМ   Контрудар");
        else if (d.t-d.evadeAt<.67f)
            prompt=TEXT("Уклонение    ·    ЛКМ   Контрудар");
        else if (d.t-d.energyAt<.7f)
            prompt=TEXT("Переведи дыхание");
        else if (d.t-d.denyAt<.7f)
            prompt=deniedFinisher?TEXT("Сначала разрушь печать стража"):
                d.t-d.castTime<2.65f?TEXT("Лотос восстанавливается"):TEXT("Наполни лотос ударами");
        else if (d.ai==Intent::Spears && d.untill()<.46f && d.untill()>-.54f) {
            prompt=TEXT("Shift   Уйди от залпа в сторону"); color=Coral;
        } else if (d.phase2 && d.t-d.ascentTime<5 && !d.airborne)
            prompt=TEXT("F     Поднимись вслед за стражем");
        else if (d.airborne && d.t-d.arrival<2.1f)
            prompt=TEXT("Пробел   Выше       X   Ниже");
        else if (d.engaged && d.attack<2 && d.untill()<.66f && d.untill()>0 && d.ai!=Intent::Spears)
            prompt=TEXT("ПКМ     Отрази перед ударом");
        else if (d.engaged && d.t-d.lotusAt>2.65f && d.spirit>=.45f && d.spirit<.57f && d.t-d.hitAt<1.f)
            prompt=TEXT("E    Лотос готов");
        else if (d.engaged && d.t-d.engageAt<3.2f)
            prompt=TEXT("Зажми ЛКМ и отпусти для копья");
        else if (!d.engaged && d.t<4)
            prompt=TEXT("Tab   Захват цели      ·      P   Все приёмы");
        if (!prompt) return;
        const float span=std::min(239.f,mid-26);
        wash(mid-span,685,span*.32f,51,Ink,0,.84f,true);
        wash(mid-span*.68f,685,span*1.36f,51,Ink,.84f,.84f);
        wash(mid+span*.68f,685,span*.32f,51,Ink,.84f,0,true);
        rule(mid,735,span*.88f,color);
        text(prompt,mid,710,21,color,false,true,span*1.76f);
    }

    void layout(const Duel& d,const UCanvas& canvas) {
        if (d.state==State::Title) { stamp=-2; title(d); return; }
        if (d.paused || d.over()) {
            stamp=d.paused?-1:d.state==State::Won?-3:-4;
            menu(d);
            return;
        }
        if (d.hide) return;
        if (d.ult()>=0 || d.revealing()) {
            wash(0,0,w,73,Ink,.85f,0);
            wash(0,900,w,-73,Ink,.85f,0);
            return;
        }
        stamp=d.t;
        if (!d.engaged) {
            wash(0,0,w,125,Ink,.84f,.54f);
            wash(0,125,w,65,Ink,.54f,0);
            text(TEXT("Двор восходящего лотоса"),mid,56,39,Paper,true);
            rule(mid,91,211);
            jewel(mid,91,4,Gold);
            text(d.t<4?TEXT("Подойди к стражу или нажми ЛКМ для выстрела"):
                 TEXT("Мышь   Наведение       ·       ЛКМ   Выстрел       ·       Удерживай для усиления"),
                 mid,120,20);
        } else {
            wash(0,0,w,135,Ink,.83f,0);
            text(d.ready()?TEXT("Печать сломлена"):d.phase2?TEXT("Владыка багровых небес"):
                 TEXT("Страж багровых врат"),mid,41,33,Paper,true);
            const float width=std::min(w*.39f,638.f), x=mid-.5f*width;
            meter(x,73,width,d.seal*.01f,0xdf4639,sstep(.32f,.03f,d.t-d.hitAt));
            jewel(x+width+6,73,6,Gold);
            if (!d.phase2) jewel(x+.55f*width,73,4,Gold);
            if (d.poise>0 && !d.ready()) {
                const float length=.5f*width*sat(d.poise*.01f);
                wash(mid-length,84,2*length,2,Gold,.92f,.92f);
            }
        }
        target(d,canvas);
        abilities(d);
        hint(d);
    }
};
} // namespace RiftCanvas

struct FRiftUI::FNative : RiftCanvas::Page {};

FRiftUI::FRiftUI() = default;
FRiftUI::~FRiftUI() = default;

void FRiftUI::Draw(AHUD* HUD,UCanvas* Canvas,const rift::Duel& D,const char* LabelsRoot)
{
    if (!HUD || !Canvas || !Canvas->Canvas || Canvas->SizeX<=0 || Canvas->SizeY<=0) return;
    if (!Native) Native=MakeUnique<FNative>();
    Native->setup(LabelsRoot);
    Native->scale=Canvas->SizeY/900.f;
    Native->w=Canvas->SizeX/Native->scale;
    Native->mid=Native->w*.5f;
    Native->triangles.Reset();
    Native->lines.Reset();
    Native->layout(D,*Canvas);
    Native->render(*Canvas);
}
