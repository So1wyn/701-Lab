#include "LabMode.h"
#include "Engine/Canvas.h"
#include "CanvasItem.h"
#include "Fonts/SlateFontInfo.h"
#include "Engine/Engine.h"
#include "Styling/CoreStyle.h"

void ALabHUD::DrawHUD(){
    Super::DrawHUD();
    ALabController* P=Cast<ALabController>(PlayerOwner);
    if(!P||!Canvas||!P->bReady)return;
    P->Controls.Reset();if(P->bHiddenUI)return;
    const double S=FMath::Clamp(FMath::Min(Canvas->SizeX/1360.,Canvas->SizeY/785.),.43,2.3);
    P->HUDScale=S;
    const double W=Canvas->SizeX/S,H=Canvas->SizeY/S,CX=W*.5;
    // Graphite instruments, blue selections, amber focus. Values are in linear color.
    const FLinearColor Glass(.0048f,.0074f,.016f,.965f),Ice(.305f,.515f,1.f,1),White(.945f,.96f,1,1),
        Grey(.50f,.59f,.76f,1),Dark(.002f,.005f,.016f,1),Hover(.042f,.068f,.145f,1),
        Blue(.041f,.135f,.89f,1),BlueDark(.019f,.066f,.48f,1),Amber(1.f,.48f,.083f,1),
        Edge(.067f,.098f,.165f,1),Band(.014f,.022f,.047f,1),Muted(.24f,.31f,.445f,1.f);
    const double Beat=.5+.5*FMath::Sin(FPlatformTime::Seconds()*3.2);
    auto Box=[&](double X,double Y,double A,double B,FLinearColor Color){DrawRect(Color,X*S,Y*S,A*S,B*S);};
    auto Line=[&](double X,double Y,double A,double B,FLinearColor Color,double T=1.5){DrawLine(X*S,Y*S,A*S,B*S,Color,T*S);};
    auto Tint=[](FLinearColor C,float A){C.A=A;return C;};
    auto Panel=[&](double X,double Y,double A,double B){
        Box(X-2,Y+5,A+4,B,FLinearColor(0,0,0,.11f));
        Box(X,Y+2,A,B,FLinearColor(0,0,0,.19f));
        Box(X,Y,A,B,Glass);
        Box(X,Y,A,1,FLinearColor(.55f,.67f,1.f,.31f));
        Box(X,Y+1,1,B-1,Tint(Grey,.15f));Box(X+A-1,Y+1,1,B-1,Tint(Grey,.12f));
        Box(X,Y+B-1,A,1,Tint(Grey,.12f));
    };
    // Vertex colors keep long button gradients continuous at every DPI.
    auto Quad=[&](FVector2D A,FVector2D B,FVector2D C,FVector2D D,FLinearColor L,FLinearColor R){
        FCanvasUVTri T;
        T.V0_UV=T.V1_UV=T.V2_UV=FVector2D::ZeroVector;
        T.V0_Pos=A*S;T.V1_Pos=B*S;T.V2_Pos=C*S;T.V0_Color=L;T.V1_Color=T.V2_Color=R;
        FCanvasUVTri U=T;U.V1_Pos=C*S;U.V2_Pos=D*S;U.V2_Color=L;
        Canvas->K2_DrawTriangle(nullptr,{T,U});
    };
    auto Light=[&](double X,double Y,double A,double B,bool Down=false){
        Quad({X,Y},{X+A,Y},{X+A,Y+B},{X,Y+B},Down?Blue:BlueDark,Down?Ice:Blue);
        Box(X,Y,A,1,Tint(Ice,.68f));Box(X,Y+B-2,A,2,Tint(Ice,.43f));
    };
    auto Text=[&](FString Value,double X,double Y,FLinearColor Color,double Size=13.,bool Center=true){
        auto Font=FCoreStyle::GetDefaultFontStyle(Size>=15.?"Bold":"Regular",FMath::Max(7,FMath::RoundToInt(Size*S)));
        FCanvasTextItem Item(FVector2D(X*S,Y*S),FText::FromString(Value),Font,Color);
        Item.Font=GEngine->GetLargeFont();
        Item.bCentreX=Center;Item.bCentreY=true;Canvas->DrawItem(Item);
    };
    auto Register=[&](int32 Id,double X,double Y,double A,double B){
        P->Controls.Add(FControl701{FBox2D(FVector2D(X*S,Y*S),FVector2D((X+A)*S,(Y+B)*S)),Id});
    };
    auto Key=[&](int32 Id,double X,double Y,double A,FString Title,bool On=false,double Height=36.){
        Register(Id,X,Y,A,Height);
        if(On)Light(X,Y,A,Height,P->Pressed==Id);
        else if(P->Hot==Id){Box(X,Y,A,Height,Hover);Box(X,Y+Height-2,A,2,Ice);}
        const bool Warning=Id==103||Id==14||Id==106;
        Text(Title,X+A*.5,Y+Height*.5,P->Hot==Id&&Warning?Amber:White,12.);
    };
    auto Icon=[&](int Id,double U,double V,FLinearColor C,double Z=1.){
        auto L=[&](double x,double y,double a,double b){Line(U+x*Z,V+y*Z,U+a*Z,V+b*Z,C,1.55*Z);};
        if(Id==1500){
            for(int i=0;i<10;++i){
                const double A=i*UE_PI/5.,B=A+UE_PI/5.,r=i%2?4.6:10.,t=i%2?10.:4.6;
                L(r*FMath::Sin(A),-r*FMath::Cos(A),t*FMath::Sin(B),-t*FMath::Cos(B));
            }
        }else if(Id==100){
            L(-8,-8,4,-8);L(-8,-8,-8,8);L(-8,8,-3,8);L(8,-2,8,8);L(8,8,2,8);
            L(-8,0,-3,0);L(-2,-2,5,-9);L(5,-9,8,-6);L(8,-6,1,1);L(1,1,-3,2);L(-3,2,-2,-2);
        }else if(Id==400){
            L(-7,-8,7,-8);L(-7,8,7,8);L(-7,-8,-7,8);L(7,-8,7,8);L(-7,0,7,0);L(-2,-5,2,-5);L(-2,3,2,3);
        }else if(Id==700){
            L(-9,-7,9,-7);L(-9,-7,-9,-3);L(9,-7,9,-3);L(-9,-3,9,-3);L(-7,-3,-7,8);L(7,-3,7,8);L(-7,8,7,8);L(-3,1,3,1);
        }else if(Id==10||Id==11){
            int d=Id==10?1:-1;
            L(-8*d,-2,4*d,-2);L(-8*d,-2,-3*d,-7);L(-8*d,-2,-3*d,3);
            L(4*d,-2,7*d,1);L(7*d,1,7*d,6);
        }else if(Id==1502||Id==1503){
            int d=Id==1502?1:-1;L(-8,2,-8,8);L(-8,8,8,8);L(8,8,8,2);
            L(0,-8,0,3);L(-4,-2-d,0,-2-5*d);L(4,-2-d,0,-2-5*d);
        }else if(Id==1509){
            L(-9,-6,-2,-6);L(-2,-6,1,-3);L(1,-3,9,-3);L(9,-3,9,7);L(-9,7,9,7);L(-9,-6,-9,7);L(-9,0,9,0);
        }else if(Id==19||Id==20){
            for(int i=0;i<20;i++){
                const double A=i*UE_PI/10.,B=(i+1)*UE_PI/10.;
                L(9*FMath::Cos(A),6*FMath::Sin(A),9*FMath::Cos(B),6*FMath::Sin(B));
            }
            Box(U+(Id==19?-2:5),V-2,4,4,C);
        }
    };
    auto Mark=[&](double X,double Y,double A,bool Trim=true){
        Box(X+1,Y+1,A-2,43,Tint(Blue,.102f));Box(X,Y,4,44,Blue);
        Box(X+1,Y+44,A-2,1,Edge);
        if(Trim)for(int i=0;i<3;i++)Line(X+A-103+6*i,Y+27,X+A-98+6*i,Y+17,i==2?Ice:Edge,2);
    };
    const bool Rig=P->IsRig();
    if(Rig&&P->bShowRail){
        FTrack701& T=P->Rail[P->Selected-55];
        auto UEP=[](FVector V){const double C=.72837,L=.68518,N=FMath::Sqrt(C*C+L*L);return FVector((V.X*C+V.Y*L)/N,(-V.X*L+V.Y*C)/N,V.Z-5.);};
        for(double D=0;D<T.Total;D+=13.){
            FVector2D A,B;
            if(P->ProjectWorldLocationToScreen(UEP(T.At(D)),A)&&P->ProjectWorldLocationToScreen(UEP(T.At(D+7.)),B)&&(B-A).Size()<220*S)
                DrawLine(A.X,A.Y,B.X,B.Y,Tint(Ice,.85f),2.f*S);
        }
    }
    int32 Chosen=P->Valid(P->Selected)?P->Selected:P->Hover;
    if(P->Valid(Chosen)){
        auto* A=P->Parts[Chosen].Actor;
        FBox Bounds=A->GetComponentsBoundingBox(true);
        if(Chosen==55||Chosen==56)if(auto* Payload=P->Parts[Chosen==55?124:134].Actor)Bounds+=Payload->GetComponentsBoundingBox(true);
        FBox2D Frame(ForceInit);FVector2D Pt;
        for(int32 I=0;I<8;I++){
            FVector V((I&1)?Bounds.Max.X:Bounds.Min.X,(I&2)?Bounds.Max.Y:Bounds.Min.Y,(I&4)?Bounds.Max.Z:Bounds.Min.Z);
            if(P->ProjectWorldLocationToScreen(V,Pt))Frame+=Pt;
        }
        if(Frame.bIsValid&&Frame.GetSize().X<W*S*1.4&&Frame.GetSize().Y<H*S*1.4){
            auto Color=Chosen==P->Selected?Amber:White;
            for(int32 X:{-1,1})for(int32 Y:{-1,1}){
                double A0=(X==1?Frame.Min.X:Frame.Max.X)/S-4*X,B0=(Y==1?Frame.Min.Y:Frame.Max.Y)/S-4*Y;
                double D=Chosen==P->Selected?14.+Beat*2.:12.;
                Line(A0,B0,A0+X*D,B0,Dark,3.9);Line(A0,B0,A0,B0+Y*D,Dark,3.9);
                Line(A0,B0,A0+X*D,B0,Color,2.2);Line(A0,B0,A0,B0+Y*D,Color,2.2);
            }
        }
    }
    if(!P->DrawingPoint()&&P->Valid(P->Hover)&&P->Hover!=P->Selected&&P->Hot<0&&!P->bInfo){
        auto Name=P->Parts[P->Hover].Label;
        double L=19.*Name.Len()+26,X=FMath::Clamp(P->Mouse.X/S+18.,6.,W-L-6.),Y=FMath::Clamp(P->Mouse.Y/S+16.,78.,H-186.);
        Panel(X,Y,L,34);Text(Name,X+L/2,Y+17,Ice,12.);
    }
    const double Pad=22,Right=W-Pad;
    // The three tool groups keep their widths as the viewport grows.
    Panel(Pad,18,182,56);
    Register(99,Pad,18,182,56);
    for(int i=0;i<3;i++)Line(Pad+16+i*8,58,Pad+27+i*8,33,i==2?Amber:i==1?Ice:Blue,5.1);
    Text(TEXT("701"),Pad+75,45,White,21.);
    Box(Pad+105,34,1,24,Edge);Text(TEXT("实验室"),Pad+140,46,Grey,13.);
    const double Nav=Pad+192;
    Panel(Nav,18,512,56);Register(99,Nav,18,512,56);
    auto Tool=[&](int Id,double Start,double Width,const TCHAR* Label,const TCHAR* Shortcut,bool Active){
        const double X=Nav+Start;
        Register(Id,X,24,Width,44);
        if(Active)Light(X,24,Width,44,P->Pressed==Id);
        else if(P->Hot==Id){Box(X,24,Width,44,Hover);Box(X,66,Width,2,Ice);}
        Icon(Id,X+20,46,Id==1500&&!Active?Amber:Active?White:Ice);
        Text(Label,X+34,46,White,12.5,false);
        double End=X+Width-31;
        Box(End,35,21,22,Active?Tint(Dark,.38f):Band);
        Text(Shortcut,End+10.5,46,Active?White:Grey,10.7);
        if(Id==700&&P->Layout.Stored.Num()){
            Text(FString::FromInt(P->Layout.Stored.Num()),X+81,46,Active?White:Amber,11.);
        }
    };
    Tool(100,6,109,TEXT("装修"),TEXT("B"),P->bDecor);
    Tool(400,117,126,TEXT("储物区"),TEXT("M"),P->StoragePage>=0);
    const bool Folded=!P->bInventory&&(P->bResumeInventory||P->Layout.Stored.Num()>0);
    Tool(700,245,126,Folded?TEXT("展开"):TEXT("收纳"),TEXT("I"),P->bInventory);
    Tool(1500,373,133,TEXT("布局库"),TEXT("K"),P->bLibrary);
    const double StartMenu=Right-584;
    Panel(StartMenu,18,584,56);Register(99,StartMenu,18,584,56);
    for(int i=0;i<2;i++){
        const double X=StartMenu+7+i*67;
        const bool Enabled=i?P->Redo.Num()>0:P->Undo.Num()>0;
        Register(10+i,X,26,65,40);
        if(P->Hot==10+i)Box(X,26,65,40,Hover);
        Icon(10+i,X+13,46,Enabled?Ice:Muted,.87);
        Text(i?TEXT("重做"):TEXT("撤销"),X+43,46,Enabled?White:Muted,11.8);
    }
    Box(StartMenu+143,34,1,24,Edge);
    double Cursor=StartMenu+148;
    auto Menu=[&](int32 Id,double L,FString Value,bool On=false){Key(Id,Cursor,26,L,Value,On,40);Cursor+=L+2;};
    Menu(12,79,TEXT("保存 F5"));Menu(13,79,TEXT("读取 F9"));Menu(14,79,TEXT("初始布局"));
    Box(Cursor+1,34,1,24,Edge);Cursor+=6;
    Menu(16,74,P->bTracing?TEXT("实时 P"):TEXT("光追 P"),P->bTracing);
    Menu(15,51,TEXT("帮助"),P->bInfo);Menu(17,50,TEXT("隐藏"));
    const double Bar=H-73;
    Panel(CX-424,Bar,848,52);Register(99,CX-424,Bar,848,52);
    const TCHAR* Labels[]={TEXT("全景"),TEXT("计算工位"),TEXT("机械臂"),TEXT("工具台"),TEXT("四屏工位"),TEXT("器材门")};
    const int32 Cameras[]={0,1,2,5,7,9};
    for(int i=0;i<6;i++){
        const bool Active=P->View==Cameras[i];
        const double X=CX-417+i*112.;
        Register(i,X,Bar+6,110,40);
        if(Active)Light(X,Bar+6,110,40);
        else if(P->Hot==i)Box(X,Bar+6,110,40,Hover);
        Box(X+6,Bar+15,21,22,Active?Tint(Dark,.39f):Band);
        Text(FString::FromInt(i+1),X+16.5,Bar+26,Active?White:Ice,11.);
        Text(Labels[i],X+69,Bar+26,Active?White:Grey,12.);
    }
    Box(CX+260,Bar+12,1,28,Edge);
    for(int i=0;i<2;i++){
        const double X=CX+266+i*76;
        const bool Active=P->Selected==55+i;
        Register(19+i,X,Bar+6,74,40);
        if(Active)Light(X,Bar+6,74,40);
        else if(P->Hot==19+i)Box(X,Bar+6,74,40,Hover);
        Icon(19+i,X+16,Bar+26,Active?White:Ice);
        Text(i?TEXT("外轨"):TEXT("内轨"),X+47,Bar+26,White,12.);
    }
    if(Rig){
        int32 R=P->Selected-55;const auto& State=P->Layout.Pose[R];auto& Path=P->Rail[R];
        double Y=Bar-87;
        Panel(CX-424,Y,848,78);Register(99,CX-424,Y,848,78);Box(CX-424,Y+13,3,52,Amber);
        Text(P->Parts[P->Selected].Label,CX-402,Y+24,Ice,14.,false);
        Text(TEXT("Shift 升降"),CX-402,Y+53,Grey,11.,false);
        Box(CX-310,Y+38,85,30,Hover);Key(701,CX-310,Y+38,85,TEXT("收起 T"),false,30);
        auto Dial=[&](int32 Id,double X,double L,FString Name,FString Value,double V){
            Text(Name,X,Y+23,White,12.,false);Text(Value,X+L-40,Y+23,Ice,12.);
            Register(Id,X,Y+36,L,35);Box(X,Y+51,L,4,Hover);Box(X,Y+51,L*V,4,Ice);
            for(int i=0;i<=20;i++)Box(X+L*i/20.,Y+60,1,i%5?3:5,Edge);
            Box(X+L*V-4,Y+43,8,19,P->Hot==Id?White:Amber);
        };
        Dial(30,CX-205,251,TEXT("沿轨移动   ← →"),FString::Printf(TEXT("%.2f m"),State.Distance/100.),State.Distance/Path.Total);
        Dial(31,CX+77,176,TEXT("升降   ↑ ↓"),FString::Printf(TEXT("%+.0f cm"),State.Lift),(State.Lift+(R?40.:44.))/(R?61.:78.));
        Key(21,CX+276,Y+7,68,TEXT("轨迹"),P->bShowRail,30);Key(24,CX+276,Y+40,68,TEXT("复位"),false,30);
        Key(26,CX+349,Y+7,65,TEXT("跟随"),P->bFollow,30);Key(18,CX+349,Y+40,65,TEXT("取消"),false,30);
    }else if(P->Valid(P->Selected)){
        auto& U=P->Parts[P->Selected];double Y=Bar-60;
        Panel(CX-424,Y,848,52);Register(99,CX-424,Y,848,52);Box(CX-424,Y+12,3,28,Amber);
        Text(U.Label,CX-400,Y+26,Ice,14.,false);
        Box(CX+7,Y+9,89,34,Hover);Key(701,CX+7,Y+9,89,TEXT("收起 T"),false,34);
        Text(U.Type==EItem::Sand?TEXT("滚轮旋转   B 编辑"):U.Type==EItem::Shelf&&P->Layout.Objects[P->Selected].Parent>=0?TEXT("随柜移动    滚轮旋转"):U.Type==EItem::Panel?TEXT("选支架可整组拖动"):U.Type==EItem::Surface?TEXT("沿桌面拖动"):U.Type==EItem::Desk?TEXT("桌面设备随桌移动"):TEXT("方向键微调   滚轮旋转"),CX-203,Y+26,Grey,12.,false);
        if(P->StorageCategory(P->Selected)>=0)Key(405,CX+105,Y+8,75,TEXT("移出"));
        if(U.Type==EItem::Sand)Key(100,CX+101,Y+8,79,P->bDecor?TEXT("完成"):TEXT("编辑"),P->bDecor);
        if(U.Type==EItem::Panel)Key(25,CX+108,Y+8,73,TEXT("选支架"));
        Key(22,CX+184,Y+8,55,TEXT("左旋"));Key(23,CX+240,Y+8,55,TEXT("右旋"));Key(24,CX+296,Y+8,58,TEXT("复位"));Key(18,CX+355,Y+8,60,TEXT("取消"));
    }else{
        Panel(CX-313,Bar-46,626,37);Register(99,CX-313,Bar-46,626,37);
        double U=CX-294;
        auto Hint=[&](const TCHAR* Shortcut,const TCHAR* Tip,double Span){
            Box(U,Bar-39,Span,23,Band);Text(Shortcut,U+Span*.5,Bar-27,Ice,11.);
            Text(Tip,U+Span+7,Bar-27,Grey,11.5,false);U+=Span+63;
        };
        Hint(TEXT("左键"),TEXT("拖动"),44);Hint(TEXT("右键"),TEXT("环视"),44);
        Hint(TEXT("WASD"),TEXT("移动"),58);Hint(TEXT("Q / E"),TEXT("升降"),49);
        Hint(TEXT("T"),TEXT("收起"),24);Hint(TEXT("I"),TEXT("取回"),24);
    }

    // The plan is aligned with the tray, independent of camera position and room yaw.
    if(P->bDecor){
        const double PW=356.,X=Right-PW,Y=86.;
        const auto& T=P->Layout.Tray;
        const bool Packed=P->IsStored(P->TrayID);
        const bool Active=T.Exists()&&!Packed;
        const double PH=Active?541.:249.;
        Panel(X,Y,PW,PH);Register(99,X,Y,PW,PH);
        Mark(X,Y,PW,!Active);
        Text(TEXT("实验沙盘"),X+16,Y+22,White,15.,false);
        if(Active){
            Text(FString::Printf(TEXT("%.2f m²"),T.Area()*.0001),X+158,Y+22,Ice,13.);
            Key(102,X+215,Y+6,66,TEXT("定位"),false,32.);
        }
        Key(100,X+282,Y+6,62,TEXT("关闭"),false,32.);
        if(!Active){
            Text(Packed?TEXT("实验沙盘已在临时收纳栏"):TEXT("在空地上添加一张实验用砂台"),X+20,Y+67,White,13.,false);
            Text(Packed?TEXT("轮廓、尺寸、位置与材质均已保留"):TEXT("点数值可精确输入尺寸，也可拖点改形"),X+20,Y+96,Grey,12.,false);
            Key(Packed?716:101,X+16,Y+123,PW-32,Packed?TEXT("取回沙盘并编辑"):TEXT("＋  放置实验沙盘"),true,42);
            Box(X+16,Y+182,PW-32,1,Hover);
            Text(TEXT("堆叠物件可临时关闭避让"),X+16,Y+213,Grey,11.5,false);
            Key(107,X+237,Y+197,104,P->bClearance?TEXT("避让  开"):TEXT("避让  关"),P->bClearance,32);
        }else{
            const TCHAR* Presets[]={TEXT("矩形"),TEXT("椭圆"),TEXT("L 形"),TEXT("六边形")};
            const int Points=T.Ring.Num();
            for(int i=0;i<4;i++){
                const double X0=X+13+i*83.;
                Box(X0,Y+49,81,32,P->Hot==120+i?Hover:Band);
                Key(120+i,X0,Y+49,81,Presets[i],false,32);
            }
            FBox2D Bounds2=T.Bounds();FVector2D Size=Bounds2.GetSize();
            const TCHAR* Names[]={TEXT("长"),TEXT("宽"),TEXT("台高"),TEXT("框深")};
            const double Values[]={Size.X,Size.Y,T.Height,T.Depth};
            const double Low[]={35.,35.,30.,8.},High[]={600.,440.,125.,24.};
            for(int I=0;I<4;++I){
                double Cy=Y+107+I*37,Tx=X+62,Width=130;
                double Frac=(Values[I]-Low[I])/(High[I]-Low[I]);
                Text(Names[I],X+17,Cy,White,12.,false);Register(110+I,Tx,Cy-16,Width,32);
                Box(Tx,Cy-2,Width,4,Hover);Box(Tx,Cy-2,Width*Frac,4,Blue);
                Box(Tx+Width*Frac-3.5,Cy-8,7,16,P->Hot==110+I?Amber:Ice);
                Key(130+I*2,X+200,Cy-15,31,TEXT("−"),false,30);
                Register(140+I,X+232,Cy-14,79,28);
                const bool Input=P->Typing==I;
                Box(X+232,Cy-14,79,28,Input?Ice:P->Hot==140+I?Hover:Band);
                Text(Input?P->Entry+TEXT("_"):FString::Printf(TEXT("%.1f cm"),Values[I]),X+271,Cy,Input?Dark:Ice,11.5);
                Key(131+I*2,X+312,Cy-15,32,TEXT("＋"),false,30);
            }
            Box(X+14,Y+242,PW-28,1,Hover);
            Text(TEXT("俯视轮廓"),X+16,Y+265,White,12.5,false);
            Key(105,X+102,Y+250,91,TEXT("5 cm 吸附"),P->bGridSnap,30);
            Key(106,X+200,Y+250,66,TEXT("删点"),false,30);
            Key(104,X+270,Y+250,73,P->bLargePlan?TEXT("缩小"):TEXT("放大"),P->bLargePlan,30);
            const FLinearColor Slate(.003f,.006f,.019f,1),Grid(.019f,.036f,.087f,1),Ink(.022f,.075f,.30f,1);
            double PX=X+15,PY=Y+287,PW2=PW-30,PH2=157.;
            if(P->bLargePlan){
                PX=Pad+18;PY=Y+53;PW2=X-Pad-50;PH2=457;
                Panel(Pad,Y,PW2+36,PH);Register(99,Pad,Y,PW2+36,PH);
                Text(TEXT("轮廓编辑    /    局部俯视图"),Pad+20,Y+26,Ice,14.,false);
                Text(FString::Printf(TEXT("%d 个顶点      %.1f × %.1f cm"),Points,Size.X,Size.Y),PX+PW2-204,Y+26,White,12.);
                Key(104,PX+PW2-87,Y+9,88,TEXT("完成"),true,34);
                Text(TEXT("左侧编辑轮廓"),X+PW*.5,Y+345,Ice,15.);
                Text(TEXT("点击“完成”返回三维视图"),X+PW*.5,Y+381,Grey,12.);
            }
            if(!P->DrawingPoint()){
                P->PlanCenter=FVector2D(PX+PW2*.5,PY+PH2*.5)*S;
                P->PlanScale=FMath::Min((PW2-55.)/Size.X,(PH2-36.)/Size.Y)*S;
                P->PlanOrigin=Bounds2.GetCenter();
            }
            const double Scale=P->PlanScale/S;
            const auto Center=P->PlanCenter/S;
            Box(PX,PY,PW2,PH2,Slate);
            const double Spacing=Scale*(Scale<.44?50.:Scale<1.?25.:Scale<2.?10.:5.);
            if(Spacing>0.){
                for(double gx0=Center.X-FMath::FloorToDouble(PW2*.5/Spacing)*Spacing;gx0<PX+PW2;gx0+=Spacing)Line(gx0,PY,gx0,PY+PH2,Grid,.85);
                for(double gy0=Center.Y-FMath::FloorToDouble(PH2*.5/Spacing)*Spacing;gy0<PY+PH2;gy0+=Spacing)Line(PX,gy0,PX+PW2,gy0,Grid,.85);
            }
            TArray<FVector2D> Q;
            for(auto Pt:T.Ring)Q.Add(Center+(Pt-P->PlanOrigin)*Scale);
            auto Safe=[&](FVector2D A){return FVector2D(FMath::Clamp(A.X,PX+5.,PX+PW2-5.),FMath::Clamp(A.Y,PY+5.,PY+PH2-5.));};
            for(auto& Pt:Q)Pt=Safe(Pt);
            TArray<double> Hits;Hits.Reserve(Points);
            const double Row=1./S;
            for(double y=PY;y<PY+PH2;y+=Row){
                Hits.Reset();
                for(int i=0;i<Points;i++){
                    auto A=Q[i],B=Q[(i+1)%Points];
                    if((A.Y>y)!=(B.Y>y))Hits.Add(A.X+(B.X-A.X)*(y-A.Y)/(B.Y-A.Y));
                }
                Hits.Sort();
                for(int j=0;j+1<Hits.Num();j+=2)Box(Hits[j],y,Hits[j+1]-Hits[j],Row,Ink);
            }
            FLinearColor Stroke=P->bInvalidPoint&&P->DrawingPoint()?Amber:Ice;
            for(int i=0;i<Points;++i){
                auto A=Q[i],B=Q[(i+1)%Points],M=(A+B)*.5;
                Line(A.X,A.Y,B.X,B.Y,Stroke,1.75);
                if(Points<48&&(A-B).Size()>23.){
                    Register(300+i,M.X-8,M.Y-8,16,16);
                    Box(M.X-6,M.Y-6,12,12,P->Hot==300+i?Ice:White);
                    Line(M.X-4,M.Y,M.X+4,M.Y,Dark,1.7);Line(M.X,M.Y-4,M.X,M.Y+4,Dark,1.7);
                }
            }
            for(int i=0;i<Points;++i){
                auto A=Q[i];double r=P->Vertex==i?6.:Points>16?3.5:5.;
                double hit=Points>16?6.5:9.;
                Register(200+i,A.X-hit,A.Y-hit,hit*2,hit*2);
                auto Color=P->Vertex==i?Amber:P->Hot==200+i?White:Ice;
                for(int j=0;j<12;j++){
                    double a=j*UE_PI/6.,b=(j+1)*UE_PI/6.;
                    Line(A.X+r*FMath::Cos(a),A.Y+r*FMath::Sin(a),A.X+r*FMath::Cos(b),A.Y+r*FMath::Sin(b),Color,2.5);
                }
                Box(A.X-2,A.Y-2,4,4,Color);
            }
            if(P->Typing>=0)Text(TEXT("输入厘米数    ·    回车确定    ·    点别处取消"),X+PW*.5,Y+466,Ice,11.5);
            else if(P->DrawingPoint()&&T.Ring.IsValidIndex(P->Vertex)){
                const auto Pos=T.Ring[P->Vertex];
                Text(P->bInvalidPoint?TEXT("此处不可放置"):FString::Printf(TEXT("X  %.1f     Y  %.1f cm"),Pos.X,Pos.Y),X+PW*.5,Y+466,P->bInvalidPoint?Amber:Ice,12.);
            }else Text(TEXT("拖动圆点改形    ·    点边上 + 添加顶点"),X+PW*.5,Y+465,Grey,11.5);
            Box(X+15,Y+486,PW-30,1,Hover);
            Key(109,X+11,Y+494,121,T.Finish?TEXT("边框  黑铝"):TEXT("边框  榉木"));
            Key(107,X+136,Y+494,92,P->bClearance?TEXT("避让  开"):TEXT("避让  关"),P->bClearance);
            Key(103,X+238,Y+494,106,TEXT("移除沙盘"));
        }
    }


    if(P->StoragePage>=0){
        const double X=Pad,Y=86.,Span=337.;
        TArray<int32> Rows;
        for(int i=0;i<100;i++)if(P->StorageCategory(i)==P->StoragePage&&P->Valid(i))Rows.Add(i);
        const double Tall=144.+Rows.Num()*29.;
        Panel(X,Y,Span,Tall);Register(99,X,Y,Span,Tall);
        Mark(X,Y,Span);Icon(400,X+26,Y+22,Ice);Text(TEXT("储物区物件"),X+47,Y+22,White,15.,false);
        Key(400,X+260,Y+7,69,TEXT("关闭"),false,32.);
        const TCHAR* Categories[]={TEXT("机柜"),TEXT("脚架"),TEXT("箱筐"),TEXT("其他")};
        for(int c=0;c<4;++c)Key(401+c,X+11+79*c,Y+49,77,Categories[c],P->StoragePage==c,31);
        for(int i=0;i<Rows.Num();i++){
            int k=Rows[i];
            double T=Y+92.+29.*i;
            bool ChosenRow=k==P->Selected;
            Register(500+k,X+11,T,234,28);
            if(P->Hot==500+k||ChosenRow)Box(X+11,T,234,28,ChosenRow?BlueDark:Hover);
            Text(P->Parts[k].Label,X+22,T+14,White,11.5,false);
            Key(600+k,X+250,T,75,TEXT("移出"),false,28);
        }
        Box(X+13,Y+Tall-43,Span-26,1.,Hover);
        Text(Rows.IsEmpty()?TEXT("本类物件已收起   ·   按 I 取回"):TEXT("点名称选中    ·    移出到空地    ·    R 归位"),X+Span*.5,Y+Tall-22,Grey,11.4);
    }

    if(P->bInventory){
        const double X=Pad,Y=86.,Width=423.,Height=528.;
        const bool Stored=P->bStoredTab;
        const int n=P->Layout.Stored.Num();
        const int Total=P->Order.Num()-(P->Layout.Tray.Exists()?0:1);
        auto Rows=P->InventoryRows();
        const int PageSize=ALabController::ShelfRows;
        const int Pages=FMath::Max(1,(Rows.Num()+PageSize-1)/PageSize);
        P->InventoryPage=FMath::Clamp(P->InventoryPage,0,Pages-1);
        const int Start=P->InventoryPage*PageSize;
        
        Panel(X,Y,Width,Height);Register(99,X,Y,Width,Height);
        Mark(X,Y,Width);Icon(700,X+26,Y+22,Ice);
        Text(TEXT("临时收纳"),X+47,Y+22,White,15.,false);
        Text(TEXT("T 连续收起  ·  I 展开或隐藏"),X+143,Y+23,Grey,11.5,false);
        Key(700,X+Width-74,Y+6,58,TEXT("隐藏"),false,32.);
        Box(X+15,Y+49,Width-30,36,Band);
        Key(702,X+15,Y+49,196,FString::Printf(TEXT("已收纳    %d"),n),Stored,36);
        Key(703,X+212,Y+49,196,FString::Printf(TEXT("场景中    %d"),Total-n),!Stored,36);
        const TCHAR* Groups[]={TEXT("全部"),TEXT("桌椅"),TEXT("电脑"),TEXT("柜箱"),TEXT("器材"),TEXT("实验")};
        for(int c=0;c<6;c++){
            double L=X+15+c*65.5;
            Register(710+c,L,Y+92,65,32);
            if(P->Hot==710+c)Box(L,Y+92,65,31,Hover);
            const bool On=c==P->InventoryFilter;
            Text(Groups[c],L+32.5,Y+108,On?Ice:Grey,12.);
            if(On)Box(L+14,Y+122,37,2,Ice);
        }
        Box(X+15,Y+128,Width-30,1,Hover);
        auto Glyph=[&](int c,double u,double v,FLinearColor Col){
            auto L=[&](double ax,double ay,double bx,double by){Line(u+ax,v+ay,u+bx,v+by,Col,1.3);};
            if(c==1){
                L(-9,-4,9,-4);L(-8,-1,8,-1);L(-7,-4,-7,7);L(7,-4,7,7);
            }else if(c==2){
                L(-8,-6,8,-6);L(-8,4,8,4);L(-8,-6,-8,4);L(8,-6,8,4);L(0,4,0,7);L(-4,7,4,7);
            }else if(c==3){
                L(-8,-4,0,-8);L(0,-8,8,-4);L(8,-4,8,4);L(-8,-4,-8,4);
                L(-8,-4,0,0);L(8,-4,0,0);L(-8,4,0,8);L(0,8,8,4);L(0,0,0,8);
            }else if(c==4){
                L(-4,-7,4,-7);L(-4,-7,-4,-4);L(4,-7,4,-4);L(-4,-4,4,-4);
                L(0,-4,0,6);L(0,-3,-7,8);L(0,-3,7,8);
            }else{
                L(-3,-8,3,-8);L(-2,-8,-2,-2);L(2,-8,2,-2);
                L(-2,-2,-8,7);L(2,-2,8,7);L(-8,7,8,7);L(-5,3,5,3);
            }
        };
        if(!Rows.Num()){
            const double U=X+Width*.5;
            Glyph(3,U,Y+242,Ice);
            Text(P->InventoryFilter?TEXT("这一类暂时没有物件"):Stored?TEXT("收纳栏是空的"):TEXT("物件已经全部收起"),U,Y+282,White,14.);
            Text(P->InventoryFilter?TEXT("点击“全部”查看其他物件"):Stored?TEXT("到“场景中”挑选，或选中物件按 T"):TEXT("切换到“已收纳”即可取回"),U,Y+317,Grey,11.5);
        }
        for(int j=Start;j<FMath::Min(Start+PageSize,Rows.Num());++j){
            int k=Rows[j];double T=Y+133+(j-Start)*35.;
            const int click=(Stored?1000:800)+k;
            const bool On=(!Stored&&P->Selected==k);
            if(On||P->Hot==1200+k||P->Hot==click)Box(X+14,T,Width-28,34,Hover);
            else if((j-Start)%2)Box(X+14,T,Width-28,34,Tint(Band,.7f));
            Glyph(P->InventoryCategory(k),X+33,T+17,On?White:Ice);
            Text(P->Parts[k].Label,X+55,T+17,On?Ice:White,12.,false);
            if(!Stored)Register(1200+k,X+15,T,309,34);
            int Linked=0;
            for(int Other:P->Order){
                if(Other==k||P->IsStored(Other)!=Stored||!P->IsPart(Other,k,P->Layout))continue;
                int p=Other;
                while(p>=0&&p!=k&&(!Stored||P->Layout.WithParent.Contains(p)))p=P->Layout.Objects[p].Parent;
                if(p==k)++Linked;
            }
            FString Note;
            if(Stored&&P->IsStored(P->Layout.Objects[k].Parent))Note=TEXT("带回支撑物");
            else if(Linked)Note=FString::Printf(TEXT("另带 %d 件"),Linked);
            else if(k==55||k==56)Note=TEXT("原轨位");
            else if(k==P->TrayID)Note=TEXT("保留轮廓");
            if(!Note.IsEmpty())Text(Note,X+273,T+17,Grey,10.5);
            const bool Over=P->Hot==click;
            Register(click,X+329,T+2,79,30);
            Box(X+329,T+3,79,28,Over?Ice:Stored?Tint(Blue,.23f):Band);
            Text(Stored?TEXT("取回"):TEXT("收起"),X+368.5,T+17,Over?Dark:Stored?Ice:White,12.);
        }
        Box(X+15,Y+451,Width-30,1,Hover);
        if(P->InventoryPage>0)Key(704,X+15,Y+457,65,TEXT("上一页"),false,30);
        else Text(TEXT("上一页"),X+47,Y+472,Muted,11.5);
        Text(FString::Printf(TEXT("%d  /  %d"),P->InventoryPage+1,Pages),X+111,Y+472,White,11.5);
        if(P->InventoryPage+1<Pages)Key(705,X+143,Y+457,65,TEXT("下一页"),false,30);
        else Text(TEXT("下一页"),X+175,Y+472,Muted,11.5);
        if(Rows.Num()){
            const FString All=P->InventoryFilter?TEXT("本类"):TEXT("全部");
            Box(X+251,Y+457,157,31,Band);
            Key(Stored?706:707,X+251,Y+457,157,All+(Stored?TEXT("取回"):TEXT("收起"))+FString::Printf(TEXT("  (%d)"),Rows.Num()),false,31);
        }
        Text(Stored?TEXT("优先回原位，受阻时寻找空位    ·    可撤销"):TEXT("收起桌柜会带上附属物品    ·    Ctrl + Z 撤销"),X+Width*.5,Y+507,Grey,11.3);
    }
    #include "LayoutPanel.inl"
    if(P->bInfo){
        double X=Right-385,Y=86;Panel(X,Y,385,448);Register(99,X,Y,385,448);Mark(X,Y,385);
        Text(TEXT("交互指南"),X+22,Y+22,White,15.,false);
        Key(15,X+315,Y+5,58,TEXT("关闭"));
        const TCHAR* Rows[]={
            TEXT("左键拖动物件，点空白处取消选择"),TEXT("右键拖动环视，WASD 漫游，Q / E 降升"),
            TEXT("滚轮旋转选中物件，Ctrl + 滚轮缩放"),TEXT("M 储物区，移出被挡物件，V 切换避让"),
            TEXT("点内轨或外轨，拖动滑车或下方滑条"),TEXT("左右键沿轨，上下键升降，G 跟随视角"),
            TEXT("R 复位选中物件，Ctrl + R 还原全部"),TEXT("Ctrl + Z 撤销，Ctrl + Y 重做"),
            TEXT("F5 保存布局，F9 读取，H 隐藏或恢复界面"),TEXT("P 静止光追，移动时恢复实时渲染"),
            TEXT("1 至 6 切换视角，B 进入装修编辑沙盘"),
            TEXT("T 连续收起，I 展开或隐藏收纳栏"),
            TEXT("K 打开布局库，收藏、导入或导出方案")};
        for(int32 I=0;I<13;++I)Text(Rows[I],X+22,Y+68+I*28,White,11.5,false);
    }
    if(P->bDemo&&P->Mouse.X>0){
        double X=P->Mouse.X/S,Y=P->Mouse.Y/S;
        const bool Holding=P->Drag>=0||P->Pressed>=0;
        for(int32 I=0;I<32;I++){
            double A=I*UE_PI/16.,B=(I+1)*UE_PI/16.;
            auto Ring=[&](double R,FLinearColor C,double Width){Line(X+R*FMath::Cos(A),Y+R*FMath::Sin(A),X+R*FMath::Cos(B),Y+R*FMath::Sin(B),C,Width);};
            Ring(9.,Dark,4.);Ring(9.,Holding?Ice:White,2.4);if(Holding)Ring(3.,Ice,5.);
        }
    }
    if(P->NoticeTime>FPlatformTime::Seconds()){
        const double Mid=P->bLibrary?(Right-465.+Pad)*.5:P->bInventory?(W+Pad+423.)*.5:CX;
        const double L=FMath::Clamp(double(P->Notice.Len())*17.5+42.,292.,557.);
        Panel(Mid-L*.5,94,L,43);Box(Mid-L*.5,94,3,43,Amber);Text(P->Notice,Mid,115,White,12.5);
    }else if(!P->bClearance&&!P->bDecor){
        Panel(CX-62,86,124,32);Register(107,CX-62,86,124,32);Text(TEXT("避让关闭   V"),CX,102,Amber,11.5);
    }
}
