// Room-space centimetres, CCW simple polygons. The physical outline is the outside of the rim.
namespace LabTray {
using V=FVector2D;
using Loop=TArray<V>;
constexpr int32 MaxPoints=48;
double Cross(V A,V B,V C){return (B-A)^(C-A);}
double Area(const Loop& Q){
    double A=0;for(int i=0;i<Q.Num();++i)A+=Q[i]^Q[(i+1)%Q.Num()];
    return A*.5;
}
bool On(V A,V B,V P){return FMath::Abs(Cross(A,B,P))<.000001&&((P-A)|(P-B))<=.000001;}
bool Intersects(V A,V B,V C,V D){
    double a=Cross(A,B,C),b=Cross(A,B,D),c=Cross(C,D,A),d=Cross(C,D,B);
    return (a*b<0&&c*d<0)||On(A,B,C)||On(A,B,D)||On(C,D,A)||On(C,D,B);
}
bool Inside(const Loop& Q,V P){
    bool In=false;
    for(int i=0;i<Q.Num();i++){
        V A=Q[i],B=Q[(i+1)%Q.Num()];
        if((A.Y>P.Y)!=(B.Y>P.Y)&&P.X<(B.X-A.X)*(P.Y-A.Y)/(B.Y-A.Y)+A.X)In=!In;
    }
    return In;
}
bool Simple(const Loop& Q,double MinEdge){
    int N=Q.Num();if(N<3||N>MaxPoints||Area(Q)<.01)return false;
    for(int i=0;i<N;++i){
        V A=Q[i],B=Q[(i+1)%N];
        if(A.ContainsNaN()||V::Distance(A,B)<MinEdge||((B-A).GetSafeNormal()|(Q[(i+2)%N]-B).GetSafeNormal())<-.972)return false;
        for(int j=i+2;j<N;++j){
            if(i==0&&j==N-1)continue;
            if(Intersects(A,B,Q[j],Q[(j+1)%N]))return false;
        }
    }
    return true;
}
Loop Offset(const Loop& Q,double Distance){
    int N=Q.Num();Loop Out;Out.Reserve(N);
    for(int i=0;i<N;i++){
        V A=(Q[i]-Q[(i+N-1)%N]).GetSafeNormal(),B=(Q[(i+1)%N]-Q[i]).GetSafeNormal();
        V M(-A.Y-B.Y,A.X+B.X);
        Out.Add(Q[i]+M*(Distance/FMath::Max(.001,1.+(A|B))));
    }
    return Out;
}
bool Triangles(const Loop& Q,TArray<int32>& Out){
    Out.Reset();TArray<int32> Verts;for(int i=0;i<Q.Num();i++)Verts.Add(i);
    while(Verts.Num()>2){
        bool Found=false;
        int N=Verts.Num();
        for(int i=0;i<N;++i){
            int a=Verts[(i+N-1)%N],b=Verts[i],c=Verts[(i+1)%N];
            if(Cross(Q[a],Q[b],Q[c])<.00001)continue;
            bool Free=true;
            for(int p:Verts)if(p!=a&&p!=b&&p!=c&&Cross(Q[a],Q[b],Q[p])>=-.00001&&Cross(Q[b],Q[c],Q[p])>=-.00001&&Cross(Q[c],Q[a],Q[p])>=-.00001){Free=false;break;}
            if(!Free)continue;
            Out.Add(a);Out.Add(b);Out.Add(c);Verts.RemoveAt(i);Found=true;break;
        }
        if(!Found)return false;
    }
    return true;
}
bool Usable(const FTray701& T){
    if(!FMath::IsFinite(T.Height)||!FMath::IsFinite(T.Depth)||T.Height<30||T.Height>125||T.Depth<8||T.Depth>24||T.Finish<0||T.Finish>1||!Simple(T.Ring,2.5))return false;
    V S=T.Bounds().GetSize();
    if(S.X<34.999||S.X>600.001||S.Y<34.999||S.Y>440.001||Area(T.Ring)<450.)return false;
    auto Inner=Offset(T.Ring,2.35);
    if(!Simple(Inner,.3))return false;
    for(int i=0;i<Inner.Num();i++){
        int j=(i+1)%Inner.Num();
        if(((Inner[j]-Inner[i])|(T.Ring[j]-T.Ring[i]))<=0.||!Inside(T.Ring,Inner[i]))return false;
    }
    TArray<int32> Indices;
    return Triangles(T.Ring,Indices)&&Triangles(Inner,Indices);
}
Loop Preset(int Id,double X,double Y){
    Loop Q;
    if(Id==0)Q={{-1,-1},{1,-1},{1,1},{-1,1}};
    if(Id==1||Id==3){
        int N=Id==1?28:6;
        for(int I=0;I<N;++I){
            double A=I*2.*UE_PI/N;
            Q.Add(V(FMath::Cos(A),FMath::Sin(A)/(N==6?FMath::Sqrt(.75):1.)));
        }
    }
    if(Id==2)Q={{-1,-1},{1,-1},{1,-.09},{-.02,-.09},{-.02,1},{-1,1}};
    for(V& P:Q){P.X*=X*.5;P.Y*=Y*.5;}
    return Q;
}
bool Overlap(const Loop& Q,V Mid,V Half,double A){
    V U=V(1.,0.).GetRotated(A)*Half.X,W=V(0.,1.).GetRotated(A)*Half.Y;
    if(Inside(Q,Mid))return true;
    const V B[]={Mid-U-W,Mid+U-W,Mid+U+W,Mid-U+W};
    if(Inside(Q,B[0]))return true;
    for(int i=0;i<Q.Num();++i){
        V Delta=(Q[i]-Mid).GetRotated(-A);
        if(FMath::Abs(Delta.X)<Half.X&&FMath::Abs(Delta.Y)<Half.Y)return true;
        for(int j=0;j<4;++j)if(Intersects(Q[i],Q[(i+1)%Q.Num()],B[j],B[(j+1)%4]))return true;
    }
    return false;
}
}
double FTray701::Area() const{return LabTray::Area(Ring);}
namespace LabTray {
// One section per optical finish. UV channel 1 is in metres as in the imported laboratory assets.
struct Mesh {
    TArray<FVector> Positions,Normals;
    TArray<FProcMeshTangent> Tangents;
    TArray<V> UV;
    TArray<int32> Index;
    int Point(FVector P,FVector N,FVector Tangent,V Tex){
        Normals.Add(N);Tangents.Add(FProcMeshTangent(Tangent,false));UV.Add(Tex*.01);return Positions.Add(P);
    }
    void Face(int a,int b,int c,FVector N){
        if((((Positions[b]-Positions[a])^(Positions[c]-Positions[a]))|N)>0)Swap(b,c);
        Index.Add(a);Index.Add(b);Index.Add(c);
    }
    void Quad(FVector A,FVector B,FVector C,FVector D,FVector Normal){
        FVector N=Normal.GetSafeNormal(),U=(B-A).GetSafeNormal(),W=N^U;
        int Start=Positions.Num();
        for(auto P:{A,B,C,D})Point(P,N,U,V((P-A)|U,(P-A)|W));
        Face(Start,Start+1,Start+2,N);Face(Start,Start+2,Start+3,N);
    }
    void Box(V P,double a,double b,double Side){
        const double R=Side*.5;
        V C[]={P+V(-R,-R),P+V(R,-R),P+V(R,R),P+V(-R,R)};
        for(int j=0;j<4;++j){
            V A=C[j],B=C[(j+1)%4];
            Quad(FVector(A,a),FVector(B,a),FVector(B,b),FVector(A,b),FVector(B.Y-A.Y,A.X-B.X,0.));
        }
        for(double z:{a,b})Quad(FVector(C[0],z),FVector(C[1],z),FVector(C[2],z),FVector(C[3],z),FVector(0.,0.,z==a?-1.:1.));
    }
    void Publish(UProceduralMeshComponent* Comp,int Id,bool bSolid){
        TArray<V> None;TArray<FColor> NoColors;
        if(Index.Num())Comp->CreateMeshSection(Id,Positions,Index,Normals,UV,UV,None,None,NoColors,Tangents,bSolid);
    }
};
double Elevation(V P){
    return .165*FMath::PerlinNoise2D(P*.058)+.064*FMath::PerlinNoise2D(P*.158)+.032*FMath::PerlinNoise2D(P*.35);
}
void Fill(Mesh& M,const Loop& Q,double Z,bool Sand){
    TArray<int32> IDs;Triangles(Q,IDs);
    const int N=Sand?(Q.Num()<=8?24:9):1;
    for(int K=0;K<IDs.Num();K+=3){
        const V A=Q[IDs[K]],B=Q[IDs[K+1]],C=Q[IDs[K+2]];
        int Start=M.Positions.Num();
        for(int i=0;i<=N;i++){
            const int Row=Start;
            for(int j=0;j<=N-i;j++){
                V P=A+(B-A)*(double(i)/N)+(C-A)*(double(j)/N);
                FVector Norm(0,0,-1),U(1,0,0);double Raise=0;
                if(Sand){
                    Raise=Elevation(P);
                    double X=Elevation(P+V(.5,0))-Elevation(P-V(.5,0)),Y=Elevation(P+V(0,.5))-Elevation(P-V(0,.5));
                    Norm=FVector(-X,-Y,1).GetSafeNormal();U=FVector(1,0,X).GetSafeNormal();
                }
                int p=M.Point(FVector(P,Z+Raise),Norm,U,P);
                if(i>0){
                    const int last=Row-(N-i+2)+j;
                    M.Face(last,last+1,p,Norm);
                    if(j>0)M.Face(p-1,last,p,Norm);
                }
            }
            Start=M.Positions.Num();
        }
    }
}
void Generate(UProceduralMeshComponent* Comp,const FTray701& T){
    const Loop& Q=T.Ring;int Count=Q.Num();
    const double H=T.Height,Bottom=H-T.Depth;
    Loop Inner=Offset(Q,2.35),OuterLip=Offset(Q,.30),InnerLip=Offset(Q,2.05);
    Mesh Bed,Board,Steel,Hardware,Rubber;
    Fill(Bed,Inner,H-3.4,true);Fill(Board,Q,Bottom,false);
    double Walk=0.;
    for(int i=0;i<Count;++i){
        int j=(i+1)%Count;
        V A=Q[i],B=Q[j],E=(B-A).GetSafeNormal(),F(-E.Y,E.X);
        FVector Out(-F.X,-F.Y,0),Up(0,0,1);
        auto Strip=[&](Mesh& M,const Loop& L,double Za,const Loop& R,double Zb,FVector N){
            M.Quad(FVector(L[i],Za),FVector(L[j],Za),FVector(R[j],Zb),FVector(R[i],Zb),N);
        };
        Strip(Board,Q,Bottom+.9,Q,H-.3,Out);
        Strip(Board,Q,H-.3,OuterLip,H,Out+Up);
        Strip(Board,OuterLip,H,InnerLip,H,Up);
        Strip(Board,InnerLip,H,Inner,H-.3,Up-Out);
        Strip(Board,Inner,H-.3,Inner,H-3.95,-Out);
        Strip(Steel,Q,Bottom,Q,Bottom+.9,Out);
        Strip(Steel,Inner,Bottom,Inner,Bottom-2.2,Out);
        Strip(Steel,Inner,Bottom-2.2,OuterLip,Bottom-2.2,-Up);
        Strip(Steel,OuterLip,Bottom-2.2,OuterLip,Bottom,Out);
        // Recessed scale on the rim and satin metal fasteners in the apron.
        double L=V::Distance(A,B);
        for(double d=FMath::CeilToDouble(Walk+.00001)-Walk;d<L;d+=1.){
            int q=FMath::RoundToInt(Walk+d);
            double Len=q%10==0?1.24:q%5==0?.93:.49,w=q%5==0?.075:.041;
            const V Pt=A+E*d+F*1.82;
            if(!Inside(Q,Pt)||Inside(Inner,Pt)||!Inside(Q,Pt-F*Len))continue;
            Rubber.Quad(FVector(Pt-E*w,H+.018),FVector(Pt+E*w,H+.018),FVector(Pt+E*w-F*Len,H+.018),FVector(Pt-E*w-F*Len,H+.018),Up);
        }
        Walk+=L;
        if(L>13.)for(double Along:{3.,L-3.})for(double z:{H-3.,Bottom+2.8}){
            FVector P=FVector(A+E*Along,z)+Out*.038;
            FVector D=FVector(E,0);
            for(int k=0;k<10;k++){
                double t=k*UE_PI/5.,u=(k+1)*UE_PI/5.;
                int m=Hardware.Point(P+Out*.079,Out,D,V(0.,0.));
                for(double f:{t,u})Hardware.Point(P+.38*(D*FMath::Cos(f)+Up*FMath::Sin(f)),Out,D,V(0.,0.));
                Hardware.Face(m,m+1,m+2,Out);
            }
        }
    }
    // Distribute feet over the entire perimeter, including the inside corner of an L.
    Loop Legs;
    auto Leg=[&](V P){
        if(!Inside(Q,P))return;
        for(V Existing:Legs)if(V::Distance(Existing,P)<13.)return;
        double Size=3.8;
        auto Fits=[&](){for(double x:{-.62,.62})for(double y:{-.62,.62})if(!Inside(Q,P+V(x,y)*Size))return false;return true;};
        while(Size>1.5&&!Fits())Size-=.45;
        if(!Fits())return;
        Legs.Add(P);
        Rubber.Box(P,0,1.15,Size*1.18);
        Hardware.Box(P,1.15,2.26,Size*.68);
        Steel.Box(P,2.26,Bottom,Size);
        Hardware.Box(P,Bottom-3.5,Bottom-2.9,Size*1.13);
        Steel.Box(P,Bottom-2.9,Bottom,Size*1.24);
    };
    const Loop Feet=Offset(Q,4.75);
    if(Count<=10){
        for(int i=0;i<Count;i++){
            Leg(Feet[i]);
            V D=Feet[(i+1)%Count]-Feet[i];int n=FMath::CeilToInt(D.Size()/168.);
            for(int j=1;j<n;j++)Leg(Feet[i]+D*(double(j)/n));
        }
    }else{
        const int n=FMath::Clamp(FMath::CeilToInt(Walk/96.),5,14);
        for(int i=0;i<n;i++)Leg(Feet[i*Count/n]);
    }
    if(Legs.Num()<3)for(auto Pt:Inner)Leg(Pt);
    Comp->ClearAllMeshSections();
    Bed.Publish(Comp,0,true);Board.Publish(Comp,1,true);Steel.Publish(Comp,2,true);
    Hardware.Publish(Comp,3,false);Rubber.Publish(Comp,4,false);
}
}

void ALabController::InitDecor(){
    auto* A=GetWorld()->SpawnActor<AActor>();
    TrayMesh=NewObject<UProceduralMeshComponent>(A,TEXT("701_Experiment_Tray"));
    A->SetRootComponent(TrayMesh);
    TrayMesh->SetMobility(EComponentMobility::Movable);
    TrayMesh->bUseAsyncCooking=false;TrayMesh->bUseComplexAsSimpleCollision=true;
    TrayMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    TrayMesh->SetCollisionResponseToAllChannels(ECR_Block);
    TrayMesh->SetCastShadow(true);
    TrayMesh->RegisterComponent();
    A->SetActorHiddenInGame(true);
    Unit(TrayID,TEXT("实验沙盘"),EItem::Sand,-1,FVector(28.,477.,2.17),FVector::ZeroVector);
    Parts[TrayID].Actor=A;
}
void ALabController::SyncTray(){
    auto& T=Layout.Tray;auto* A=Parts[TrayID].Actor;
    if(!T.Exists()){
        if(RenderedTray.Exists()){
            A->SetActorHiddenInGame(true);TrayMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            TrayMesh->ClearAllMeshSections();RenderedTray=FTray701();
        }
        return;
    }
    const auto& N=Layout.Objects[TrayID];
    const FRotator Rot(0,N.Angle+UEPoint(FVector::ForwardVector).Rotation().Yaw,0);
    A->SetActorLocationAndRotation(UEPoint(N.P),Rot);
    if(RenderedTray.Same(T))return;
    const TCHAR* Names[]={TEXT("Storage/MI_LabSand"),T.Finish?TEXT("Materials/MI_91"):TEXT("Materials/MI_37"),TEXT("Materials/MI_91"),TEXT("Materials/MI_26"),TEXT("Materials/MI_39")};
    for(int i=0;i<5;++i){
        auto* Mat=LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/Lab/%s"),Names[i]));
        if(!Mat){UE_LOG(LogLabPlay,Error,TEXT("Missing finish %s"),Names[i]);continue;}
        TrayMesh->SetMaterial(i,Mat);
    }
    LabTray::Generate(TrayMesh,T);
    TrayMesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);A->SetActorHiddenInGame(false);
    Parts[TrayID].Extent=FVector(T.Bounds().GetSize()*.5,T.Height*.5);
    RenderedTray=T;
}
void ALabController::NormalizeSelection(){
    if(!Layout.Tray.Exists()||IsStored(TrayID)){
        Typing=-1;
        if(Selected==TrayID)Selected=-1;
        if(Hover==TrayID)Hover=-1;
        Vertex=-1;bLargePlan=false;
    }
    if(!Layout.Tray.Ring.IsValidIndex(Vertex))Vertex=-1;
}
bool ALabController::FitTray(const FLayout701& T,int32 K) const{
    if(!T.Tray.Exists()||IsStored(TrayID,T))return true;
    const auto& N=T.Objects[TrayID];
    LabTray::Loop Q;
    for(auto V:T.Tray.Ring){
        auto P=FVector2D(N.P)+V.GetRotated(N.Angle);
        if(P.X<-360.||P.X>422.||P.Y<239.||P.Y>738.)return false;
        Q.Add(P);
    }
    if(!bClearance)return true;
    for(const auto& B:Bodies){
        if((K!=TrayID&&!IsPart(B.Owner,K,T))||IsStored(B.Owner,T))continue;
        const auto& U=T.Objects[B.Owner];
        FVector P=U.P+Turn(B.Mid-Original.Objects[B.Owner].P,U.Angle);
        if(P.Z-B.Half.Z>N.P.Z+T.Tray.Height)continue;
        if(LabTray::Overlap(Q,FVector2D(P),FVector2D(B.Half),U.Angle))return false;
    }
    return true;
}
void ALabController::ShowDecor(bool Open){
    bLibrary=false;PreviewFile.Reset();PreviewName.Reset();
    bInventory=false;bDecor=Open;bLargePlan=false;Vertex=-1;bInfo=false;bHiddenUI=false;StoragePage=-1;Typing=-1;
    if(Open){
        bFollow=false;
        if(Valid(TrayID))Selected=TrayID;
        else if(IsRig())Selected=-1;
    }
}
void ALabController::FocusTray(){
    if(!Valid(TrayID))return;
    TraceMode(false);bFollow=false;Selected=TrayID;View=-1;
    const auto& N=Layout.Objects[TrayID];
    const auto Size=Layout.Tray.Bounds().GetSize();
    FVector Center=N.P+FVector(0,0,Layout.Tray.Height*.71);
    const double L=FMath::Clamp(Size.Size()*.99,132.,289.);
    FVector Dir=FVector(28.-Center.X,480.-Center.Y,0.);
    if(Dir.Size()<70.)Dir=FVector(.91,.44,0.);
    Dir.Normalize();
    FVector Pos=Center+Dir*L;
    Pos.Z=FMath::Clamp(Layout.Tray.Height+L*.56,137.,221.);
    Pos.X=FMath::Clamp(Pos.X,-265.,340.);Pos.Y=FMath::Clamp(Pos.Y,321.,647.);
    EyePos=UEPoint(Pos);Look=(UEPoint(Center)-EyePos).Rotation();
    Lens=FMath::Clamp(73.+(Size.Size()-156.)*.092,73.,105.);
    if(bDecor)Look.Yaw+=13.;
    SyncEye();
}
bool ALabController::AddTray(){
    if(IsStored(TrayID)){InventoryAction(716);return Valid(TrayID);}
    if(Layout.Tray.Exists()){FocusTray();return true;}
    auto Trial=Layout;
    auto& N=Trial.Objects[TrayID];N=Original.Objects[TrayID];
    for(double Length:{150.,125.,105.,80.,60.}){
        Trial.Tray.Ring=LabTray::Preset(0,Length,Length*.62);
        for(int r=0;r<=14;r++)for(int x=-r;x<=r;x++)for(int y=-r;y<=r;y++){
            if(FMath::Max(FMath::Abs(x),FMath::Abs(y))!=r)continue;
            N.P=FVector(28.+x*16.,477.+y*16.,2.17);
            if(!FitTray(Trial,TrayID))continue;
            TraceMode(false);Layout=MoveTemp(Trial);bChanged=true;Apply();FocusTray();
            return true;
        }
    }
    Message(TEXT("空地不足，请先移开物件再放置"));return false;
}
bool ALabController::SetTray(FTray701 Spec,bool Recenter){
    bInvalidPoint=false;
    if(!LabTray::Usable(Spec)){
        bInvalidPoint=true;
        if(!DrawingPoint())Message(TEXT("轮廓越界、相交或过窄，请调整尺寸或顶点"));
        return false;
    }
    FLayout701 Trial=Layout;
    if(Recenter){
        const FVector2D Center=Spec.Bounds().GetCenter();
        for(auto& P:Spec.Ring)P-=Center;
        auto& N=Trial.Objects[TrayID];N.P+=Turn(FVector(Center,0),N.Angle);
    }
    Trial.Tray=MoveTemp(Spec);
    if(!FitTray(Trial,TrayID)){
        bInvalidPoint=true;
        if(!DrawingPoint())Message(TEXT("空间不足，请移开物件或缩小轮廓"));
        return false;
    }
    if(Trial.Tray.Same(Layout.Tray)&&Trial.Objects[TrayID].P.Equals(Layout.Objects[TrayID].P,.0001))return false;
    TraceMode(false);Layout=MoveTemp(Trial);Apply();bChanged=true;
    return true;
}
void ALabController::SetMeasure(int Axis,double Value){
    if(!Layout.Tray.Exists())return;
    auto T=Layout.Tray;
    const double Low[]={35.,35.,30.,8.},High[]={600.,440.,125.,24.};
    Value=FMath::Clamp(FMath::RoundToDouble(Value*10.)/10.,Low[Axis],High[Axis]);
    if(Axis<2){
        double Scale=Value/T.Bounds().GetSize()[Axis];
        for(auto& P:T.Ring)P[Axis]*=Scale;
    }else if(Axis==2)T.Height=Value;
    else T.Depth=Value;
    SetTray(T);
}
void ALabController::SetDecorDial(int32 Id,FVector2D Screen){
    for(const auto& C:Controls)if(C.Id==Id){
        double T=FMath::Clamp((Screen.X-C.Rect.Min.X)/C.Rect.GetSize().X,0.,1.);
        int Axis=Id-110;const double Low[]={35.,35.,30.,8.},High[]={600.,440.,125.,24.};
        SetMeasure(Axis,FMath::RoundToDouble(FMath::Lerp(Low[Axis],High[Axis],T)));return;
    }
}
void ALabController::EditPoint(FVector2D At){
    auto T=Layout.Tray;
    if(!T.Ring.IsValidIndex(Vertex))return;
    auto P=(At-FixedCenter)/FixedScale+FixedOrigin;
    const double StepCM=bGridSnap?5.:.1;
    P.X=FMath::RoundToDouble(P.X/StepCM)*StepCM;P.Y=FMath::RoundToDouble(P.Y/StepCM)*StepCM;
    T.Ring[Vertex]=P;SetTray(T,false);
}
void ALabController::FinishPoint(){
    const bool Bad=bInvalidPoint;
    if(bChanged)SetTray(Layout.Tray);
    if(Bad)Message(TEXT("已保留最后有效的轮廓，请避开交叉和障碍"));
    bInvalidPoint=false;
}

void ALabController::DecorAction(int32 Id){
    if(Id>=400){StorageAction(Id);return;}
    if(Id==100){ShowDecor(!bDecor);return;}
    if(IsStored(TrayID)&&Id!=107)return;
    if(Id>=140&&Id<=143&&Layout.Tray.Exists()){Typing=Id-140;Entry.Reset();return;}
    if(Id==107){bClearance=!bClearance;Message(bClearance?TEXT("已开启摆放避让"):TEXT("可自由移出堆叠物件，请避免重叠"));return;}
    if(Id==101){BeginEdit();AddTray();FinishEdit();return;}
    if(!Layout.Tray.Exists())return;
    if(Id==102){FocusTray();return;}
    if(Id==104){bLargePlan=!bLargePlan;return;}
    if(Id==105){bGridSnap=!bGridSnap;return;}
    if(Id==108){Selected=TrayID;bFollow=false;return;}
    if(Id==150||Id==151)return;
    Selected=TrayID;bFollow=false;
    auto T=Layout.Tray;
    BeginEdit();
    if(Id==103){
        TraceMode(false);Layout.Tray=FTray701();Layout.Objects[TrayID]=Original.Objects[TrayID];
        Apply();bChanged=true;Message(TEXT("已移除沙盘   ·   可撤销"));
    }else if(Id>=120&&Id<=123){
        auto Size=T.Bounds().GetSize();T.Ring=LabTray::Preset(Id-120,Size.X,Size.Y);Vertex=-1;
        SetTray(T);
    }else if(Id==109){
        T.Finish=1-T.Finish;SetTray(T);
    }else if(Id>=130&&Id<=137){
        const auto S=T.Bounds().GetSize();double V[]={S.X,S.Y,T.Height,T.Depth};
        int Ax=(Id-130)/2;
        SetMeasure(Ax,V[Ax]+(Id%2==0?-1.:1.));
    }else if(Id>=300&&Id<348){
        int i=Id-300,N=T.Ring.Num();
        if(N>=LabTray::MaxPoints)Message(TEXT("轮廓最多支持 48 个顶点"));
        else if(i<N){
            const FVector2D Mid=(T.Ring[i]+T.Ring[(i+1)%N])*.5;
            T.Ring.Insert(Mid,i+1);
            if(SetTray(T))Vertex=i+1;
        }
    }else if(Id==106){
        if(T.Ring.Num()<=3)Message(TEXT("至少保留三个顶点"));
        else if(!T.Ring.IsValidIndex(Vertex))Message(TEXT("先在俯视图中选择一个顶点"));
        else {T.Ring.RemoveAt(Vertex);if(SetTray(T))Vertex=-1;}
    }
    FinishEdit();
}

// Contents behind other objects can be selected by name without disabling hit testing.
int32 ALabController::StorageCategory(int32 K)const{
    if(K>=46&&K<=54)return 0;
    if(K>=57&&K<=61)return 1;
    if(K==37||K==63||K==64||(K>=67&&K<=76)||K==90)return 2;
    if(K==25||K==36||K==62||K==66||K==78||K==86||K==87||(K>=91&&K<=93))return 3;
    return -1;
}
void ALabController::TakeOut(int32 K){
    if(StorageCategory(K)<0||!Valid(K))return;
    TraceMode(false);BeginEdit();
    // Use real placement bounds at the destination, even when free passing is enabled.
    TGuardValue<bool> Guard(bClearance,true);
    const auto N=Layout.Objects[K];
    const bool Shelf=Parts[K].Type==EItem::Shelf;
    Selected=K;bFollow=false;
    for(int r=0;r<=14;r++){
        for(int y=-r;y<=r;y++)for(int x=-r;x<=r;x++){
            if(FMath::Max(FMath::Abs(x),FMath::Abs(y))!=r)continue;
            const FVector Next(-16.+15*x,504.+15*y,N.P.Z);
            if(FVector::Dist2D(N.P,Next)<28.)continue;
            if(!Place(K,Next,N.Angle,Shelf?-1:-2))continue;
            Apply();FinishEdit();GotoView(0);StoragePage=-1;
            Message(Parts[K].Label+TEXT("  已移到空地    R 归位"));
            return;
        }
    }
    FinishEdit();Message(TEXT("找不到足够的空地，请先腾出位置"));
}
void ALabController::StorageAction(int32 Id){
    if(Id==400){
        if(StoragePage>=0){StoragePage=-1;return;}
        ShowDecor(false);StoragePage=FMath::Max(0,StorageCategory(Selected));return;
    }
    if(Id>=401&&Id<=404){StoragePage=Id-401;return;}
    if(Id==405){TakeOut(Selected);return;}
    if(Id>=500&&Id<600){
        int k=Id-500;
        if(Valid(k)&&StorageCategory(k)>=0){Selected=k;bFollow=false;}
        return;
    }
    if(Id>=600&&Id<700)TakeOut(Id-600);
}
bool ALabController::MeasureKeys(){
    if(Typing<0)return false;
    auto Tap=[&](FKey K){return WasInputKeyJustPressed(K);};
    if(Tap(EKeys::Enter)){
        const int Axis=Typing;Typing=-1;
        if(!Entry.IsEmpty()&&Entry.IsNumeric()){
            double X=FCString::Atod(*Entry);
            const double Low[]={35.,35.,30.,8.},High[]={600.,440.,125.,24.};
            if(X<Low[Axis]||X>High[Axis]){
                Message(FString::Printf(TEXT("可输入 %.0f — %.0f cm"),Low[Axis],High[Axis]));return true;
            }
            BeginEdit();SetMeasure(Axis,X);FinishEdit();
        }
    }else if(Tap(EKeys::BackSpace)){if(Entry.IsEmpty())Typing=-1;else Entry.LeftChopInline(1);}
    else if(Tap(EKeys::Delete))Entry.Reset();
    else if((Tap(EKeys::Period)||Tap(EKeys::Decimal))&&!Entry.Contains(TEXT("."))&&!Entry.IsEmpty())Entry+=TEXT(".");
    else{
        const FKey Digits[]={EKeys::Zero,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine};
        const FKey PadKeys[]={EKeys::NumPadZero,EKeys::NumPadOne,EKeys::NumPadTwo,EKeys::NumPadThree,EKeys::NumPadFour,EKeys::NumPadFive,EKeys::NumPadSix,EKeys::NumPadSeven,EKeys::NumPadEight,EKeys::NumPadNine};
        for(int i=0;i<10;++i)if(Tap(Digits[i])||Tap(PadKeys[i])){
            const int Dot=Entry.Find(TEXT("."));
            if((Dot<0&&Entry.Len()<3)||(Dot>=0&&Entry.Len()==Dot+1))Entry+=FString::FromInt(i);
        }
    }
    return true;
}
