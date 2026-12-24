int32 ALabController::HitControl(FVector2D Screen)const{
    if(bHiddenUI)return -1;
    for(int32 I=Controls.Num()-1;I>=0;--I)if(Controls[I].Rect.IsInside(Screen))return Controls[I].Id;
    return -1;
}
void ALabController::Action(int32 Id){
    if(Id>=1500){LibraryAction(Id);return;}
    if(Id>=700){InventoryAction(Id);return;}
    if(Id>=100){DecorAction(Id);return;}
    if((Id==2||Id==19||Id==20)&&IsStored(Id==20?56:55)){
        OpenInventory(true);InventoryFilter=5;
        Message(TEXT("轨道设备已收起，请先在收纳栏取回"));return;
    }
    if(Id>=0&&Id<6){
        ShowDecor(false);
        const int32 Cams[]={0,1,2,5,7,9};GotoView(Cams[Id]);Selected=Id==2?55:-1;bInfo=false;
        if(Id==2){bFollow=true;FollowArm();}return;
    }
    switch(Id){
    case 10:Restore(false);break;
    case 11:Restore(true);break;
    case 12:Slot(true);break;
    case 13:Slot(false);break;
    case 14:BeginEdit();TraceMode(false);Layout=Original;Apply();bChanged=true;FinishEdit();Selected=-1;Message(TEXT("已还原全部物件  ·  可撤销"));break;
    case 15:if(bDecor||bInventory||bLibrary||StoragePage>=0)ShowDecor(false);bInfo=!bInfo;break;
    case 16:TraceMode(!bTracing);break;
    case 17:bHiddenUI=!bHiddenUI;break;
    case 18:Selected=-1;bFollow=false;break;
    case 19:ShowDecor(false);Selected=55;FollowArm();break;
    case 20:ShowDecor(false);Selected=56;FollowArm();break;
    case 21:bShowRail=!bShowRail;break;
    case 22:case 23:if(Valid(Selected)&&!IsRig()){
        BeginEdit();ShiftObject(FVector::ZeroVector,Id==22?-10.:10.);FinishEdit();
    }break;
    case 24:if(Valid(Selected)){
        int32 K=Selected;BeginEdit();TraceMode(false);
        if(IsRig()){Layout.Pose[K-55]=FRigPose701{};bChanged=true;}
        else{
            auto Home=Original.Objects[K];
            if(Home.Parent>=0){
                auto& Parent=Layout.Objects[Home.Parent];
                Home.P=Parent.P+Turn(Home.P-Original.Objects[Home.Parent].P,Parent.Angle);Home.Angle=Parent.Angle;
            }
            if(!Place(K,Home.P,Home.Angle,Home.Parent))Message(TEXT("已在原位或原位受阻"));
        }
        Apply();FinishEdit();
    }break;
    case 25:if(Valid(28))Selected=28;break;
    case 26:if(IsRig()){TraceMode(false);bFollow=!bFollow;FollowArm();}break;
    default:break;
    }
}
void ALabController::SetDial(int32 Id,FVector2D Screen){
    if(!IsRig())return;
    for(auto& Widget:Controls)if(Widget.Id==Id){
        double T=FMath::Clamp((Screen.X-Widget.Rect.Min.X)/Widget.Rect.GetSize().X,0.,1.);
        int32 R=Selected-55;FRigPose701 H=Layout.Pose[R];
        if(Id==30)Drive(R,T*Rail[R].Total,H.Lift);
        else Drive(R,H.Distance,FMath::Lerp(R?-40.:-44.,R?21.:34.,T));break;
    }
}
void ALabController::Press(FVector2D Screen){
    Typing=-1;Pressed=HitControl(Screen);OriginMouse=Screen;
    if(Pressed>=0){
        if(DrawingPoint()){
            BeginEdit();Vertex=Pressed-200;Selected=TrayID;bFollow=false;bInvalidPoint=false;
            FixedCenter=PlanCenter;FixedOrigin=PlanOrigin;FixedScale=PlanScale;
        }else if(MeasureDrag()){
            BeginEdit();Selected=TrayID;bFollow=false;SetDecorDial(Pressed,Screen);
        }else if(Pressed==30||Pressed==31){BeginEdit();SetDial(Pressed,Screen);}
        else Action(Pressed);
        return;
    }
    bInfo=false;StoragePage=-1;
    FVector Hit;Selected=Pick(Screen,&Hit);if(!IsRig())bFollow=false;
    if(!Valid(Selected))return;
    if(IsRig()&&bDecor)ShowDecor(false);
    Drag=Selected;BeginEdit();
    if(!IsRig()){
        GripZ=FMath::Min(Hit.Z,EyePos.Z-20.);
        if(!Plane(Screen,GripZ,Grab)){GripZ=EyePos.Z-42.;Grab=Hit;bTracking=false;}else bTracking=true;
        OriginGrab=Layout.Objects[Selected].P;
    }
}
void ALabController::Held(FVector2D Screen,FVector2D Delta,float Seconds,bool Shift){
    if(DrawingPoint()){if((Screen-OriginMouse).Size()>1.)EditPoint(Screen);return;}
    if(MeasureDrag()){SetDecorDial(Pressed,Screen);return;}
    if(Pressed==30||Pressed==31){SetDial(Pressed,Screen);return;}
    if(Drag<0||Selected!=Drag||Delta.IsNearlyZero())return;
    if(IsRig()){
        int32 R=Selected-55;auto H=Layout.Pose[R];
        if(Shift){Drive(R,H.Distance,H.Lift-Delta.Y*.18/HUDScale);return;}
        FVector Location=Parts[124+R*10].Actor->GetActorLocation();
        FVector V=UEPoint(Rail[R].At(H.Distance+2.5)-Rail[R].At(H.Distance-2.5));
        FVector2D A,B;
        double Ds=Delta.X*.24/HUDScale;
        if(ProjectWorldLocationToScreen(Location-V*.5,A)&&ProjectWorldLocationToScreen(Location+V*.5,B)){
            FVector2D Axis=B-A;
            if(Axis.Size()>2.)Ds=5.*(Delta|Axis)/Axis.SizeSquared();
        }
        Drive(R,H.Distance+FMath::Clamp(Ds,-50.,50.),H.Lift);
        return;
    }
    FVector Aim;
    if(bTracking&&Plane(Screen,GripZ,Aim)){
        FVector Wanted=OriginGrab+Aim-Grab;
        if((Parts[Selected].Type==EItem::Surface||StorageCategory(Selected)>=0)&&FVector::Dist2D(Wanted,Layout.Objects[Selected].P)>5.){
            TraceMode(false);
            if(Place(Selected,Wanted,Layout.Objects[Selected].Angle)){Apply();return;}
        }
        ShiftObject(Wanted-Layout.Objects[Selected].P);
    }else{
        FVector Forward=FRotator(0,Look.Yaw,0).Vector(),Right=FVector::UpVector^Forward;
        ShiftObject(Room(Right*Delta.X-Forward*Delta.Y)*.22/HUDScale);
    }
}
void ALabController::Release(){
    if(DrawingPoint())FinishPoint();
    if(Drag>=0||Pressed==30||Pressed==31||DrawingPoint()||MeasureDrag())FinishEdit();
    Pressed=Drag=-1;bTracking=false;
}
void ALabController::PlayerTick(float Delta){
    if(bDemo&&bReady)DemoFrame();
    Super::PlayerTick(Delta);
    if(!bReady||!Eye)return;
    if(bTest){RunTest(Delta);if(!((bQuickLibrary&&Step>=12&&Step<=21)||(!bQuickLibrary&&Step>=1272&&Step<=1281)||(Step>540&&Step<=581)||(Step>=1018&&Step<=1067)||(Step>=1118&&Step<=1133)))return;}
    if(NameOverlay.IsValid())return;
    auto Down=[&](FKey K)->bool{return IsInputKeyDown(K);};
    auto Just=[&](FKey K)->bool{return WasInputKeyJustPressed(K);};
    bool Shift=Down(EKeys::LeftShift)||Down(EKeys::RightShift),Ctrl=Down(EKeys::LeftControl)||Down(EKeys::RightControl);
    float X=0,Y=0;
    const bool HasPointer=bDemo||GetMousePosition(X,Y);
    if(bDemo){X=DemoPointer.X;Y=DemoPointer.Y;}
    Last=Mouse;if(HasPointer)Mouse={X,Y};
    FVector2D DeltaMouse=Mouse-Last;
    Hot=HasPointer?HitControl(Mouse):-1;
    if(Just(EKeys::LeftMouseButton)&&HasPointer){if(bNudging){bNudging=false;FinishEdit();}Press(Mouse);}
    if(NameOverlay.IsValid())return;
    if(Down(EKeys::LeftMouseButton)&&HasPointer&&!Just(EKeys::LeftMouseButton))Held(Mouse,DeltaMouse,Delta,Shift);
    if((Drag>=0||Pressed>=0)&&(!Down(EKeys::LeftMouseButton)||WasInputKeyJustReleased(EKeys::LeftMouseButton)))Release();
    bool Dragging=Drag>=0||Pressed==30||Pressed==31||DrawingPoint()||MeasureDrag();
    if(!Dragging&&MeasureKeys())return;
    if(!Dragging){
        const FKey Num[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six};
        for(int32 I=0;I<6;++I)if(Just(Num[I]))Action(I);
        if(Just(EKeys::H))Action(17);
        if(Just(EKeys::B)&&!Ctrl)Action(100);
        if(bDecor&&Just(EKeys::Delete))Action(106);
        if(Just(EKeys::V)&&!Ctrl)Action(107);
        if(Just(EKeys::M)&&!Ctrl)Action(400);
        if(Just(EKeys::I)&&!Ctrl)Action(700);
        if(Just(EKeys::K)&&!Ctrl)Action(1500);
        if(Just(EKeys::T)&&!Ctrl)Action(701);
        if(Just(EKeys::F1))Action(15);
        if(Just(EKeys::P))Action(16);
        if(Just(EKeys::F5))Action(12);
        if(Just(EKeys::F9))Action(13);
        if(Just(EKeys::Home))Action(0);
        if(Just(EKeys::R))Action(Ctrl?14:24);
        if(Just(EKeys::SpaceBar))Action(Selected==55?20:19);
        if(Just(EKeys::Tab)){
            bFollow=false;
            for(int32 i=0;i<Order.Num();++i){
                Selected=Order[(Order.Find(Selected)+1)%Order.Num()];
                if(Valid(Selected))break;
            }
        }
        if(Just(EKeys::BackSpace)){
            if(bLibrary)Action(PreviewFile.IsEmpty()?1500:1505);
            else if(bInventory)OpenInventory(false);
            else if(StoragePage>=0)StoragePage=-1;
            else if(bLargePlan)bLargePlan=false;
            else if(bDecor)ShowDecor(false);
            else {Selected=-1;bFollow=false;bInfo=false;}
        }
        if(Just(EKeys::Z)&&Ctrl)Restore(Shift);
        if(Just(EKeys::Y)&&Ctrl)Restore(true);
        if(Just(EKeys::L)&&!Ctrl)bShowRail=!bShowRail;
        if(Just(EKeys::G))Action(26);
        if(Down(EKeys::RightMouseButton)&&!Just(EKeys::RightMouseButton)){
            float Dx,Dy;GetInputMouseDelta(Dx,Dy);
            if(HasPointer&&!DeltaMouse.IsNearlyZero()){Dx=DeltaMouse.X;Dy=-DeltaMouse.Y;}
            if(FMath::Abs(Dx)+FMath::Abs(Dy)>.001){
                TraceMode(false);bFollow=false;Look.Yaw+=Dx*.155*Lens/85.;Look.Pitch+=Dy*.155*Lens/85.;SyncEye();
            }
        }
        double Slow=Ctrl?.25:1.;
        const double Dt=FMath::Min(double(Delta),.06);
        auto Axis=[&](FKey Pos,FKey Neg){return double(Down(Pos))-double(Down(Neg));};
        FVector Front=FRotator(0,Look.Yaw,0).Vector();FVector Right=FVector::UpVector^Front;
        FVector Motion=Front*Axis(EKeys::W,EKeys::S)+Right*Axis(EKeys::D,EKeys::A)+FVector::UpVector*Axis(EKeys::E,EKeys::Q);
        if(!Motion.IsNearlyZero())MoveEye(Motion.GetSafeNormal()*Dt*(Shift?225.:112.)*Slow);
        const int32 Wheel=(Just(EKeys::MouseScrollUp)?1:0)-(Just(EKeys::MouseScrollDown)?1:0);
        double DX=Axis(EKeys::Right,EKeys::Left),DY=Axis(EKeys::Up,EKeys::Down);
        const bool LibraryWheel=bLibrary&&(Hot==99||Hot>=1500);
        if(Wheel&&LibraryWheel&&!Ctrl){
            LibraryAction(Wheel>0?1506:1507);
            if(bNudging){bNudging=false;FinishEdit();}
        }else if(Wheel&&bInventory&&Hot>=0&&!Ctrl&&(Hot==99||Hot>=702)){
            InventoryPage+=Wheel>0?-1:1;
            if(bNudging){bNudging=false;FinishEdit();}
        }else if(Valid(Selected)&&(DX||DY||(Wheel&&!Ctrl))){
            if(!bNudging)BeginEdit();
            bNudging=true;
            if(IsRig()){
                const int32 R=Selected-55;const auto H=Layout.Pose[R];
                Drive(R,H.Distance+DX*Dt*Slow*(Shift?178.:82.),H.Lift+DY*Dt*Slow*31.+(Ctrl?0.:Wheel*3.));
            }else ShiftObject(Room((Right*DX+Front*DY)*Dt*Slow*47.),Ctrl?0.:Wheel*(Shift?2.:10.));
        }else if(bNudging){bNudging=false;FinishEdit();}
        if(Wheel&&(Ctrl||(!Valid(Selected)&&!LibraryWheel&&!(bInventory&&(Hot==99||Hot>=702))))){TraceMode(false);Lens=FMath::Clamp(Lens-Wheel*4.,30.,107.);SyncEye();}
    }
    Hover=(Hot<0&&HasPointer&&!Dragging&&!Down(EKeys::RightMouseButton))?Pick(Mouse):-1;
    CurrentMouseCursor=(Drag>=0||DrawingPoint())?EMouseCursor::GrabHandClosed:((Hot>=0||Hover>=0)?EMouseCursor::Hand:EMouseCursor::Default);
}
