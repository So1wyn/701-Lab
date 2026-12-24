#include "InputKeyEventArgs.h"
void ALabController::RunTest(float Delta){
    if(Step==0)IFileManager::Get().MakeDirectory(*(FPaths::ProjectSavedDir()/TEXT("QA")),true);
    ++Step;
    auto Assert=[&](bool Ok,FString Msg){
        if(!Ok)TestFailures++;
        UE_LOG(LogLabPlay,Display,TEXT("%s %s"),Ok?TEXT("PASS"):TEXT("FAIL"),*Msg);
    };
    auto Capture=[&](const TCHAR* Name){
        FString P=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("QA")/(FString(Name)+TEXT(".png")));
        FScreenshotRequest::RequestScreenshot(P,false,false);
    };
    auto Locate=[&](int32 Want,FVector2D& Pt){
        int32 X,Y;GetViewportSize(X,Y);FVector2D Mid;
        ProjectWorldLocationToScreen(Parts[Want==55?124:Want].Actor->GetActorLocation(),Mid);
        double Best=1e8;
        for(int32 J=90;J<Y-129;J+=6)for(int32 I=20;I<X-20;I+=6){
            FVector2D Dbl(I,J);double D=FVector2D::Distance(Mid,Dbl);if(D>=Best)continue;
            if(Pick(Dbl)==Want&&HitControl(Dbl)<0){Best=D;Pt=Dbl;}
        }
        return Best<1e8;
    };
    auto DragBy=[&](int32 K,FVector Target){
        FVector2D At=FVector2D::ZeroVector,To;
        if(!Locate(K,At)){Assert(false,FString::Printf(TEXT("pixel target %d not found"),K));return;}
        Mouse=At;Press(At);
        const FVector Start=Layout.Objects[K].P;
        if(ProjectWorldLocationToScreen(UEPoint(Grab+Target),To)){
            for(int32 J=1;J<=18;J++){
                Mouse=At+(To-At)*(J/18.);Held(Mouse,(To-At)/18.,.02f,false);
            }
        }
        Release();const double Moved=FVector::Distance(Start,Layout.Objects[K].P);
        Assert(Selected==K&&Moved>.5,FString::Printf(TEXT("pixel drag %d (%.0f,%.0f), moved %.2f cm"),K,At.X,At.Y,Moved));
    };
    if(bQuickLibrary){
        RunLibraryChecks(Step,false);
        if(Step==148){
            UE_LOG(LogLabPlay,Display,TEXT("LIBRARY COMPLETE failures %d"),TestFailures);
            FPlatformMisc::RequestExit(false);
        }
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("LabTray"))){
        if(Step==38){
            Assert(bDecor&&Selected==TrayID&&Layout.Tray.Exists()&&HitControl(FVector2D(0.,0.))<0,TEXT("standalone decor boot with menu and mesh"));
            Capture(TEXT("Startup"));
        }
        if(Step==46){
            Slot(false);
            Assert(Layout.Tray.Exists()&&FMath::IsNearlyEqual(Layout.Tray.Bounds().GetSize().X,147.5,.001)&&Layout.Objects[51].P.X>-200.,TEXT("second UE session loaded custom tray and relocated cabinet"));
        }
        RunInventoryReload(Step);
        RunLibraryChecks(Step,true);
        if(Step==74){
            UE_LOG(LogLabPlay,Display,TEXT("DECOR BOOT COMPLETE failures %d"),TestFailures);
            FPlatformMisc::RequestExit(false);
        }
        return;
    }
    if(Step==50){
        Capture(TEXT("Entry"));
        for(int32 K:Order){
            if(Parts[K].Type==EItem::Rig||!Valid(K))continue;
            double Best=0;
            for(int32 I=0;I<8;I++){
                Layout=Original;auto N=Layout.Objects[K];
                auto X=Turn(FVector(2.,0,0),45.*I);bool Ok=Place(K,N.P+X,N.Angle);
                if(Ok)Best=FMath::Max(Best,FVector::Dist(N.P,Layout.Objects[K].P));
            }
            Assert(Best>.1,FString::Printf(TEXT("unit %03d %s translation %.1f cm"),K,*Parts[K].Label,Best));
        }
        Layout=Original;Apply();bChanged=false;
        for(int32 R=0;R<2;R++){
            int32 K=55+R,A=124+10*R;auto* Car=Parts[K].Actor;auto* Pay=Parts[A].Actor;
            FVector Start=Car->GetActorLocation();double Worst=0;
            for(int32 J=1;J<=200;++J){
                Drive(R,Rail[R].Total*J/200.,0.);// Compare the carriage body centre, not the asymmetric combined mesh pivot.
                auto Pos=Room(Car->GetActorTransform().TransformPosition(UEPoint(Original.Objects[K].P-Parts[K].Original)));
                auto Goal=Rail[R].At(Rail[R].Total*J/200.)-Rail[R].Origin+Original.Objects[K].P;
                Worst=FMath::Max(Worst,FVector::Distance(Pos,Goal));
            }
            Assert(Car->GetActorLocation().Equals(Start,.03)&&Worst<.03,FString::Printf(TEXT("loop %d 200 points deviation %.4f cm"),R,Worst));
            Drive(R,0.,-99.);double Low=Pay->GetActorLocation().Z;
            Drive(R,0.,99.);double High=Pay->GetActorLocation().Z;
            Assert(FMath::Abs((High-Low)-(R?61.:78.))<.02&&Car->GetActorLocation().Equals(Start,.03)&&Pay->GetActorScale3D().Equals(FVector::OneVector),FString::Printf(TEXT("lift %d travel %.1f cm, carriage stays on rail"),R,High-Low));
            Drive(R,0.,0.);
        }
        Layout=Before=Original;bChanged=false;Apply();
    }
    if(Step==55)DragBy(19,FVector(22,-46,0));
    if(Step==88)Capture(TEXT("Chair"));
    if(Step==93){
        Restore(false);Assert(Layout.Objects[19].P.Equals(Original.Objects[19].P,.001),TEXT("undo"));
        Restore(true);Assert(!Layout.Objects[19].P.Equals(Original.Objects[19].P,.01),TEXT("redo"));
        auto Old=Layout;Slot(true);Action(14);Slot(false);
        Assert(Old.Objects[19].P.Equals(Layout.Objects[19].P,.001)&&!Layout.Objects[19].P.Equals(Original.Objects[19].P,.01),TEXT("save reset reload"));
        Layout=Original;Apply();NoticeTime=0;Action(1);
    }
    if(Step==120){
        DragBy(103,FVector(0,-8,0));
        Assert(Layout.Objects[26].P.Equals(Original.Objects[26].P,.001)&&Layout.Objects[104].P.Equals(Original.Objects[104].P,.001),TEXT("moving one monitor leaves desk and sibling untouched"));
    }
    if(Step==145)Capture(TEXT("Monitor"));
    if(Step==152){
        auto Prev=Layout;
        DragBy(26,FVector(-29,0,0));
        const FVector D=Layout.Objects[26].P-Prev.Objects[26].P;
        Assert(D.Size()>.5&&(Layout.Objects[103].P-Prev.Objects[103].P).Equals(D,.01)&&(Layout.Objects[104].P-Prev.Objects[104].P).Equals(D,.01),TEXT("desk carries repositioned displays"));
    }
    if(Step==179)Capture(TEXT("Desk"));
    if(Step==186){Layout=Original;Apply();DragBy(30,FVector(-20,0,0));}
    if(Step==210)Capture(TEXT("Tower"));
    if(Step==215){Layout=Original;Apply();Action(2);}
    if(Step==241){
        FVector2D Where;
        if(Locate(55,Where)){
            Press(Where);Held(Where+FVector2D(121,0),FVector2D(121,0),.02f,false);Release();
            Assert(IsRig()&&Layout.Pose[0].Distance>.01,TEXT("picked arm and moved on rail"));
        }else Assert(false,TEXT("arm pick"));
        for(auto& C:Controls)if(C.Id==31){
            FVector2D Loc=C.Rect.GetCenter();Loc.X-=C.Rect.GetSize().X*.16;
            Press(Loc);Release();
        }
        Assert(Layout.Pose[0].Lift< -5.,TEXT("lift slider responds"));
    }
    if(Step==285)Capture(TEXT("Arm"));
    if(Step==289){bHiddenUI=true;TraceMode(true);}
    if(Step==475)Capture(TEXT("PathTrace"));
    if(Step==484){
        Drive(0,163.,22.);Assert(!bTracing,TEXT("drag returns to interactive lighting"));
        GotoView(0);bHiddenUI=false;
    }
    if(Step==522)Capture(TEXT("MovedArm"));
    auto Key=[&](FKey K,EInputEvent Type){
        InputKey(FInputKeyEventArgs(GetWorld()->GetGameViewport()->Viewport,FInputDeviceId::CreateFromInternalId(0),K,Type,Type==IE_Released?0.f:1.f,false,FPlatformTime::Cycles64()));
    };
    if(Step==540)Key(EKeys::Two,IE_Pressed);
    if(Step==543)Key(EKeys::Two,IE_Released);
    if(Step==546){Assert(View==1,TEXT("live keyboard camera switch"));Key(EKeys::W,IE_Pressed);}
    if(Step==556)Key(EKeys::W,IE_Released);
    if(Step==559){Assert(!EyePos.Equals(Views[1],.5),TEXT("live keyboard camera travel"));Key(EKeys::Three,IE_Pressed);}
    if(Step==562)Key(EKeys::Three,IE_Released);
    if(Step==565){Assert(Selected==55&&bFollow,TEXT("arm tracking shortcut"));Key(EKeys::Up,IE_Pressed);}
    if(Step==576)Key(EKeys::Up,IE_Released);
    if(Step==582){Assert(Layout.Pose[0].Lift>22.1,TEXT("live arrow-key lift"));Capture(TEXT("Travel"));}
    auto Tap=[&](int Id){
        FVector2D At=FVector2D::ZeroVector;bool Found=false;
        for(auto& C:Controls)if(C.Id==Id){At=C.Rect.GetCenter();Found=true;break;}
        if(!Found||HitControl(At)!=Id){Assert(false,FString::Printf(TEXT("no clickable button %d"),Id));return false;}
        Mouse=At;Press(At);Release();Mouse=FVector2D(-50.,-50.);return true;
    };
    if(Step==590){
        Action(14);Action(0);NoticeTime=0;
        Assert(Parts[47].Actor&&Parts[93].Actor&&Valid(75)&&Valid(60),TEXT("storage tagged and ready"));
        auto Hold=Layout;
        // The old layout format has no tray or new unit records.
        auto Json=MakeShared<FJsonObject>();TArray<TSharedPtr<FJsonValue>> RawNumbers;
        auto Num=[&](double n){RawNumbers.Add(MakeShared<FJsonValueNumber>(n));};
        for(int i=0;i<Hold.Objects.Num();i++){
            FNode701 N=Hold.Objects[i];if(i==19)N.P.Y-=20.;
            if(Parts[i].Type==EItem::Prop||Parts[i].Type==EItem::Shelf||i==85||i==89||i==TrayID)N=FNode701();
            Num(N.P.X);Num(N.P.Y);Num(N.P.Z);Num(N.Angle);Num(N.Parent);
        }
        for(int i=0;i<4;i++)Num(0);
        Json->SetStringField(TEXT("scene"),TEXT("701-v14.2"));Json->SetArrayField(TEXT("units"),RawNumbers);
        FString Str;auto Writer=TJsonWriterFactory<>::Create(&Str);FJsonSerializer::Serialize(Json,Writer);
        FFileHelper::SaveStringToFile(Str,*(FPaths::ProjectSavedDir()/TEXT("QA/LayoutCheck.json")));
        Slot(false);
        Assert(!Layout.Tray.Exists()&&Layout.Objects[63].Parent==47&&Layout.Objects[75].P.Equals(Original.Objects[75].P,.001)&&Layout.Objects[19].P.Y<Original.Objects[19].P.Y-19.,TEXT("legacy layout accepted without losing storage poses"));
        Layout=Original;Apply();Undo.Reset();Redo.Reset();NoticeTime=0;
    }
    if(Step==609){
        auto Prev=Layout;
        DragBy(51,FVector(48.,0,0));
        const auto D=Layout.Objects[51].P-Prev.Objects[51].P;
        Assert((Layout.Objects[64].P-Prev.Objects[64].P).Equals(D,.01)&&Layout.Objects[50].P.Equals(Prev.Objects[50].P,.001),TEXT("cabinet and matching bin move together without neighbour"));
    }
    if(Step==627)Capture(TEXT("Cabinet"));
    if(Step==631){Layout=Original;Apply();DragBy(60,FVector(51.,26.,0));}
    if(Step==646)Capture(TEXT("Tripod"));
    if(Step==651){Layout=Original;Apply();DragBy(69,FVector(45.,36.,0));}
    if(Step==666)Capture(TEXT("Boxes"));
    if(Step==670){Action(14);Action(0);NoticeTime=0;Tap(100);}
    if(Step==678){Tap(101);Assert(bDecor&&Selected==TrayID&&Layout.Tray.Exists()&&TrayMesh->GetNumSections()>=4,TEXT("placed experimental sand tray from menu"));}
    if(Step==710){Capture(TEXT("Sand"));Assert(TrayMesh->GetMaterial(0)&&TrayMesh->GetMaterial(0)->GetName()==TEXT("MI_LabSand"),TEXT("grain material"));}
    if(Step==714&&Layout.Tray.Exists()){
        DragBy(TrayID,FVector(8,8,0));
        const auto S=Layout.Tray.Bounds().GetSize();
        Selected=TrayID;Action(23);Assert(Layout.Objects[TrayID].Angle>9.,TEXT("tray rotates"));
        Action(22);
        Tap(131);Tap(133);Tap(135);Tap(137);
        Assert(FMath::IsNearlyEqual(Layout.Tray.Bounds().GetSize().X,S.X+1.,.001)&&FMath::IsNearlyEqual(Layout.Tray.Bounds().GetSize().Y,S.Y+1.,.001)&&Layout.Tray.Height==77.&&Layout.Tray.Depth==16.,TEXT("all four precise dimensions"));
    }
    if(Step==718&&Layout.Tray.Exists()){
        for(const auto& C:Controls)if(C.Id==112){
            auto M=C.Rect.GetCenter();M.X=C.Rect.Min.X+.59*C.Rect.GetSize().X;Press(M);Release();break;
        }
        Assert(Layout.Tray.Height==86.,TEXT("height scrubber"));
        Tap(121);Assert(Layout.Tray.Ring.Num()==28,TEXT("elliptic outline"));
    }
    if(Step==742)Capture(TEXT("Oval"));
    if(Step==746&&Layout.Tray.Exists()){
        Tap(123);Assert(Layout.Tray.Ring.Num()==6,TEXT("hexagonal outline"));
        Tap(122);Assert(Layout.Tray.Ring.Num()==6&&Layout.Tray.Area()<10500.,TEXT("concave outline"));
    }
    if(Step==766)Capture(TEXT("SandL"));
    if(Step==770&&Layout.Tray.Exists()){
        Tap(104);
        Assert(bLargePlan,TEXT("enlarged plan"));
    }
    if(Step==776&&Layout.Tray.Exists()){
        Tap(300);Assert(Layout.Tray.Ring.Num()==7,TEXT("insert midpoint"));
    }
    if(Step==780&&Layout.Tray.Exists()){
        const double A=Layout.Tray.Area();
        for(const auto& C:Controls)if(C.Id==201){
            auto At=C.Rect.GetCenter(),D=FVector2D(7.,22.)*PlanScale;
            Press(At);Held(At+D,D,.016f,false);Release();break;
        }
        Assert(Layout.Tray.Area()<A-100.,TEXT("dragged custom vertex on editing grid"));
        auto T=Layout.Tray;
        if(T.Ring.Num()>3){
            auto Broken=T;Swap(Broken.Ring[0],Broken.Ring[3]);
            Assert(!SetTray(Broken)&&Layout.Tray.Same(T),TEXT("reject invalid polygon without mutation"));
        }
        NoticeTime=0;
    }
    if(Step==795)Capture(TEXT("Plan"));
    if(Step==798&&Layout.Tray.Exists()){
        Tap(106);Assert(Layout.Tray.Ring.Num()==6,TEXT("deleted vertex"));
        Restore(false);Assert(Layout.Tray.Ring.Num()==7,TEXT("undo restores vertex"));Tap(104);Tap(109);
        Selected=TrayID;
        auto Prev=Layout;Slot(true);Tap(103);
        Assert(!Layout.Tray.Exists()&&!TrayMesh->GetNumSections()&&!Valid(TrayID),TEXT("removed sand tray and collision"));
        Restore(false);Assert(Layout.Tray.Same(Prev.Tray)&&Valid(TrayID),TEXT("undo removal"));
        Restore(true);Assert(!Layout.Tray.Exists(),TEXT("redo removal"));Slot(false);
        Assert(Layout.Tray.Same(Prev.Tray)&&Layout.Objects[TrayID].P.Equals(Prev.Objects[TrayID].P,.01),TEXT("restored exact custom outline, pose, height and finish"));
        Assert(!Place(TrayID,Layout.Objects[19].P,0),TEXT("tray and furniture mutual clearance"));
        NoticeTime=0;
    }
    if(Step==829)Capture(TEXT("Custom"));
    if(Step==835){bHiddenUI=true;TraceMode(true);}
    if(Step==1008)Capture(TEXT("SandPath"));
    if(Step==1014){
        TraceMode(false);bHiddenUI=false;
        int n=0,Restored=0;
        for(int k=0;k<100;k++)if(StorageCategory(k)>=0){
            Layout=Original;Apply();
            TakeOut(k);
            if(FVector::Dist2D(Layout.Objects[k].P,Original.Objects[k].P)>27.9)n++;
            else Assert(false,FString::Printf(TEXT("could not take out %d"),k));
            Action(24);
            if(Layout.Objects[k].P.Equals(Original.Objects[k].P,.003)&&Layout.Objects[k].Parent==Original.Objects[k].Parent)Restored++;
            else Assert(false,FString::Printf(TEXT("failed return to shelf or floor %d"),k));
        }
        Assert(n==38&&Restored==38,FString::Printf(TEXT("storage to clear space %d and back %d"),n,Restored));
        Layout=Original;Apply();Action(0);Action(100);Undo.Reset();Redo.Reset();NoticeTime=0.;
    }
    if(Step==1019)Tap(101);
    if(Step==1023){Tap(140);Key(EKeys::One,IE_Pressed);}
    if(Step==1025)Key(EKeys::One,IE_Released);
    if(Step==1027)Key(EKeys::Four,IE_Pressed);
    if(Step==1029)Key(EKeys::Four,IE_Released);
    if(Step==1031)Key(EKeys::Seven,IE_Pressed);
    if(Step==1033)Key(EKeys::Seven,IE_Released);
    if(Step==1035)Key(EKeys::Period,IE_Pressed);
    if(Step==1037)Key(EKeys::Period,IE_Released);
    if(Step==1039)Key(EKeys::Five,IE_Pressed);
    if(Step==1041)Key(EKeys::Five,IE_Released);
    if(Step==1042)Capture(TEXT("Measure"));
    if(Step==1043)Key(EKeys::Enter,IE_Pressed);
    if(Step==1045)Key(EKeys::Enter,IE_Released);
    if(Step==1048){
        Assert(Layout.Tray.Exists()&&FMath::IsNearlyEqual(Layout.Tray.Bounds().GetSize().X,147.5,.001),TEXT("direct numeric dimension entry 147.5 cm"));
        Slot(true);Action(14);Slot(false);
        Assert(Layout.Tray.Exists()&&FMath::IsNearlyEqual(Layout.Tray.Bounds().GetSize().X,147.5,.001),TEXT("147.5 cm dimension retained after serialization"));
        Action(14);Action(0);NoticeTime=0.;
    }
    if(Step==1052)Key(EKeys::M,IE_Pressed);
    if(Step==1054)Key(EKeys::M,IE_Released);
    if(Step==1058){Assert(StoragePage==0,TEXT("keyboard storage access"));Tap(551);}
    if(Step==1066)Capture(TEXT("Storage"));
    if(Step==1070){
        Assert(Selected==51,TEXT("named cabinet selection"));Tap(651);
        Assert(FVector::Dist2D(Layout.Objects[51].P,Original.Objects[51].P)>150&&StoragePage<0,TEXT("obstructed cabinet moved from list"));
        Assert((Layout.Objects[64].P-Original.Objects[64].P).Equals(Layout.Objects[51].P-Original.Objects[51].P,.01),TEXT("carried bin after transfer"));
        NoticeTime=0;
    }
    if(Step==1107)Capture(TEXT("Transfer"));
    if(Step==1111){
        Slot(true);auto Moved=Layout.Objects[51].P;Action(14);Slot(false);
        Assert(!Layout.Tray.Exists()&&Layout.Objects[51].P.Equals(Moved,.01),TEXT("storage persists in saved layout without sand tray"));
        ShowDecor(true);Action(101);BeginEdit();SetMeasure(0,147.5);FinishEdit();
        Assert(Layout.Tray.Exists()&&FMath::IsNearlyEqual(Layout.Tray.Bounds().GetSize().X,147.5,.001),TEXT("space search avoids transferred cabinet"));
        Slot(true);
    }
    if(Step>1111)RunInventoryChecks(Step-1111);
    if(Step>1260)RunLibraryChecks(Step-1260,false);
    if(Step==1408){
        UE_LOG(LogLabPlay,Display,TEXT("TEST COMPLETE failures %d"),TestFailures);
        FPlatformMisc::RequestExit(false);
    }
}

// Deterministic local replay in an offscreen viewport. Exercises the normal input path.
void ALabController::DemoFrame(){
    int32 F=++Step-72;
    if(Step==1){
        auto Folder=FPaths::ProjectSavedDir()/TEXT("QA");IFileManager::Get().MakeDirectory(*Folder,true);
        Raw.Reset(IFileManager::Get().CreateFileWriter(*(Folder/TEXT("Walkthrough.bgra"))));
        CaptureHandle=UGameViewportClient::OnScreenshotCaptured().AddLambda([this](int32 X,int32 Y,const TArray<FColor>& Pixels){
            if(!Raw)return;
            if(!Captured)UE_LOG(LogLabPlay,Display,TEXT("First image %d x %d"),X,Y);
            Raw->Serialize((void*)Pixels.GetData(),int64(Pixels.Num())*sizeof(FColor));++Captured;
        });
    }
    auto Key=[&](FKey K,EInputEvent Type){InputKey(FInputKeyEventArgs(GetWorld()->GetGameViewport()->Viewport,FInputDeviceId::CreateFromInternalId(0),K,Type,Type==IE_Released?0.f:1.f,false,FPlatformTime::Cycles64()));};
    auto Progress=[&](int32 Start,int32 End){double P=FMath::Clamp(double(F-Start)/(End-Start),0.,1.);return P*P*(3.-2.*P);};
    auto Move=[&](int32 Start,int32 End,int32 K,FVector Offset){
        if(F==Start-5){
            FVector2D Mid;ProjectWorldLocationToScreen(Parts[K].Actor->GetActorLocation(),Mid);
            double Best=1e8;int32 X,Y;GetViewportSize(X,Y);FVector Hit;
            for(int32 J=90;J<Y-130;J+=5)for(int32 I=30;I<X-30;I+=5){
                FVector2D P(I,J);double D=FVector2D::Distance(Mid,P);
                if(D<Best&&HitControl(P)<0&&Pick(P,&Hit)==K){Best=D;DemoA=P;}
            }
            DemoPointer=DemoA;Pick(DemoA,&Hit);FVector Anchor;
            if(Plane(DemoA,FMath::Min(Hit.Z,EyePos.Z-20.),Anchor))ProjectWorldLocationToScreen(UEPoint(Anchor+Offset),DemoB);
            else DemoB=DemoA+FVector2D(80,0);
        }
        if(F==Start)Key(EKeys::LeftMouseButton,IE_Pressed);
        if(F>=Start&&F<=End)DemoPointer=FMath::Lerp(DemoA,DemoB,Progress(Start,End));
        if(F==End+1)Key(EKeys::LeftMouseButton,IE_Released);
        if(F==End+4)UE_LOG(LogLabPlay,Display,TEXT("Mouse replay expected %d selected %d travelled %.2f"),K,Selected,FVector::Dist(Layout.Objects[K].P,Original.Objects[K].P));
        if(F==End+8)DemoPointer=FVector2D(-200,-200);
    };
    auto Change=[&](int32 At,FKey K){
        if(F==At)Key(K,IE_Pressed);if(F==At+1)Key(K,IE_Released);
    };
    auto Slide=[&](int32 Start,int32 End,int32 Id,double StartValue,double EndValue){
        if(F>=Start-4&&F<=End)for(auto& Widget:Controls)if(Widget.Id==Id){
            DemoPointer=Widget.Rect.GetCenter();DemoPointer.X=Widget.Rect.Min.X+Widget.Rect.GetSize().X*FMath::Lerp(StartValue,EndValue,Progress(Start,End));
        }
        if(F==Start)Key(EKeys::LeftMouseButton,IE_Pressed);
        if(F==End+1)Key(EKeys::LeftMouseButton,IE_Released);
        if(F==End+6)DemoPointer=FVector2D(-200,-200);
    };
    Move(21,62,19,{22,-46,0});
    Change(82,EKeys::Two);
    Move(101,128,103,{0,-10,0});
    Move(145,185,26,{-40,0,0});
    Move(203,231,30,{-40,0,0});
    Change(248,EKeys::Three);
    Slide(269,347,30,.002,.144);
    Slide(365,429,31,44./78.,.22);
    Slide(440,495,31,.22,.84);
    if(F==507)UE_LOG(LogLabPlay,Display,TEXT("Arm final %.2f cm Z %+.2f"),Layout.Pose[0].Distance,Layout.Pose[0].Lift);
    if(F>=0&&F<518)FScreenshotRequest::RequestScreenshot(false);
    if(F==521){
        UGameViewportClient::OnScreenshotCaptured().Remove(CaptureHandle);CaptureHandle.Reset();Raw.Reset();
        UE_LOG(LogLabPlay,Display,TEXT("Recorded %d frames"),Captured);FPlatformMisc::RequestExit(false);
    }
}
