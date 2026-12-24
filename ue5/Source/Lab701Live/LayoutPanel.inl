if(P->bLibrary){
    const double Width=465.,Height=532.,X=Right-Width,Y=86.;
    const bool Viewing=!P->PreviewFile.IsEmpty();
    const auto& State=Viewing?P->Preview:P->Layout;
    const int Count=P->Order.Num()-(State.Tray.Exists()?0:1)-State.Stored.Num();
    const bool TrayLive=State.Tray.Exists()&&!P->IsStored(P->TrayID,State);
    const int Total=P->Favorites.Num(),PageSize=ALabController::FavoriteRows;
    const int Pages=FMath::Max(1,(Total+PageSize-1)/PageSize);
    Panel(X,Y,Width,Height);Register(99,X,Y,Width,Height);
    Mark(X,Y,Width);
    Icon(1500,X+27,Y+22,Amber,1.05);
    Text(TEXT("布局库"),X+47,Y+22,White,15.,false);
    Text(TEXT("收藏与分享"),X+132,Y+22,Grey,11.,false);
    Key(1500,X+Width-75,Y+6,62,TEXT("关闭"),false,32.);
    auto Short=[](FString Name,int Max){
        return Name.Len()<=Max?Name:Name.Left(Max-1)+TEXT("…");
    };
    if(Viewing){
        Text(TEXT("预览"),X+17,Y+66,Amber,12.,false);
        Text(Short(P->PreviewName,17),X+63,Y+66,White,12.5,false);
        Box(X+Width-106,Y+52,90,28,Band);
        Key(1505,X+Width-106,Y+52,90,TEXT("返回当前"),false,28.);
    }else{
        Box(X+17,Y+63,6,6,Tint(Ice,.65f+Beat*.35f));
        Text(TEXT("当前布局"),X+31,Y+66,White,13.,false);
        Text(TEXT("实时俯视图"),X+196,Y+66,Grey,11.5);
    }
    // All previews use the same room-space coordinates as placement and the sand editor.
    const double MX=X+16,MY=Y+88,MW=241,MH=150;
    Box(MX,MY,MW,MH,Dark);
    for(int i=1;i<=15;i++)Box(MX+15*i,MY,1,MH,Band);
    for(int i=1;i<10;i++)Box(MX,MY+15*i,MW,1,Band);
    auto MapPoint=[&](FVector2D V){
        return FVector2D(MX+FMath::Clamp(120.5+(V.X-30.)*.275,4.,MW-4.),
                         MY+FMath::Clamp(75.-(V.Y-487.5)*.275,4.,MH-4.));
    };
    auto Stroke=[&](FVector2D U,FVector2D V,FLinearColor C,double Thick=1.){
        auto A=MapPoint(U),B=MapPoint(V);Line(A.X,A.Y,B.X,B.Y,C,Thick);
    };
    auto Outline=[&](FVector2D P0,FVector2D Half,double Angle,FLinearColor C,double Thick){
        const auto A=FVector2D(Half.X,0).GetRotated(Angle),B=FVector2D(0,Half.Y).GetRotated(Angle);
        Stroke(P0-A-B,P0+A-B,C,Thick);Stroke(P0+A-B,P0+A+B,C,Thick);
        Stroke(P0+A+B,P0-A+B,C,Thick);Stroke(P0-A+B,P0-A-B,C,Thick);
    };
    Outline({30,487.5},{394,251.5},0,Muted,1.);
    for(int r=0;r<2;r++){
        const auto& Rail=P->Rail[r];
        const FVector Base=P->Original.Objects[55+r].P-Rail.Origin;
        for(double d=0;d<Rail.Total;d+=23.)
            Stroke(FVector2D(Base+Rail.At(d)),FVector2D(Base+Rail.At(d+12.)),Edge,1.);
    }
    for(int layer=0;layer<2;++layer)for(int k:P->Order){
        if(k==P->TrayID||k==55||k==56||P->IsStored(k,State))continue;
        const auto& U=P->Parts[k];const auto& N=State.Objects[k];
        const FVector2D Center(N.P),At=MapPoint(Center);
        if((N.Parent>=0)!=(layer>0))continue;
        if(N.Parent>=0){
            Box(At.X-1.4,At.Y-1.4,2.8,2.8,White);continue;
        }
        const auto C=U.Type==EItem::Desk?Ice:U.Type==EItem::Chair?White:U.Type==EItem::Cabinet?FLinearColor(.18f,.32f,.83f):Muted;
        const auto Half=FVector2D(U.Extent)*.92;
        if(U.Type==EItem::Desk||U.Type==EItem::Cabinet){
            const auto A=FVector2D(Half.X,0).GetRotated(N.Angle),B=FVector2D(0,Half.Y).GetRotated(N.Angle);
            const bool Desk=U.Type==EItem::Desk;
            Quad(MapPoint(Center-A-B),MapPoint(Center+A-B),MapPoint(Center+A+B),MapPoint(Center-A+B),
                 Desk?Hover:Band,Desk?BlueDark:Hover);
        }
        Outline(Center,Half,N.Angle,C,U.Type==EItem::Desk?1.45:1.1);
        if(U.Type==EItem::Chair)Box(At.X-2,At.Y-2,4,4,Muted);
    }
    for(int r=0;r<2;r++)if(!P->IsStored(55+r,State)){
        const auto& Track=P->Rail[r];
        auto At=MapPoint(FVector2D(P->Original.Objects[55+r].P+Track.At(State.Pose[r].Distance)-Track.Origin));
        Box(At.X-4,At.Y-4,8,8,Blue);Box(At.X-2,At.Y-2,4,4,White);
    }
    if(TrayLive){
        auto& N=State.Objects[P->TrayID];auto& Loop=State.Tray.Ring;
        auto Corner=[&](int i){return FVector2D(N.P)+Loop[i%Loop.Num()].GetRotated(N.Angle);};
        TArray<double> Intersections;
        for(double v=MY+3;v<MY+MH-3;v+=3.){
            Intersections.Reset();
            for(int i=0;i<Loop.Num();++i){
                const auto A=MapPoint(Corner(i)),B=MapPoint(Corner(i+1));
                if((A.Y>v)!=(B.Y>v))Intersections.Add(A.X+(B.X-A.X)*(v-A.Y)/(B.Y-A.Y));
            }
            Intersections.Sort();
            for(int j=0;j+1<Intersections.Num();j+=2)Box(Intersections[j],v,Intersections[j+1]-Intersections[j],1.4,Tint(Amber,.43f));
        }
        for(int i=0;i<Loop.Num();i++)Stroke(Corner(i),Corner(i+1),Amber,2.1);
    }
    for(int i=0;i<4;i++){
        const double U=i%2?MX+MW:MX,V=i>=2?MY+MH:MY;
        Line(U,V,U+(i%2?-6:6),V,Ice,1.3);Line(U,V,U,V+(i>=2?-6:6),Ice,1.3);
    }

    const double Side=X+277;
    Text(TEXT("场景中"),Side,Y+101,Grey,11.5,false);
    Text(TEXT("已收纳"),Side+94,Y+101,Grey,11.5,false);
    Text(FString::Printf(TEXT("%02d"),Count),Side,Y+130,White,21.,false);
    Text(FString::Printf(TEXT("%02d"),State.Stored.Num()),Side+94,Y+130,Ice,21.,false);
    Box(Side,Y+155,169,1,Edge);
    Box(Side,Y+174,7,7,TrayLive?Amber:Muted);
    Text(TrayLive?TEXT("实验沙盘"):State.Tray.Exists()?TEXT("沙盘已收纳"):TEXT("未放置沙盘"),Side+15,Y+177,White,12.,false);
    if(State.Tray.Exists()){
        const auto Size=State.Tray.Bounds().GetSize();
        Text(FString::Printf(TEXT("%.1f × %.1f cm"),Size.X,Size.Y),Side,Y+203,TrayLive?Amber:Grey,12.,false);
        Text(FString::Printf(TEXT("%d 个顶点    %.2f m²"),State.Tray.Ring.Num(),State.Tray.Area()*.0001),Side,Y+225,Grey,11.5,false);
    }else Text(TEXT("按 B 添加实验沙盘"),Side,Y+209,Grey,11.5,false);
    auto MainButton=[&](int Id,int n,const TCHAR* Caption,int Symbol){
        const double U=X+16+n*147.,V=Y+252;
        Register(Id,U,V,139,38);
        if(n==0)Light(U,V,139,38,P->Pressed==Id);
        else Box(U,V,139,38,P->Hot==Id?Hover:Band);
        if(P->Hot==Id)Box(U,V+36,139,2,Ice);
        if(Symbol)Icon(Symbol,U+25,V+19,Symbol==1500&&n!=0?Amber:White,.9);
        Text(Caption,U+(Symbol?81:69.5),V+19,White,12.);
    };
    if(Viewing){
        MainButton(1504,0,TEXT("应用布局"),0);
        MainButton(1501,1,TEXT("收藏副本"),1500);
        MainButton(1502,2,TEXT("导出预览"),1502);
    }else{
        MainButton(1501,0,TEXT("收藏当前"),1500);
        MainButton(1502,1,TEXT("导出当前"),1502);
        MainButton(1503,2,TEXT("导入文件"),1503);
    }
    Text(FString::Printf(TEXT("我的收藏    %d"),Total),X+17,Y+315,White,13.,false);
    Key(1508,X+289,Y+299,58,TEXT("刷新"),false,31.);
    Register(1509,X+350,Y+299,99,31);
    if(P->Hot==1509)Box(X+350,Y+299,99,31,Hover);
    Icon(1509,X+363,Y+314,Ice,.9);Text(TEXT("打开目录"),X+409,Y+315,Ice,11.4);
    Box(X+16,Y+335,Width-32,1.,Edge);
    if(!Total){
        Icon(1509,X+Width*.5,Y+380,Ice,1.6);
        Text(TEXT("还没有收藏的布局"),X+Width*.5,Y+416,White,14.);
        Text(TEXT("给方案起个名字，随时可以切换回来"),X+Width*.5,Y+445,Grey,11.7);
    }
    for(int r=0;r<PageSize;r++){
        int i=P->LibraryPage*PageSize+r;
        if(!P->Favorites.IsValidIndex(i))break;
        const auto& Item=P->Favorites[i];
        bool Active=Viewing&&Item.File==P->PreviewFile;
        const double V=Y+340+r*36.;
        Register(1520+r,X+16,V,Width-32,34);
        if(Active||P->Hot==1520+r)Box(X+16,V,Width-32,34,Active?Tint(Blue,.29f):Hover);
        else if(r%2)Box(X+16,V,Width-32,34,Tint(Band,.60f));
        if(Active)Box(X+16,V,3,34,Ice);
        Icon(1500,X+33,V+17,Active?Amber:Ice,.78);
        Text(Short(Item.Title,14),X+54,V+17,White,12.,false);
        Text(Item.Stamp,X+327,V+17,Grey,10.75);
        Text(Active?TEXT("返回"):TEXT("预览"),X+419,V+17,Active?Amber:Ice,11.5);
    }
    Box(X+16,Y+486,Width-32,1.,Edge);
    if(Pages>1){
        if(P->LibraryPage>0)Key(1506,X+12,Y+492,75,TEXT("上一页"),false,32.);
        else Text(TEXT("上一页"),X+50,Y+508,Muted,11.5);
        Text(FString::Printf(TEXT("%d  /  %d"),P->LibraryPage+1,Pages),X+117,Y+508,White,11.5);
        if(P->LibraryPage+1<Pages)Key(1507,X+147,Y+492,75,TEXT("下一页"),false,32.);
        else Text(TEXT("下一页"),X+184,Y+508,Muted,11.5);
        Text(TEXT("点名称预览   ·   滚轮翻页"),X+343,Y+508,Grey,11.);
    }else Text(Viewing?TEXT("仅预览   ·   应用后可按 Ctrl + Z 撤销"):TEXT("分享导出的 JSON 文件，对方可在这里导入"),X+Width*.5,Y+508,Grey,11.5);
}
