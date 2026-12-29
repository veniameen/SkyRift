// Dark-haired portrait, 69:55.44. The pen coordinates below are measured on
// the 1920 x 804 frame. Only the curves are retained, never the film pixels.
// Project a single layer of light. No solid sheet underneath: let the
// underlying skin, its lighting and pores remain visible through the gold.
static void InkSeal(Sheet& Arc)
{
    constexpr double Centre=971.5;
    const C Amber(1.f,.29f,.007f);
    const C Leaf(1.f,.514f,.035f),Flash(1.f,.762f,.113f);
    auto Skin=[](P Q)
    {
        constexpr double Pitch=.2217,Scale=50.25;
        const double X=(Q.X-971.5)/Scale;
        const double Side=FMath::Abs(X);
        const double Height=(339.-Q.Y)/Scale;
        // The posed brow sits in front of the neutral FBX, most noticeably
        // at the medial ends. Follow the surface along the camera ray
        // over that shelf, including the point just over the inner canthus.
        auto Ease=[](double T)
        {
            const double U=FMath::Clamp(T,0.,1.);
            return U*U*(3.-2.*U);
        };
        const double Brow=Ease((Q.Y-244.)/36.)*Ease((365.-Q.Y)/29.);
        const double Lift=Brow*(.31+.46*Ease((Side-.18)/.95))*
            (.54+.46*Ease((5.65-Side)/1.44));
        double Z=Height,Y=9.79;
        // Project oblique traces back onto the brow and malar surface. The
        // new cheek pads add depth below the eyes, fading into the temples.
        for(int Iteration=0;Iteration<3;++Iteration)
        {
            const double Cheek=FMath::Clamp((-Z-.36)*.85,0.,1.);
            const double Pad=Cheek*FMath::Clamp((Side-2.75)*.20,0.,.46);
            // Follow the turn of the cheek rather than carrying the full
            // clearance of the centre line out to the temple.
            const double Temple=Ease((Side-3.63)/1.62);
            Y=Relief(false,X,Z)+Pad+.174+.095*Cheek+Lift
                -Temple*(.105+.32*Cheek+.18*Brow);
            Z=(Height+(Y-9.79)*FMath::Sin(Pitch))/FMath::Cos(Pitch);
        }
        return V(X,Y,172.725+Z);
    };
    // Widths are the full pen widths in the source frame, with independent
    // entry, belly and exit. A steep shoulder keeps the gilding sharp at 1x.
    int Hand=0;
    auto Pen=[&](P A,P B,P D,P E,double Start,double Belly,double End,double Heat=1.)
    {
        auto Project=[&](P Q)
        {
            if(Hand==1)
            {
                const double Drift=FMath::Clamp((Q.Y-180.)/240.,0.,1.);
                Q.X=2.*Centre-Q.X-1.6*Drift;
                Q.Y-=2.2+1.9*Drift;
            }
            Q.Y+=6.*FMath::Clamp((Q.Y-116.)/150.,0.,1.)*FMath::Clamp((421.-Q.Y)/65.,0.,1.);
            return Q;
        };
        A=Project(A);B=Project(B);D=Project(D);E=Project(E);
        const int Steps=FMath::Clamp(FMath::CeilToInt(((B-A).Size()+(D-B).Size()+(E-D).Size())*.295),6,29);
        for(int I=0;I<=Steps;++I)
        {
            const double T=double(I)/Steps,U=1.-T;
            const P At=Curve(A,B,D,E,T);
            const P Along=((B-A)*(U*U)+(D-B)*(2.*T*U)+(E-D)*(T*T)).GetSafeNormal();
            const P Across(-Along.Y,Along.X);
            const double W=.5*(Start*U*U+(4.*Belly-Start-End)*U*T+End*T*T);
            // Breaks in the pigment stay fixed in head space.
            const double Grain=FMath::Sin(At.X*.891+At.Y*.267)*
                FMath::Cos(At.Y*.994-At.X*.295);
            const double Nick=FMath::Sin(At.X*.433-At.Y*.623+Grain*2.7);
            const double Wear=Hand==0?.42:1.;
            const double Half=FMath::Max(.035,W*((Hand==0?1.13:1.215)+Wear*(.34*Grain+.185*Nick)));
            const V Here=Skin(At+Across*((.46*Grain+.24*Nick)*Wear*(4.*U*T)));
            const V Side=(Skin(At+Across)-Skin(At-Across)).GetSafeNormal();
            const V Tangent=(Skin(At+Along)-Skin(At-Along)).GetSafeNormal();
            const V N=V::CrossProduct(Tangent,Side).GetSafeNormal();
            const double Phase=At.X*.127+At.Y*.205+Along.Y*3.2+Nick*.77;
            const double Spark=FMath::Pow(.5+.5*FMath::Cos(Phase),4.);
            const double Flake=FMath::Pow(.5+.5*Nick,6.);
            const double Shine=.87*Spark+.48*Flake;
            // Break the specular response along the stroke, never across it.
            // A bevel across the stroke reads as piping even at two pixels.
            const double Strength=Heat*(Hand==0?1.29+.78*Shine:
                .46+2.38*Shine+.222*Grain+.135*Nick);
            const C Tone=Hand==0?Flash:(Shine>.53?Flash:(Grain<-.23?Amber:Leaf));
            for(int J=-2;J<=2;++J)
            {
                const double Position=J*.5;
                const V Location=Here+Side*(Position*Half/50.25);
                const double Falloff=J==0?0.:(FMath::Abs(J)==1?.052:1.);
                const int K=Arc.Add(Location,N,Tone,P(Falloff,0),P(0,Strength));
                if(I&&J>-2)Arc.Join(K,5);
            }
        }
    };

    // The central tongue curls left, splits into two different inner
    // flames and ends in a loose, hooked droplet over the bridge of the nose.
    Pen({972,133},{960,157},{974,168},{981,190},0,7.8,8,1.52);
    Pen({981,190},{992,221},{969,248},{958,260},8,6,6.6,1.52);
    Pen({958,260},{943,288},{984,295},{974,314},6.6,6.7,6,1.46);
    Pen({984,223},{985,213},{989,209},{979,195},0,3.8,4,1.35);
    Pen({1000,211},{982,225},{1000,252},{970,266},0,5,7,1.51);
    Pen({970,266},{956,279},{972,296},{984,295},7,5.4,5,1.52);
    Pen({984,295},{1004,288},{981,274},{998,249},5,5,0,1.45);
    Pen({1006,240},{1015,258},{991,260},{1006,284},0,5.6,3,1.38);
    Pen({1025,256},{1004,271},{1020,277},{1000,285},0,3.4,4,1.31);
    Pen({1000,285},{993,300},{995,291},{982,309},4,4.7,6,1.46);
    Pen({982,309},{982,319},{975,326},{970,330},6,4.1,0,1.38);
    Pen({951,223},{960,241},{934,250},{948,282},0,5.2,5.4,1.39);
    Pen({948,282},{952,303},{976,296},{968,321},5.4,6,0,1.46);
    Pen({945,245},{936,256},{934,263},{938,274},2,3.8,0,1.23);
    Pen({921,270},{945,277},{927,306},{955,298},0,3.1,3,1.31);
    Pen({1023,282},{1016,306},{1014,292},{1004,302},0,3.2,3,1.25);
    Pen({1004,302},{994,318},{995,306},{980,313},3,4,3,1.32);
    Pen({962,310},{951,325},{983,333},{973,350},0,4.3,4,1.43);
    Pen({968,338},{972,348},{976,348},{971,363},0,6,0,1.56);

    for(Hand=-1;Hand<=1;Hand+=2)
    {
        // Rolled upper tips and the long, low arc beneath them.
        Pen({893,124},{889,142},{831,128},{823,154},0,2.4,2.5);
        Pen({823,154},{818,176},{860,178},{847,165},2.5,3.2,5.4);
        Pen({847,165},{844,162},{838,161},{832,164},5.4,4.9,0);
        Pen({843,161},{865,157},{882,185},{920,178},0,1.55,2.2,.88);
        Pen({920,178},{944,174},{931,165},{923,171},2.2,3,0);
        Pen({917,178},{863,180},{817,192},{819,249},0,1.93,2.2,.91);
        Pen({819,249},{831,331},{932,314},{923,337},2.2,1.68,0,.79);
        Pen({848,191},{802,214},{799,300},{886,311},0,1.6,0,.87);
        Pen({872,188},{821,192},{798,221},{806,262},0,2.1,0,.92);
        Pen({823,226},{824,270},{842,303},{903,312},0,1.6,0,.73);

        // Flame facing the central trident. Follow the small hollow curls
        // separately so their counters survive at normal portrait scale.
        Pen({920,187},{903,200},{871,196},{901,219},0,3.4,2.1,1.14);
        Pen({911,197},{890,202},{891,213},{906,221},0,3.7,0,1.06);
        Pen({901,219},{928,249},{858,219},{872,245},2.1,1.9,0);
        Pen({916,235},{907,249},{892,244},{884,257},0,2.8,1.9,1.07);
        Pen({884,257},{862,282},{828,214},{866,208},1.9,2.75,2.2);
        Pen({866,208},{897,203},{890,224},{873,226},2.2,1.9,0);
        Pen({888,188},{841,193},{853,211},{869,207},0,1.8,1.7,.86);
        Pen({882,220},{879,194},{831,232},{867,256},0,2.2,2.7,1.08);
        Pen({867,256},{877,262},{883,253},{886,251},2.7,2,0);
        Pen({882,225},{855,218},{854,247},{870,251},0,2.3,0,1.05);
        Pen({896,251},{909,250},{907,269},{929,273},0,2.8,0,1.08);
        Pen({927,273},{910,276},{884,249},{871,273},0,2.65,2.4);
        Pen({871,273},{862,293},{901,304},{905,278},2.4,2.8,0);
        Pen({905,278},{893,268},{873,281},{888,288},0,2,0);
        Pen({896,283},{889,292},{885,285},{895,283},0,3.1,0);
        Pen({904,291},{890,325},{837,274},{873,267},0,1.68,0,.89);
        Pen({916,288},{901,303},{912,323},{930,324},0,1.53,0,.75);

        // The small lateral crest turns in on itself, with two fine
        // meanders drawn out towards the hairline behind its outer rim.
        Pen({805,263},{796,242},{800,221},{781,219},0,3.8,2.1,1.14);
        Pen({781,219},{742,210},{766,265},{805,263},2.1,2.6,0,1.09);
        Pen({799,256},{804,268},{766,235},{769,227},0,2,0);
        Pen({775,221},{797,230},{803,260},{780,247},0,2.6,2.2);
        Pen({780,247},{763,233},{777,222},{789,243},2.2,2.4,0);
        Pen({787,241},{783,244},{778,239},{777,234},0,2.05,0);
        Pen({817,197},{791,225},{767,195},{756,212},0,2.65,2.1);
        Pen({756,212},{744,231},{765,240},{754,254},2.1,2.7,0);
        Pen({817,197},{832,175},{806,161},{809,180},2.4,2.45,3);
        Pen({809,180},{809,186},{817,188},{819,185},3,2.4,0);
        Pen({815,193},{801,187},{797,171},{783,190},0,2.6,2);
        Pen({783,190},{770,207},{747,191},{743,214},2,2.45,0);
        Pen({815,198},{802,196},{800,185},{788,190},2.2,2.45,0);
        Pen({744,212},{734,230},{712,239},{702,230},0,1.8,0,.92);
        Pen({737,268},{740,242},{750,257},{756,248},0,2.9,0);
        Pen({703,260},{740,255},{701,270},{779,284},0,1.9,0);
        Pen({738,269},{778,243},{778,284},{810,293},0,2.35,0);
        Pen({757,272},{772,262},{792,284},{805,294},0,2.1,0);
        Pen({804,281},{811,255},{829,300},{812,288},0,2.9,1.9);
        Pen({812,288},{814,297},{836,312},{846,317},1.9,1.95,0);
        Pen({734,273},{761,288},{791,279},{817,306},0,1.9,0,.94);

        // A double strand follows the upper lash line, turning upwards at
        // the outer canthus. No gold spans the opening of the eyelid.
        Pen({862,344},{812,321},{765,326},{720,317},0,2.9,2.8,1.23);
        Pen({720,317},{707,313},{699,303},{687,297},2.8,2,0,1.15);
        Pen({852,338},{810,330},{760,307},{723,316},0,1.7,0,1.04);
        Pen({793,324},{767,326},{752,320},{732,323},0,1.65,0,1.12);

        // Below the eye, the upper stamp resembles a hooked bird's head.
        // Leave the short detached beak, bent neck and pointed tail open.
        Pen({682,318},{695,343},{727,402},{741,399},0,1.95,2);
        Pen({741,399},{747,395},{741,383},{777,399},2,2.15,1.85);
        Pen({777,399},{803,411},{788,420},{805,422},1.85,2.1,0);
        Pen({695,331},{714,360},{711,378},{738,399},0,1.87,0);
        Pen({701,347},{703,389},{715,370},{728,397},0,1.6,0);
        Pen({711,382},{716,395},{743,414},{747,398},0,1.85,0);
        Pen({749,398},{772,410},{770,406},{791,413},0,2.1,0);
        Pen({755,398},{792,401},{806,441},{780,427},0,2.05,2);
        Pen({780,427},{766,417},{757,418},{760,427},2,2.5,1.9);
        Pen({760,427},{762,433},{764,436},{759,441},1.9,2.4,0);
        Pen({756,421},{755,402},{778,420},{781,427},0,1.8,0);
        Pen({786,436},{802,433},{797,420},{818,424},0,2.3,0);
        Pen({797,431},{803,438},{804,428},{812,427},0,2.1,0);

        // Chased foil at the temples and long strokes tapering down the jaw.
        Pen({683,343},{692,372},{670,371},{666,385},0,4.7,0,1.22);
        Pen({667,395},{681,401},{687,424},{694,437},0,4.35,0,1.09);
        Pen({662,414},{675,437},{711,444},{704,482},0,4.9,3.2,1.14);
        Pen({704,482},{685,523},{745,539},{763,576},3.2,4.4,0,1.09);
        Pen({666,435},{681,451},{683,486},{703,506},0,2.2,0);
        Pen({680,449},{689,476},{696,471},{702,499},0,2.8,0);
        Pen({684,394},{710,438},{730,469},{717,483},0,2.25,4.8);
        Pen({717,483},{709,486},{703,480},{700,500},4.8,6.8,0,1.07);
        Pen({696,430},{718,461},{719,481},{704,482},0,1.9,2.8,1.08);
    }
}
