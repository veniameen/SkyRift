// Included inside RiftFiligree after RiftCuirass.inl. Coordinates are in the
// FBX bind pose, in centimetres above the eyes. +Y faces the portrait camera.
[[maybe_unused]] static void Crown(Sheet& Metal,Sheet& Embers,bool Boss)
{
    if(!Boss)return;
    using Armour::Arch;
    const C Onyx(.019f,.009f,.019f),Wine(.15f,.012f,.026f),Ruby(.74f,.008f,.029f);
    const C Rim(.58f,.33f,.284f),Silver(.82f,.647f,.556f),Fire(1.f,.029f,.048f);
    for(int Sign:{-1,1})
    {
        auto Pin=[&](double X,double Y,double H){return V(Sign*X,Y,187.4+H);};

        // The large feathers have a dark solid spine, a folded front with
        // narrow polished edges and a garnet channel that ends before the tip.
        auto Feather=[&](const Arch& Spine,double Width,double Twist,bool Inset)
        {
            Armour::Thorn(Metal,Spine,Width*.87,Width*.36,Onyx,Wine,Twist*Sign,17);
            auto Face=[&](double T)
            {
                return Spine(T)+V::RightVector*(Width*.31*(1.-T));
            };
            Metal.Blade(Face,Width,Width*.35,Rim,Onyx,.056,V::RightVector,18);
            if(!Inset)return;
            auto Channel=[&](double T)
            {
                const double U=.065+.774*T;
                const double Rise=FMath::Pow(FMath::Sin(UE_DOUBLE_PI*(.15+.85*U)),.84)*(1.-.4*U);
                return Face(U)+V::RightVector*(Width*.36*Rise+.014);
            };
            Metal.Blade(Channel,Width*.285,Width*.088,Wine,Ruby,.14,V::RightVector,13);
            auto Glint=[&](double T){return Channel(T)+V::RightVector*(.018+Width*.083*(1.-T*T));};
            Embers.Brush(Glint,Width*.082,Fire,.34,12);
        };
        auto Tendril=[&](const Arch& Spine,double Width,bool Bright=false)
        {
            Armour::Thorn(Metal,Spine,Width,Width*.63,Bright?Wine:Onyx,
                          Bright?Silver:Rim,.64*Sign,12);
        };

        // A brow band bends around the head to the ear. The twin hooks frame
        // the mark on the forehead and leave the central hairline exposed.
        const Arch Band{Pin(.22,12.42,4.82),Pin(4.37,12.83,6.57),
                        Pin(9.46,10.45,3.98),Pin(9.03,1.14,2.52)};
        Armour::Thorn(Metal,Band,.88,.53,Onyx,Rim,.46*Sign,21);
        Tendril({Pin(4.55,12.01,5.17),Pin(2.95,12.83,4.42),
                 Pin(.58,12.67,6.13),Pin(.17,12.09,3.79)},.49,true);
        Tendril({Pin(3.64,12.66,5.31),Pin(2.15,12.74,4.73),
                 Pin(1.38,12.31,3.01),Pin(1.02,12.16,4.56)},.31);
        Tendril({Pin(6.39,11.06,5.31),Pin(6.46,10.31,3.17),
                 Pin(4.33,10.84,3.45),Pin(4.78,10.31,1.88)},.48);
        Tendril({Pin(6.06,11.28,4.79),Pin(5.41,11.48,3.09),
                 Pin(3.61,11.75,4.18),Pin(3.12,11.88,3.12)},.25,true);

        // Tall inner flames turn back at the tips. Their forks are offset
        // in depth so that the openwork still reads in three-quarter views.
        const Arch Spire{Pin(.37,12.51,4.68),Pin(2.37,13.07,8.17),
                         Pin(.03,12.76,11.68),Pin(3.35,7.44,17.42)};
        Feather(Spire,.80,-.48,true);
        Tendril({Spire(.28),Pin(.63,12.97,9.21),
                 Pin(.47,12.07,11.54),Pin(1.51,11.09,12.38)},.36,true);
        Feather({Spire(.52),Pin(2.86,12.48,11.21),
                 Pin(2.84,11.96,14.54),Pin(5.26,7.31,15.87)},.57,.54,false);
        const Arch Wing{Pin(1.39,12.67,5.51),Pin(3.53,13.25,8.64),
                        Pin(8.57,11.94,8.53),Pin(9.87,4.38,15.02)};
        Feather(Wing,1.17,.57,true);
        Feather({Wing(.43),Pin(5.63,12.58,10.48),
                 Pin(7.23,11.05,11.85),Pin(6.56,8.68,14.33)},.65,-.65,false);
        Tendril({Wing(.64),Pin(8.39,10.63,11.28),
                 Pin(9.78,8.38,11.36),Pin(11.13,5.01,13.19)},.39,true);

        // Low swept prongs widen the silhouette at the temples. The final
        // hook points back into the headband instead of covering the brow.
        const Arch Sweep{Pin(4.74,11.93,5.23),Pin(7.21,11.77,8.74),
                         Pin(11.78,8.37,6.03),Pin(13.71,2.73,9.67)};
        Feather(Sweep,.97,-.39,true);
        Feather({Sweep(.32),Pin(8.71,11.12,7.46),
                 Pin(10.49,8.01,10.53),Pin(11.84,6.74,10.73)},.57,.51,false);
        Feather({Pin(5.25,11.65,4.37),Pin(7.81,10.72,6.49),
                 Pin(9.36,8.41,4.24),Pin(11.39,4.63,6.38)},.72,.44,false);
        Tendril({Pin(6.32,11.47,5.33),Pin(8.16,11.04,4.58),
                 Pin(8.12,10.74,7.21),Pin(6.73,11.73,6.18)},.27,true);

        // Pierced scrolls and a pair of long, tilted garnets. Their sockets
        // rise off the band to leave a strip of shadow beneath each setting.
        const Arch Socket{Pin(2.68,12.84,7.39),Pin(1.42,13.24,10.48),
                          Pin(4.93,12.62,10.95),Pin(5.14,10.78,13.72)};
        Feather(Socket,.67,.36,false);
        Tendril({Pin(4.19,12.43,8.29),Pin(6.44,12.79,11.31),
                 Pin(3.64,13.22,12.36),Pin(3.24,13.06,10.39)},.47,true);
        Tendril({Pin(2.34,12.94,7.18),Pin(3.82,13.36,9.41),
                 Pin(1.58,13.13,10.17),Pin(2.97,13.13,11.42)},.22,true);
        Armour::Cabochon(Metal,Embers,Pin(3.78,13.02,9.77),.74,1.50,-.43*Sign,Silver,Ruby,Fire);
        Armour::Cabochon(Metal,Embers,Pin(5.51,12.13,5.17),.44,.89,-.77*Sign,Rim,Ruby,Fire);
        Armour::Cabochon(Metal,Embers,Pin(1.27,13.02,6.21),.28,.52,-.23*Sign,Silver,Wine,Fire);
    }
}
