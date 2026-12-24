// Real in-game input, draw and collision checks. The inventory save uses an isolated QA file.
void ALabController::RunInventoryChecks(int32 Frame){
    auto Check=[&](bool Passed,const FString& Note){
        if(!Passed)++TestFailures;
        UE_LOG(LogLabPlay,Display,TEXT("%s stash %s"),Passed?TEXT("PASS"):TEXT("FAIL"),*Note);
    };
    auto Shot=[&](const TCHAR* Name){
        FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("QA")/(FString(Name)+TEXT(".png"))),false,false);
    };
    auto TapButton=[&](int Id){
        for(const auto& C:Controls)if(C.Id==Id){
            FVector2D P=C.Rect.GetCenter();
            if(HitControl(P)!=Id)continue;
            Mouse=P;Press(P);Release();Mouse=FVector2D(-50.,-50.);return;
        }
        Check(false,FString::Printf(TEXT("button %d unavailable"),Id));
    };
    auto KeyEvent=[&](FKey K,EInputEvent Type){
        InputKey(FInputKeyEventArgs(GetWorld()->GetGameViewport()->Viewport,FInputDeviceId::CreateFromInternalId(0),K,Type,Type==IE_Released?0.f:1.f,false,FPlatformTime::Cycles64()));
    };
    auto StartClean=[&](){
        Layout=Original;Selected=-1;Hover=-1;Action(0);Apply();bClearance=true;
        Undo.Reset();Redo.Reset();bChanged=false;NoticeTime=0;
    };
    auto Hidden=[&](int K){
        auto* A=Parts[K].Actor;
        return A&&A->IsHidden()&&!A->GetActorEnableCollision()&&Identify(A)<0;
    };
    if(Frame==1){
        StartClean();ShowDecor(true);Action(101);Action(122);Action(109);SetMeasure(0,146.5);
        Action(0);Drive(0,145.,-18.);Drive(1,253.,16.);
        const auto Test=Layout;int n=0;
        for(int K:Order){
            if(!InventoryItem(K,Layout)){Check(false,FString::Printf(TEXT("missing unit %d"),K));continue;}
            const FVector Previous=Parts[K].Actor->GetActorLocation();
            const int Many=Pack(K);Apply();
            bool OK=Many>0&&Hidden(K)&&!Valid(K);
            for(int i=0;i<Parts.Num();i++)if(Parts[i].Actor&&IsStored(i))OK&=Hidden(i);
            bool Relocated=false;
            const int Restored=Unpack(K,Relocated);Apply();
            OK&=Many==Restored&&!Relocated&&Layout.Stored.IsEmpty()&&Layout.WithParent.IsEmpty()&&Valid(K);
            OK&=!Parts[K].Actor->IsHidden()&&Parts[K].Actor->GetActorEnableCollision()&&Parts[K].Actor->GetActorLocation().Equals(Previous,.002);
            if(!OK)Check(false,FString::Printf(TEXT("unit %d / %s pack %d retrieve %d moved %d"),K,*Parts[K].Label,Many,Restored,Relocated));
            else ++n;
            Layout=Test;Apply();
        }
        Check(n==78,FString::Printf(TEXT("individual actor and collision round trips %d of 78"),n));
        Check(Layout.Tray.Same(Test.Tray)&&Layout.Pose[0].Distance==Test.Pose[0].Distance&&Layout.Pose[1].Lift==Test.Pose[1].Lift,TEXT("tray geometry and both rigs preserved"));
        StartClean();Selected=19;
    }
    if(Frame==8)KeyEvent(EKeys::T,IE_Pressed);
    if(Frame==11)KeyEvent(EKeys::T,IE_Released);
    if(Frame==14){
        Check(!bInventory&&Hidden(19)&&Selected<0&&Pick(FVector2D(188.,732.))!=19,TEXT("T packs chair without opening or intercepting picks"));
        KeyEvent(EKeys::I,IE_Pressed);
    }
    if(Frame==16)KeyEvent(EKeys::I,IE_Released);
    if(Frame==18){
        Check(bInventory&&bStoredTab,TEXT("I opens stored items after quiet packing"));
        TapButton(700);
    }
    if(Frame==20){
        Check(!bInventory&&bResumeInventory,TEXT("hide inventory with toolbar toggle"));
        Selected=23;Action(701);Selected=15;Action(701);
        Check(!bInventory&&Hidden(15)&&Hidden(23)&&Hidden(101)&&HitControl(FVector2D(178,285))<0,
              TEXT("consecutive desk packing leaves left side clickable"));
        Restore(false);Restore(false);KeyEvent(EKeys::I,IE_Pressed);
    }
    if(Frame==22)KeyEvent(EKeys::I,IE_Released);
    if(Frame==23){Check(bInventory&&bStoredTab,TEXT("I reopens stored items"));TapButton(1019);}
    if(Frame==25){
        Check(Valid(19)&&Selected==19,TEXT("retrieve by clicking a stored row"));
        TapButton(701);
    }
    if(Frame==28){
        Check(Hidden(19),TEXT("selected item toolbar button"));
        Restore(false);Check(Valid(19)&&!Parts[19].Actor->IsHidden(),TEXT("undo restores scene visibility"));
        Restore(true);Check(Hidden(19),TEXT("redo hides actor and collision again"));
        RetrieveItem(19);TapButton(703);
    }
    if(Frame==31)TapButton(705);
    if(Frame==34){Check(InventoryPage==1,TEXT("page navigation"));TapButton(819);}
    if(Frame==37){Check(Hidden(19),TEXT("store from scene list"));TapButton(712);}
    if(Frame==40){
        Check(InventoryRows().Num()>5&&InventoryFilter==2,TEXT("computer category filter"));TapButton(707);
    }
    if(Frame==44){
        Check(Hidden(103)&&Hidden(110)&&Valid(26)&&Valid(27)&&Valid(18),TEXT("pack only the computer category"));
        Restore(false);Check(Valid(103)&&Hidden(19),TEXT("one undo for a bulk edit"));
        StartClean();StoreItem(103,false);StoreItem(26,false);
        Check(Hidden(26)&&Hidden(104)&&Hidden(108)&&Hidden(103)&&Layout.WithParent.Contains(104)&&!Layout.WithParent.Contains(103),TEXT("desk groups only its visible devices"));
        RetrieveItem(26);
        Check(Hidden(103)&&Valid(104)&&Valid(26),TEXT("independently stored monitor stays packed"));
        const auto D=Layout.Objects[103].P-Layout.Objects[26].P;
        Selected=26;ShiftObject(FVector(-27,0,0));RetrieveItem(103);
        Check(Valid(103)&&Layout.Objects[103].Parent==26&&(Layout.Objects[103].P-Layout.Objects[26].P).Equals(D,.002),TEXT("monitor follows the new desk pose when restored"));
        StartClean();StoreItem(27,false);RetrieveItem(110);
        Check(Valid(27)&&Valid(28)&&Valid(110)&&Hidden(111)&&Hidden(112)&&Hidden(113),TEXT("single panel restores support chain without siblings"));
        StartClean();StoreItem(39,false);
        auto* Lamp=Parts[140].Actor?Parts[140].Actor->FindComponentByClass<ULightComponent>():nullptr;
        Check(Hidden(38)&&Hidden(140)&&Lamp&&!Lamp->IsVisible(),TEXT("task light and tool attachments disabled"));
        RetrieveItem(39);
        Check(Lamp&&Lamp->IsVisible(),TEXT("task light restored"));
        StartClean();StoreItem(51,false);Check(Hidden(64),TEXT("cabinet bin travels with cabinet"));
        RetrieveItem(64);Check(Valid(51)&&Valid(64),TEXT("bin retrieved directly with support"));
        StartClean();StoreItem(19,false);
        const FVector SavedPos=Original.Objects[19].P;
        bool Fits=Place(18,SavedPos,0.);
        Check(Fits,TEXT("space of packed chair is reusable"));
        Apply();const FVector Occupant=Layout.Objects[18].P;RetrieveItem(19);
        Check(Valid(19)&&Layout.Objects[18].P.Equals(Occupant,.01)&&FVector::Dist2D(SavedPos,Layout.Objects[19].P)>25.,TEXT("occupied position resolves to clear space; occupant unchanged"));
        StartClean();Drive(0,171.,-21.);Drive(1,109.,9.);
        StoreItem(55,false);StoreItem(56,false);
        bool Gone=true;
        for(int i:{55,56,121,122,123,124,125,131,132,133,134})Gone&=Hidden(i);
        Action(2);
        Check(Gone&&!IsRig()&&!Drive(0,0,0)&&bInventory,TEXT("rig buttons cannot operate hidden assemblies"));
        RetrieveItem(55);
        Check(Valid(55)&&!Parts[124].Actor->IsHidden()&&Layout.Pose[0].Distance==171.&&Layout.Pose[0].Lift==-21.&&Hidden(56),TEXT("independent rail position and lift"));
        StartClean();Action(100);Action(101);Action(122);SetMeasure(0,147.5);Action(109);
        StoreItem(TrayID,false);ShowDecor(true);NoticeTime=0.;
    }
    if(Frame==49){
        const auto Saved=Layout.Tray;
        Check(Hidden(TrayID)&&Saved.Exists()&&FitTray(Layout,19),TEXT("custom sand tray stored without occupying the room"));
        TapButton(716);
        Check(Valid(TrayID)&&Saved.Same(Layout.Tray)&&bDecor&&Selected==TrayID,TEXT("retrieve and re-edit the original tray"));
        Action(0);OpenInventory(true,false);NoticeTime=0.;
    }
    if(Frame==55)TapButton(707);
    if(Frame==60){
        bool Empty=true;
        for(int K:Order)Empty&=Hidden(K)&&!Valid(K);
        Check(Empty&&Layout.Stored.Num()==78&&bStoredTab,TEXT("all movable objects packed in one transaction"));
        NoticeTime=0.;
    }
    if(Frame==84)Shot(TEXT("InventoryCleared"));
    if(Frame==86)TapButton(706);
    if(Frame==90){
        Check(!Layout.Stored.Num()&&Valid(TrayID)&&Valid(55)&&Valid(39)&&Valid(140),TEXT("all original positions restored after clearing the room"));
        Restore(false);Check(Layout.Stored.Num()==78,TEXT("undo restore-all"));
        Restore(true);Check(!Layout.Stored.Num(),TEXT("redo restore-all"));
        Action(0);OpenInventory(true,false);NoticeTime=0.;
    }
    if(Frame==93)TapButton(711);
    if(Frame==96)TapButton(705);
    if(Frame==98){
        Check(!bStoredTab&&InventoryFilter==1&&InventoryPage==1,TEXT("set scene furniture list page two"));
        Action(700);
    }
    if(Frame==101){
        Selected=23;Action(701);Selected=15;Action(701);
        Check(!bInventory&&Hidden(15)&&Hidden(23),TEXT("hide persists while packing more desks"));
        NoticeTime=0;
    }
    if(Frame==103)Shot(TEXT("InventoryFolded"));
    if(Frame==105)TapButton(700);
    if(Frame==108){
        Check(bInventory&&!bStoredTab&&InventoryFilter==1&&InventoryPage==1,
              TEXT("expand restores category, tab and page"));
        Restore(false);Restore(false);OpenInventory(true,false);NoticeTime=0.;
    }
    if(Frame==112)Shot(TEXT("InventoryScene"));
    if(Frame==114){
        Drive(0,237.,-17.);Drive(1,369.,7.);
        StoreItem(55,false);StoreItem(60,false);StoreItem(51,false);StoreItem(103,false);
        StoreItem(19,false);StoreItem(69,false);StoreItem(TrayID,false);
        Selected=-1;OpenInventory(true,true);
        Check(Layout.Stored.Num()==8,TEXT("mixed contents ready for disk save"));
        Slot(true,true);NoticeTime=0.;
    }
    if(Frame==146)Shot(TEXT("Inventory"));
    if(Frame==149){
        Action(14);Check(!Layout.Stored.Num()&&!Layout.Tray.Exists(),TEXT("restore initial room clears temporary inventory"));
        Slot(false,true);Check(Layout.Stored.Num()==8&&Hidden(TrayID)&&Hidden(55)&&Hidden(64),TEXT("layout slot restores full inventory"));
        FString Path=FPaths::ProjectSavedDir()/TEXT("QA/LayoutCheck.json");
        FString Existing;FFileHelper::LoadFileToString(Existing,*Path);
        TSharedPtr<FJsonObject> Object;
        if(FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Existing),Object)&&Object){
            Object->SetStringField(TEXT("scene"),TEXT("701-decor-1"));Object->RemoveField(TEXT("inventory"));
            FString Encoded;auto W=TJsonWriterFactory<>::Create(&Encoded);FJsonSerializer::Serialize(Object.ToSharedRef(),W);
            FFileHelper::SaveStringToFile(Encoded,*Path);Slot(false);
            Check(!Layout.Stored.Num()&&Valid(TrayID)&&Layout.Objects[51].P.X>-200.,TEXT("pre-inventory decor layout loads"));
            FFileHelper::SaveStringToFile(Existing,*Path);
        }else Check(false,TEXT("legacy fixture"));
    }
}
void ALabController::RunInventoryReload(int32 Frame){
    if(Frame==50){
        Slot(false,true);
        const bool OK=Layout.Stored.Num()==8&&IsStored(TrayID)&&Parts[TrayID].Actor->IsHidden()&&IsStored(64)&&Layout.WithParent.Contains(64)&&IsStored(55)&&!Parts[124].Actor->GetActorEnableCollision();
        if(!OK)++TestFailures;
        UE_LOG(LogLabPlay,Display,TEXT("%s stash second UE session loaded stored groups"),OK?TEXT("PASS"):TEXT("FAIL"));
    }
    if(Frame==54){
        RetrieveItem(51);RetrieveItem(55);RetrieveItem(TrayID);
        bool OK=Valid(51)&&Valid(64)&&Valid(55)&&Layout.Pose[0].Distance==237.&&Layout.Pose[0].Lift==-17.&&Valid(TrayID)&&Layout.Tray.Ring.Num()==6&&Layout.Tray.Finish==1&&FMath::IsNearlyEqual(Layout.Tray.Bounds().GetSize().X,147.5,.001)&&Layout.Stored.Num()==4;
        if(!OK)++TestFailures;
        UE_LOG(LogLabPlay,Display,TEXT("%s stash second UE session restored exact support, arm and polygon"),OK?TEXT("PASS"):TEXT("FAIL"));
    }
}
