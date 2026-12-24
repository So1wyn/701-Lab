// Exercise the real HUD controls. Native file pickers are substituted with files under Saved/QA.
void ALabController::RunLibraryChecks(int32 Frame,bool Reload){
    auto Check=[&](bool OK,const FString& Msg){
        if(!OK)++TestFailures;
        UE_LOG(LogLabPlay,Display,TEXT("%s library %s"),OK?TEXT("PASS"):TEXT("FAIL"),*Msg);
    };
    auto Tap=[&](int Id){
        for(auto& C:Controls)if(C.Id==Id){
            FVector2D At=C.Rect.GetCenter();
            if(HitControl(At)!=Id)continue;
            Mouse=At;Press(At);Release();Mouse={-50.,-50.};return;
        }
        Check(false,FString::Printf(TEXT("unavailable control %d"),Id));
    };
    auto Shot=[&](const TCHAR* Name,bool Slate=false){
        FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("QA")/(FString(Name)+TEXT(".png"))),Slate,false);
    };
    auto Exact=[&](const FLayout701& A,const FLayout701& B){
        if(A.Objects.Num()!=B.Objects.Num()||A.Stored!=B.Stored||A.WithParent.Num()!=B.WithParent.Num()||
            A.Tray.Ring.Num()!=B.Tray.Ring.Num()||A.Tray.Height!=B.Tray.Height||A.Tray.Depth!=B.Tray.Depth||A.Tray.Finish!=B.Tray.Finish)return false;
        for(int k:A.WithParent)if(!B.WithParent.Contains(k))return false;
        for(int k=0;k<A.Tray.Ring.Num();k++)if(!A.Tray.Ring[k].Equals(B.Tray.Ring[k],.00001))return false;
        for(int k=0;k<A.Objects.Num();k++){
            const auto& U=A.Objects[k];const auto& V=B.Objects[k];
            if(U.Parent!=V.Parent||!U.P.Equals(V.P,.00001)||FMath::Abs(U.Angle-V.Angle)>.00001)return false;
        }
        for(int k=0;k<2;k++)if(FMath::Abs(A.Pose[k].Distance-B.Pose[k].Distance)>.00001||A.Pose[k].Lift!=B.Pose[k].Lift)return false;
        return true;
    };
    // Optional round trip from the offline browser test, inside the test room only.
    if(!Reload && Frame==1){
        const FString Dir=FPaths::ProjectSavedDir()/TEXT("QA");
        const FString Input=Dir/TEXT("WebInput.json");
        const FString Output=Dir/TEXT("WebReturn.json");
        if(IFileManager::Get().FileExists(*Input)){
            FLayout701 FromWeb,Reopened;
            FString Title,ReturnedTitle;
            const bool Parsed=ReadLayout(Input,FromWeb,Title);
            Check(Parsed,TEXT("read standalone HTML layout"));
            if(Parsed){
                UseLayout(FromWeb);
                Check(Exact(Layout,FromWeb),TEXT("apply browser scene in UE"));
                Check(WriteLayout(Output,Layout,Title,true)&&ReadLayout(Output,Reopened,ReturnedTitle)
                    &&Exact(Reopened,FromWeb)&&Title==ReturnedTitle,TEXT("return browser scene intact"));
                Layout=Original;
                Apply();
            }
        }
    }
    if(Reload){
        if(Frame==56)Action(1500);
        if(Frame==59){
            const auto BeforeImport=Layout;Tap(1503);
            Check(!PreviewFile.IsEmpty()&&PreviewName==TEXT("机械臂实验区")&&Exact(BeforeImport,Layout),TEXT("second UE session previews portable file without changing local room"));
        }
        if(Frame==63){
            Tap(1504);
            Check(Layout.Tray.Ring.Num()==6&&FMath::IsNearlyEqual(Layout.Tray.Bounds().GetSize().X,147.5,.001)&&Layout.Tray.Finish==1&&
                Layout.Pose[0].Distance==237.&&Layout.Pose[0].Lift==-17.&&Layout.Pose[1].Distance==369.&&Layout.Pose[1].Lift==7.&&
                Layout.WithParent.Contains(64)&&IsStored(51)&&IsStored(19)&&Valid(TrayID)&&Parts[64].Actor->IsHidden()&&
                !Parts[64].Actor->GetActorEnableCollision(),TEXT("second UE session restored tray, packed group, two rails and collision"));
        }
        return;
    }
    if(Frame==1){
        Layout=Original;Apply();Action(0);ShowDecor(true);Action(101);Action(122);SetMeasure(0,147.5);Action(109);
        Action(0);Drive(0,237.,-17.);Drive(1,369.,7.);
        Selected=26;ShiftObject(FVector(-27,0,0));
        StoreItem(51,false);StoreItem(19,false);StoreItem(69,false);
        Selected=Hover=-1;Undo.Reset();Redo.Reset();bChanged=false;NoticeTime=0.;
    }
    if(Frame==12||Frame==15)InputKey(FInputKeyEventArgs(GetWorld()->GetGameViewport()->Viewport,FInputDeviceId::CreateFromInternalId(0),EKeys::K,
        Frame==12?IE_Pressed:IE_Released,Frame==12?1.f:0.f,false,FPlatformTime::Cycles64()));
    if(Frame==19)Check(bLibrary&&!bDecor&&!bInventory&&!Favorites.Num(),TEXT("K opens a separate empty multi-slot library"));
    if(Frame==26){Shot(TEXT("LibraryEmpty"));}
    if(Frame==28)Tap(1501);
    if(Frame==31){
        Check(NameField.IsValid()&&NameOverlay.IsValid(),TEXT("opens native Slate naming field"));
        if(NameField){NameField->SetText(FText::FromString(TEXT("     ")));FinishName(true);}
        Check(NameField.IsValid()&&Favorites.Num()==0,TEXT("rejects empty title"));
        FinishName(false);
    }
    if(Frame==34)Tap(1501);
    if(Frame==37){
        if(NameField)NameField->SetText(FText::FromString(TEXT("机械臂实验区")));
        Check(NameField.IsValid()&&NameField->HasKeyboardFocus(),TEXT("text entry receives keyboard focus"));
    }
    if(Frame==39)Shot(TEXT("LibraryName"),true);
    if(Frame==42){
        FinishName(true);Check(!NameField.IsValid()&&Favorites.Num()==1&&Favorites[0].Title==TEXT("机械臂实验区"),TEXT("named Unicode snapshot"));
        TestExchange=FPaths::GetPath(TestExchange)/TEXT("实验布局.json");
        Tap(1502);FLayout701 Other;FString Title;
        Check(ReadLayout(TestExchange,Other,Title)&&Exact(Other,Layout)&&Title==TEXT("实验布局"),TEXT("direct current export and exact re-read with Unicode path"));
        TestExchange=FPaths::GetPath(TestExchange)/TEXT("Lab701-Shared.json");
    }
    if(Frame==45){
        const auto Copy=Layout;Tap(1520);
        Check(!PreviewFile.IsEmpty()&&Exact(Preview,Copy)&&Exact(Layout,Copy),TEXT("favorite preview contains all transforms and rig poses"));
    }
    if(Frame==48){
        Tap(1502);
        FLayout701 Other;FString Title;
        Check(ReadLayout(TestExchange,Other,Title)&&Exact(Other,Layout)&&Title==TEXT("机械臂实验区"),TEXT("export selected favorite for a second session"));
        Tap(1505);Action(14);NoticeTime=0;
    }
    if(Frame==52){
        Tap(1503);Check(!PreviewFile.IsEmpty()&&Preview.Tray.Exists()&&!Layout.Tray.Exists()&&!Layout.Stored.Num(),TEXT("import isolated until explicit apply"));
        NoticeTime=0;
    }
    if(Frame==56){
        Tap(1504);
        Check(!bLibrary&&Exact(Layout,Preview)&&IsStored(64)&&Layout.WithParent.Contains(64),TEXT("apply imported layout as one transaction"));
        Restore(false);Check(Exact(Layout,Original),TEXT("undo import restores previous scene"));
        Restore(true);Check(Exact(Layout,Preview),TEXT("redo import brings back custom layout"));
    }
    if(Frame==58){
        Tap(1500);const auto Previous=Layout;FString Json;
        const FString Bad=FPaths::GetPath(TestExchange)/TEXT("Invalid-Layout.json");
        FFileHelper::LoadFileToString(Json,*TestExchange);
        auto Reject=[&](const FString& Text){
            FFileHelper::SaveStringToFile(Text,*Bad);
            return !ExchangeLayout(true,false,Bad)&&Exact(Previous,Layout)&&PreviewFile.IsEmpty();
        };
        Check(Reject(TEXT("{\"scene\":\"unknown\"}"))&&Reject(Json.Left(Json.Len()/2))&&Reject(Json.Replace(TEXT("701-inventory-1"),TEXT("701-inventory-9"))),TEXT("incompatible and truncated files cannot affect scene"));
        Check(Reject(FString::ChrN(130000,TEXT('[')))&&Reject(FString::ChrN(140000,TEXT(' '))),TEXT("reject deep or oversized files"));
        const auto Count=Favorites.Num();
        SaveFavorite(TEXT("机械臂实验区"),Previous);
        Check(Favorites.Num()==Count+1&&Favorites.Num()>1&&Favorites[0].File!=Favorites[1].File,TEXT("same name never overwrites a favorite"));
        Action(14);SaveFavorite(TEXT("原始工位"),Layout);Action(100);Action(101);Action(121);
        SaveFavorite(TEXT("椭圆沙盘"),Layout);Action(0);StoreItem(55,false);StoreItem(26,false);StoreItem(60,false);
        SaveFavorite(TEXT("开阔通道"),Layout);Action(0);Action(1500);
        Check(Favorites.Num()==5&&bLibrary,TEXT("catalog survives closing and reopening the panel"));
        NoticeTime=0;
    }
    if(Frame==62)Tap(1507);
    if(Frame==65){
        Check(LibraryPage==1,TEXT("library pagination"));Tap(1506);
    }
    if(Frame==69){
        Tap(1503);NoticeTime=0;
    }
    if(Frame==76)Shot(TEXT("LibraryPreview"));
    if(Frame==79){Tap(1501);}
    if(Frame==82){
        if(NameField)NameField->SetText(FText::FromString(TEXT("交流方案")));
        FinishName(true);
        Check(Favorites.Num()==6&&PreviewFile.IsEmpty()&&IsStored(55),TEXT("favorite a shared layout without applying it"));
        NoticeTime=0;
    }
    if(Frame==84)Tap(1520);
    if(Frame==87){
        Check(PreviewName==TEXT("交流方案")&&Preview.WithParent.Contains(64)&&Preview.Tray.Ring.Num()==6,TEXT("imported favorite is self contained"));
        NoticeTime=0;
    }
    if(Frame==92)Shot(TEXT("LayoutLibrary"));
    if(Frame==95){Tap(1504);Action(100);FocusTray();NoticeTime=0;}
    if(Frame==112)Shot(TEXT("DecorBlue"));
    if(Frame==114){Action(0);OpenInventory(true);NoticeTime=0;}
    if(Frame==130)Shot(TEXT("StoreBlue"));
    if(Frame==132){Action(0);Action(1500);NoticeTime=0;}
    if(Frame==142)Shot(TEXT("LayoutCurrent"));
}
