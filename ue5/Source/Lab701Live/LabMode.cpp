#include "LabMode.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"
#include "Components/LightComponent.h"
#include "EngineUtils.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/EngineTypes.h"
#include "UnrealClient.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "DesktopPlatformModule.h"
#include "IDesktopPlatform.h"
#include "Styling/CoreStyle.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/SBoxPanel.h"

DEFINE_LOG_CATEGORY_STATIC(LogLabPlay, Log, All);
namespace {
constexpr double C701=.72837,S701=.68518;
const double Norm701=FMath::Sqrt(C701*C701+S701*S701);
FVector Room(FVector P){return {(P.X*C701-P.Y*S701)/Norm701,(P.X*S701+P.Y*C701)/Norm701,P.Z};}
FVector UEPoint(FVector P){return {(P.X*C701+P.Y*S701)/Norm701,(-P.X*S701+P.Y*C701)/Norm701,P.Z};}
FVector Turn(FVector V,double A){return V.RotateAngleAxis(A,FVector::UpVector);}
double Wrap(double X,double Len){double Y=FMath::Fmod(X,Len);return Y<0?Y+Len:Y;}
double BoxGap701(const FVector& PA,const FVector& HA,double A,const FVector& PB,const FVector& HB,double B){
    const FVector V=PB-PA;
    double Pen=HA.Z+HB.Z-FMath::Abs(V.Z);
    if(Pen<=0)return 0;
    auto Axis=[&](double Angle){return FVector(FMath::Cos(Angle*UE_PI/180.),FMath::Sin(Angle*UE_PI/180.),0);};
    const FVector U=Axis(A),W=Axis(B),T(-U.Y,U.X,0),Y(-W.Y,W.X,0);
    for(const auto& N : {U,T,W,Y}){
        double H=HA.X*FMath::Abs(U|N)+HA.Y*FMath::Abs(T|N)+HB.X*FMath::Abs(W|N)+HB.Y*FMath::Abs(Y|N);
        Pen=FMath::Min(Pen,H-FMath::Abs(V|N));if(Pen<=0)return 0;
    }
    return Pen;
}
}
void FTrack701::Init(FVector Car){
    S.Reset();Total=0;double Best=DBL_MAX;
    for(int32 I=0;I<Points.Num();++I){
        S.Add(Total);const FVector A=Points[I],B=Points[(I+1)%Points.Num()],D=B-A;
        const double T=FMath::Clamp(((Car.X-A.X)*D.X+(Car.Y-A.Y)*D.Y)/D.SizeSquared2D(),0.,1.);
        const double Diff=FVector::DistSquared2D(Car,A+T*D);
        if(Diff<Best){Best=Diff;Zero=Total+T*D.Size();}
        Total+=D.Size();
    }
    S.Add(Total);Origin=At(0);Angle=Yaw(0);
}
FVector FTrack701::At(double D) const {
    double P=Wrap(D+Zero,Total);
    int32 A=0,B=Points.Num();
    while(B-A>1){int32 M=(A+B)/2;if(P<S[M])B=M;else A=M;}
    return FMath::Lerp(Points[A],Points[B%Points.Num()],(P-S[A])/(S[B]-S[A]));
}
double FTrack701::Yaw(double D)const{return (At(D+6.)-At(D-6.)).Rotation().Yaw;}
ALabMode::ALabMode(){
    DefaultPawnClass=nullptr;
    HUDClass=ALabHUD::StaticClass();
    PlayerControllerClass=ALabController::StaticClass();
}
ALabController::ALabController(){
    bAutoManageActiveCameraTarget=false;bShowMouseCursor=true;PrimaryActorTick.bCanEverTick=true;
}
void ALabController::Unit(int32 K,const TCHAR* Name,EItem T,int32 Parent,FVector P,FVector H){
    auto& U=Parts[K]; U.Label=Name; U.Type=T;U.Extent=H;
    Layout.Objects[K].P=P;Layout.Objects[K].Parent=Parent;
    if(T!=EItem::Child&&T!=EItem::Obstacle)Order.Add(K);
}
void ALabController::Body(int32 K,FVector P,FVector H){Bodies.Add(FVolume701{K,P,H});}
void ALabController::BeginPlay(){
    Super::BeginPlay(); if(!IsLocalPlayerController())return;
    Parts.SetNum(150);Layout.Objects.SetNum(150);
    #include "Layout.inl"
    #include "Storage.inl"
    // Preserve the native identifiers and placement volumes of the surveyed room.
    for(int32 K:{46,47,48,49,50,51,52,53,54,57,58,59,60,61,69,75,78}){
        Parts[K].Type=K<=54?EItem::Cabinet:EItem::Prop;
        Order.Add(K);
    }
    int32 Found=0;
    for(TActorIterator<AActor> It(GetWorld());It;++It){
        int32 ID=-1;
        for(auto& Tag:It->Tags){FString Name=Tag.ToString();if(Name.StartsWith(TEXT("Unit")))ID=FCString::Atoi(*Name.Mid(4));}
        if(!Parts.IsValidIndex(ID))continue;
        auto& U=Parts[ID];U.Actor=*It;U.Original=Room(It->GetActorLocation());if(ID==140)LampInitial=It->GetActorRotation();++Found;
        if(AStaticMeshActor* Mesh=Cast<AStaticMeshActor>(*It)){
            auto* Comp=Mesh->GetStaticMeshComponent();
            if(U.Type!=EItem::Absent&&U.Type!=EItem::Obstacle)Comp->SetMobility(EComponentMobility::Movable);
            Comp->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
            Comp->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
        }
    }
    for(int32 K:Order)if(!Parts[K].Actor)UE_LOG(LogLabPlay,Error,TEXT("Missing movable unit %d"),K);
    for(int32 I=0;I<2;I++)Rail[I].Init(Layout.Objects[55+I].P);
    InitDecor();
    Original=Before=Layout;
    Eye=GetWorld()->SpawnActor<ACameraActor>();
    Eye->GetCameraComponent()->bConstrainAspectRatio=false;
    Eye->GetCameraComponent()->PostProcessBlendWeight=0.f;
    SetViewTarget(Eye);
    GotoView(0);
    FInputModeGameAndUI Mode;Mode.SetLockMouseToViewportBehavior(EMouseLockMode::LockOnCapture).SetHideCursorDuringCapture(false);
    SetInputMode(Mode);SetShowMouseCursor(true);
    bTest=FParse::Param(FCommandLine::Get(),TEXT("LabCheck"));
    if(bTest){
        bQuickLibrary=FParse::Param(FCommandLine::Get(),TEXT("LabLibrary"));
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("QA"));
        TestFolder=Root/TEXT("Layouts")/FGuid::NewGuid().ToString(EGuidFormats::Digits).Left(10);
        TestExchange=Root/TEXT("Lab701-Shared.json");
    }
    bDemo=FParse::Param(FCommandLine::Get(),TEXT("LabDemo"))&&FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"));
    bReady=true;
    if(FParse::Param(FCommandLine::Get(),TEXT("LabTray"))){
        ShowDecor(true);Action(101);
        UE_LOG(LogLabPlay,Display,TEXT("Decor startup | open %d | vertices %d | height %.1f"),bDecor,Layout.Tray.Ring.Num(),Layout.Tray.Height);
    }
    UE_LOG(LogLabPlay,Display,TEXT("Ready | %d units | %d movable | tracks %.2f / %.2f | test %d"),Found,Order.Num(),Rail[0].Total,Rail[1].Total,bTest);
    if(Found<113)++TestFailures;
}
void ALabController::EndPlay(const EEndPlayReason::Type Reason){if(NameOverlay.IsValid())FinishName(false);if(CaptureHandle.IsValid())UGameViewportClient::OnScreenshotCaptured().Remove(CaptureHandle);Raw.Reset();if(bTracing)TraceMode(false);Super::EndPlay(Reason);}
void ALabController::TraceMode(bool On){
    if(On==bTracing)return;
    if(auto* Port=GetWorld()->GetGameViewport()){
        Port->SetViewMode(On?VMI_PathTracing:VMI_Lit);
        bTracing=On;
    }
}
void ALabController::GotoView(int32 Id){
    TraceMode(false);View=Id;bFollow=false;
    EyePos=Views[Id];Look=Looks[Id];
    Lens=Id==2?66.:Id==5?72.:Id==7?78.:85.;
    SyncEye();
}
void ALabController::FollowArm(){
    if(!IsRig()||!bFollow)return;
    int32 R=Selected-55;
    const auto& H=Layout.Pose[R];
    FVector Target=Original.Objects[Selected].P+Rail[R].At(H.Distance)-Rail[R].Origin;
    Target.Z=(R?190.:182.)+.54*H.Lift;
    FVector Axis=FVector(1.84-Target.X,477.13-Target.Y,0).GetSafeNormal();
    FVector From=Target+Axis*251.;From.Z=155.;
    EyePos=UEPoint(From);Look=(UEPoint(Target)-EyePos).Rotation();
    Lens=76.;SyncEye();
}
void ALabController::SyncEye(){
    Look.Pitch=FMath::Clamp(Look.Pitch,-88.5,88.5);Look.Yaw=FRotator::NormalizeAxis(Look.Yaw);
    Eye->SetActorLocationAndRotation(EyePos,Look);Eye->GetCameraComponent()->SetFieldOfView(float(Lens));
}
void ALabController::MoveEye(FVector Change){
    TraceMode(false);
    bFollow=false;FVector Next=Room(EyePos+Change);
    Next.X=FMath::Clamp(Next.X,-351.,410.);Next.Y=FMath::Clamp(Next.Y,249.,724.);Next.Z=FMath::Clamp(Next.Z,18.,251.);
    if(Next.Y<310.)Next.X=FMath::Clamp(Next.X,-310.,354.);
    FVector Target=UEPoint(Next);
    FHitResult Hit;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(LabCam),true);
    if(GetWorld()->LineTraceSingleByChannel(Hit,EyePos,Target+(Target-EyePos).GetSafeNormal()*7.,ECC_Visibility,Q)){
        if(!Hit.bStartPenetrating)Target=EyePos+(Target-EyePos).GetSafeNormal()*FMath::Max(0.,double(Hit.Distance)-7.);
    }
    EyePos=Target;SyncEye();
}
bool ALabController::Valid(int32 K)const{return !IsStored(K)&&(K!=TrayID||Layout.Tray.Exists())&&Parts.IsValidIndex(K)&&Parts[K].Actor&&Parts[K].Type!=EItem::Absent&&Parts[K].Type!=EItem::Obstacle;}
int32 ALabController::Identify(AActor* A)const{
    if(!A)return -1;
    for(int32 I=0;I<Parts.Num();I++)if(Parts[I].Actor==A){
        if(IsStored(I))return -1;
        if(I>=121&&I<=125)return 55;
        if(I>=131&&I<=134)return 56;
        if(!Valid(I))return -1;
        if(Parts[I].Type==EItem::Child)return Layout.Objects[I].Parent;
        return I;
    }
    return -1;
}
int32 ALabController::Pick(FVector2D Screen,FVector* Impact) const{
    FVector O,V;FHitResult Hit;
    if(!DeprojectScreenPositionToWorld(Screen.X,Screen.Y,O,V))return -1;
    if(!GetWorld()->LineTraceSingleByChannel(Hit,O,O+V*2400.,ECC_Visibility,FCollisionQueryParams(SCENE_QUERY_STAT(LabSelect),true)))return -1;
    if(Impact)*Impact=Room(Hit.ImpactPoint);
    return Identify(Hit.GetActor());
}
bool ALabController::Plane(FVector2D Screen,double Height,FVector& Point) const{
    FVector O,V;
    if(!DeprojectScreenPositionToWorld(Screen.X,Screen.Y,O,V)||FMath::Abs(V.Z)<.017)return false;
    double T=(Height-O.Z)/V.Z;
    if(T<2.||T>1800.)return false;
    Point=Room(O+T*V);return true;
}
bool ALabController::IsPart(int32 K,int32 Parent,const FLayout701& A)const{
    for(int32 I=0;I<5&&A.Objects.IsValidIndex(K);++I){if(K==Parent)return true;K=A.Objects[K].Parent;}
    return false;
}
void ALabController::ApplyRig(int32 R){
    if(IsStored(55+R))return;
    int32 K=55+R,Base=120+10*R;
    const auto& T=Rail[R];const auto& H=Layout.Pose[R];
    const FVector Pivot=Original.Objects[K].P,Diff=T.At(H.Distance)-T.Origin;
    const double Yaw=FRotator::NormalizeAxis(T.Yaw(H.Distance)-T.Angle);
    auto Part=[&](int32 Id,double Z,double Scale){
        if(!Parts[Id].Actor)return;
        FVector At=Pivot+Diff+Turn(Parts[Id].Original-Pivot,Yaw)+FVector(0,0,Z);
        Parts[Id].Actor->SetActorTransform(FTransform(FRotator(0,Yaw,0),UEPoint(At),FVector(1,1,Scale)));
    };
    Part(K,0,1);
    const double A=R?(.72*H.Lift):(.5*H.Lift);
    // Tubes overlap at the collar. Only the sliding portions change length.
    Part(Base+1,A*.5,1.-A/23.6);
    Part(Base+2,A,1);
    Part(Base+3,(A+H.Lift)*.5,1.-(H.Lift-A)/(R?8.9:22.4));
    Part(Base+4,H.Lift,1);
    if(!R)Part(125,.5*H.Lift,1.-H.Lift/62.708);
    if(Selected==K&&bFollow)FollowArm();
}
void ALabController::Apply(){
    SyncTray();SyncStored();NormalizeSelection();
    for(int32 I=0;I<Parts.Num();++I){
        if(!Valid(I)||Parts[I].Type==EItem::Rig||I==TrayID)continue;
        const auto& N=Layout.Objects[I];
        FVector P=N.P+Turn(Parts[I].Original-Original.Objects[I].P,N.Angle);
        auto* A=Parts[I].Actor;
        const auto P1=UEPoint(P);auto Rot=FRotator(0,N.Angle,0);
        if(I==140)Rot+=LampInitial;
        if(!A->GetActorLocation().Equals(P1,.0001)||!A->GetActorRotation().Equals(Rot,.0001))A->SetActorLocationAndRotation(P1,Rot);
    }
    ApplyRig(0);ApplyRig(1);
}
bool ALabController::CanPlace(const FLayout701& Trial,int32 K)const{
    if(!FitTray(Trial,K))return false;
    auto Mid=[&](const FLayout701& L,const FVolume701& B){
        const auto& Node=L.Objects[B.Owner];
        return Node.P+Turn(B.Mid-Original.Objects[B.Owner].P,Node.Angle);};
    for(const auto& B:Bodies){
        if(!IsPart(B.Owner,K,Trial)||IsStored(B.Owner,Trial))continue;
        const auto& Node=Trial.Objects[B.Owner];
        FVector P=Mid(Trial,B);
        if(Parts[B.Owner].Type!=EItem::Surface&&(Parts[B.Owner].Type!=EItem::Shelf||Node.Parent<0)){
            FVector Edge=Turn(FVector(B.Half.X,0,0),Node.Angle).GetAbs()+Turn(FVector(0,B.Half.Y,0),Node.Angle).GetAbs();
            // A few items in the survey are recessed into a wall. Allow them to come out.
            if(P.X-Edge.X<FMath::Min(-364.,B.Mid.X-B.Half.X)-.001 || P.Y-Edge.Y<FMath::Min(236.,B.Mid.Y-B.Half.Y)-.001 ||
               P.X+Edge.X>FMath::Max(424.,B.Mid.X+B.Half.X)+.001 || P.Y+Edge.Y>FMath::Max(739.,B.Mid.Y+B.Half.Y)+.001)return false;
        }
        if(!bClearance)continue;
        for(const auto& Other:Bodies){
            if(IsPart(Other.Owner,K,Trial)||Other.Owner==Node.Parent||IsStored(Other.Owner,Trial))continue;
            const auto& N=Trial.Objects[Other.Owner];
            auto P2=Mid(Trial,Other);
            if(FMath::Abs(P.Z-P2.Z)>=B.Half.Z+Other.Half.Z)continue;
            double V=BoxGap701(P,B.Half,Node.Angle,P2,Other.Half,N.Angle);
            if(V<.05)continue;
            // Initial measured furniture can be slightly interpenetrating. Never deepen those contacts.
            double Old=IsStored(B.Owner)?0.:BoxGap701(Mid(Layout,B),B.Half,Layout.Objects[B.Owner].Angle,P2,Other.Half,N.Angle);
            if(V>Old+.0001){
                if(P.Equals(B.Mid,.002)&&P2.Equals(Other.Mid,.002)&&FMath::Abs(Node.Angle)<.001&&FMath::Abs(N.Angle)<.001)continue;
                return false;
            }
        }
    }
    return true;
}
bool ALabController::Place(int32 K,FVector Point,double Angle,int32 Anchor){
    if(IsStored(K)||IsStored(Anchor)){
        Message(TEXT("请先从收纳栏取回对应的桌子或柜子"));return false;
    }
    FLayout701 Trial=Layout;
    const auto& Now=Layout.Objects[K];
    int32 Parent=Now.Parent;
    const bool Shelf=Parts[K].Type==EItem::Shelf;
    if(Anchor>=0&&(Shelf||Parts[K].Type==EItem::Surface))Parent=Anchor;
    else if(Shelf&&(Anchor==-1||(Now.Parent<0&&Anchor==-2))){
        Point.Z=2.18+Parts[K].Extent.Z;Parent=-1;
    }else if(Parts[K].Type==EItem::Surface||Shelf){
        double Nearest=DBL_MAX;FVector Best=Now.P;
        for(int32 I:Order){
            if(IsStored(I)||(Anchor>=0&&I!=Anchor))continue;
            if(Shelf?(I<47||I>54):(Parts[I].Type!=EItem::Desk||(K==28&&I!=27)))continue;
            const auto& Desk=Layout.Objects[I];const FVector& Half=Parts[I].Extent;
            auto P=Turn(Point-Desk.P,-Desk.Angle);
            double M=(K==28?7.0:K==101?14.:K==105?12.:K==109?4.:K==107||K==108?8.:8.9);
            if(Shelf)M=FMath::Min(Parts[K].Extent.X,Parts[K].Extent.Y)*.76;
            double X=FMath::Max(Half.X-M,FMath::Abs(Now.Parent==I?Turn(Now.P-Desk.P,-Desk.Angle).X:0.));
            double Y=FMath::Max(Half.Y-M,FMath::Abs(Now.Parent==I?Turn(Now.P-Desk.P,-Desk.Angle).Y:0.));
            P.X=FMath::Clamp(P.X,-X,X);P.Y=FMath::Clamp(P.Y,-Y,Y);
            const int32 Home=Original.Objects[K].Parent;
            P.Z=Half.Z+Original.Objects[K].P.Z-Original.Objects[Home].P.Z-Parts[Home].Extent.Z;
            const FVector Q=Desk.P+Turn(P,Desk.Angle);
            double Dist=FVector::Dist2D(Q,Point)+(I==Now.Parent?0.:.3);
            if(Dist<Nearest){Nearest=Dist;Parent=I;Best=Q;}
        }
        Point=Best;
    }else if(Parts[K].Type==EItem::Panel){
        const auto& Pole=Layout.Objects[28];
        FVector Home=Original.Objects[K].P-Original.Objects[28].P;
        auto P=Turn(Point-Pole.P,-Pole.Angle);
        P.X=FMath::Clamp(P.X,Home.X-3.,Home.X+3.);
        P.Y=FMath::Clamp(P.Y,Home.Y-6.,Home.Y+6.);
        Point=Pole.P+Turn(P,Pole.Angle);
        Angle=Pole.Angle+FMath::Clamp(FRotator::NormalizeAxis(Angle-Pole.Angle),-15.,15.);
    }else Point.Z=Now.P.Z;
    double Yaw=FRotator::NormalizeAxis(Angle-Now.Angle);
    if(Point.Equals(Now.P,.0001)&&FMath::Abs(Yaw)<.0001)return false;
    for(int32 I=0;I<Trial.Objects.Num();++I)if(IsPart(I,K,Layout)){
        auto& N=Trial.Objects[I];N.P=Point+Turn(N.P-Now.P,Yaw);
        N.Angle=FRotator::NormalizeAxis(N.Angle+Yaw);
    }
    Trial.Objects[K].Parent=Parent;
    if(!CanPlace(Trial,K))return false;
    Layout=MoveTemp(Trial);bChanged=true;
    return true;
}
bool ALabController::ShiftObject(FVector V,double TurnBy){
    if(!Valid(Selected)||IsRig())return false;
    TraceMode(false);
    V.Z=0.; V=V.GetClampedToMaxSize(125.);
    auto Current=[&](){return Layout.Objects[Selected];};
    bool Moved=false;
    if(!FMath::IsNearlyZero(TurnBy)){
        auto N=Current();Moved=Place(Selected,N.P,N.Angle+TurnBy);
    }
    if(!V.IsNearlyZero()){
        int32 Count=FMath::Max(1,FMath::CeilToInt(V.Size()/1.7));
        const FVector D=V/Count;
        for(int32 J=0;J<Count;++J){
            auto N=Current();
            bool Did=Place(Selected,N.P+D,N.Angle);
            if(!Did)for(auto Part:{FVector(D.X,0,0),FVector(0,D.Y,0)})if(!Part.IsNearlyZero()){
                N=Current();Did|=Place(Selected,N.P+Part,N.Angle);
            }
            if(!Did)break;
            Moved=true;
        }
    }
    if(Moved)Apply();
    else if(!V.IsNearlyZero()||FMath::Abs(TurnBy)>.01)Message(StorageCategory(Selected)>=0?TEXT("前方被挡   ·   点移出可搬到空地"):TEXT("位置受限   ·   按 V 切换摆放避让"));
    return Moved;
}
bool ALabController::Drive(int32 R,double Distance,double Height){
    if(IsStored(55+R))return false;
    TraceMode(false);
    auto& H=Layout.Pose[R];
    double Z=FMath::Clamp(Height,R?-40.:-44.,R?21.:34.);
    double D=Wrap(Distance,Rail[R].Total);
    if(FMath::Abs(D-H.Distance)<.00001&&FMath::Abs(Z-H.Lift)<.00001)return false;
    H.Distance=D;H.Lift=Z;ApplyRig(R);bChanged=true;
    return true;
}
void ALabController::Message(const FString& M){Notice=M;NoticeTime=FPlatformTime::Seconds()+2.2;}
void ALabController::BeginEdit(){Before=Layout;bChanged=false;}
void ALabController::FinishEdit(){
    if(bChanged){Undo.Add(Before);if(Undo.Num()>64)Undo.RemoveAt(0);Redo.Reset();bChanged=false;}
}
void ALabController::Restore(bool Forward){
    auto& A=Forward?Redo:Undo;auto& B=Forward?Undo:Redo;
    if(!A.Num()){Message(Forward?TEXT("没有可重做的操作"):TEXT("没有可撤销的操作"));return;}
    TraceMode(false);B.Add(Layout);Layout=A.Pop();Apply();Message(Forward?TEXT("已重做"):TEXT("已撤销"));
}
#include "Decor.inl"
#include "Inventory.inl"
#include "LayoutLibrary.inl"

#include "Interaction.inl"
#include "LabChecks.inl"
#include "InventoryChecks.inl"
#include "LibraryChecks.inl"
