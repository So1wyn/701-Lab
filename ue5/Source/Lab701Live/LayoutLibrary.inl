// Layouts are data only. F5, local favorites and shared files use the same reader.
namespace LabFiles {
constexpr const TCHAR* Version=TEXT("701-inventory-1");
FString CleanTitle(const FString& In){
    FString Out;
    for(TCHAR C:In){
        if(C<32||C==127||(C>=0x202a&&C<=0x202e)||(C>=0x2066&&C<=0x2069)||(C>=0xd800&&C<=0xdfff))continue;
        if(C==TEXT('/')||C==TEXT('\\')||C==TEXT('|')||C==TEXT('<')||C==TEXT('>')||C==TEXT('"')||C==TEXT('*')||C==TEXT('?')||C==TEXT(':'))continue;
        Out.AppendChar(C);
        if(Out.Len()>=24)break;
    }
    return Out.TrimStartAndEnd();
}
bool Shallow(const FString& Raw){
    // One object and flat numeric arrays. Reject unexpected nesting before parsing.
    int Depth=0;bool Quoted=false,Escaped=false;
    for(TCHAR C:Raw){
        if(Escaped){Escaped=false;continue;}
        if(Quoted&&C==TEXT('\\')){Escaped=true;continue;}
        if(C==TEXT('"')){Quoted=!Quoted;continue;}
        if(Quoted)continue;
        if((C==TEXT('[')||C==TEXT('{'))&&++Depth>2)return false;
        if((C==TEXT(']')||C==TEXT('}'))&&--Depth<0)return false;
    }
    return !Quoted&&Depth==0;
}
}
bool ALabController::WriteLayout(const FString& File,const FLayout701& State,const FString& Title,bool Replace) const{
    auto J=MakeShared<FJsonObject>();
    J->SetStringField(TEXT("scene"),LabFiles::Version);
    if(!Title.IsEmpty())J->SetStringField(TEXT("title"),Title);
    TArray<TSharedPtr<FJsonValue>> Data;
    auto Num=[&](double N){Data.Add(MakeShared<FJsonValueNumber>(N));};
    for(const auto& N:State.Objects){Num(N.P.X);Num(N.P.Y);Num(N.P.Z);Num(N.Angle);Num(N.Parent);}
    for(const auto& P:State.Pose){Num(P.Distance);Num(P.Lift);}
    J->SetArrayField(TEXT("units"),Data);
    Data.Reset();
    if(State.Tray.Exists()){
        const auto& T=State.Tray;
        Num(T.Height);Num(T.Depth);Num(T.Finish);
        for(auto V:T.Ring){Num(V.X);Num(V.Y);}
    }
    J->SetArrayField(TEXT("sand"),Data);
    Data.Reset();
    // Negative IDs are attachments stored together with their support.
    for(int i:State.Stored)Num(State.WithParent.Contains(i)?-i:i);
    J->SetArrayField(TEXT("inventory"),Data);
    FString Str;auto Writer=TJsonWriterFactory<>::Create(&Str);FJsonSerializer::Serialize(J,Writer);
    // Stage next to the destination so an interrupted write cannot truncate a good layout.
    const FString Temp=File+TEXT(".")+FGuid::NewGuid().ToString(EGuidFormats::Digits)+TEXT(".tmp");
    auto& IO=IFileManager::Get();
    if(!FFileHelper::SaveStringToFile(Str,*Temp,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM, &IO, FILEWRITE_NoReplaceExisting))return false;
    if(IO.Move(*File,*Temp,Replace,false,false,true))return true;
    IO.Delete(*Temp);return false;
}
bool ALabController::ReadLayout(const FString& File,FLayout701& State,FString& Title) const{
    const int64 Bytes=IFileManager::Get().FileSize(*File);
    if(Bytes<10||Bytes>128*1024)return false;
    FString Str,Scene;TSharedPtr<FJsonObject> Read;
    if(!FFileHelper::LoadFileToString(Str,*File)||!LabFiles::Shallow(Str)||
       !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Str),Read)||!Read||
       !Read->TryGetStringField(TEXT("scene"),Scene))return false;
    const bool Legacy=Scene==TEXT("701-v14.2");
    FLayout701 Next=Original;
    auto Decode=[&]() -> bool {
        const TArray<TSharedPtr<FJsonValue>>* Data=nullptr;
        auto Array=[&](const TCHAR* Key){
            if(!Read->TryGetArrayField(Key,Data))return false;
            for(auto X:*Data){double A;if(!X.IsValid()||X->Type!=EJson::Number||!X->TryGetNumber(A)||!FMath::IsFinite(A)||FMath::Abs(A)>3000.)return false;}
            return true;
        };
        if((Scene!=LabFiles::Version&&Scene!=TEXT("701-decor-1")&&!Legacy)||!Array(TEXT("units"))||Data->Num()!=Next.Objects.Num()*5+4)return false;
        int32 n=0;
        auto Num=[&](){return (*Data)[n++]->AsNumber();};
        for(int32 I=0;I<Next.Objects.Num();I++){
            auto& A=Next.Objects[I];
            if(Legacy&&(Parts[I].Type==EItem::Prop||Parts[I].Type==EItem::Shelf||I==85||I==89||I==TrayID)){n+=5;continue;}
            A.P.X=Num();A.P.Y=Num();A.P.Z=Num();A.Angle=Num();
            double Parent=Num();A.Parent=int32(Parent);
            if(Parent!=A.Parent)return false;
            if(Order.Contains(I)&&(A.P.X< -550.||A.P.X>625.||A.P.Y<120.||A.P.Y>890.||A.P.Z< -5.||A.P.Z>400.))return false;
            if(I==28&&A.Parent!=27)return false;
            if(A.Parent!=Original.Objects[I].Parent&&
                !(Parts[I].Type==EItem::Surface&&Parts.IsValidIndex(A.Parent)&&Parts[A.Parent].Type==EItem::Desk)&&
                !(Parts[I].Type==EItem::Shelf&&(A.Parent==-1||(A.Parent>=47&&A.Parent<=54))))return false;
        }
        for(int32 I=0;I<2;I++){Next.Pose[I].Distance=Wrap(Num(),Rail[I].Total);Next.Pose[I].Lift=FMath::Clamp(Num(),I?-40.:-44.,I?21.:34.);}
        if(Legacy)return true;
        if(Scene==LabFiles::Version){
            if(!Array(TEXT("inventory"))||Data->Num()>Order.Num())return false;
            for(const auto& V:*Data){
                double RawId=V->AsNumber();
                const int Id=FMath::Abs(int32(RawId));
                if(FMath::Abs(RawId)!=Id||!Order.Contains(Id)||Next.Stored.Contains(Id)||!Parts[Id].Actor)return false;
                Next.Stored.Add(Id);
                if(RawId<0)Next.WithParent.Add(Id);
            }
            for(int k:Order){
                const bool ParentStored=Next.Stored.Contains(Next.Objects[k].Parent);
                if((Next.WithParent.Contains(k)&&!ParentStored)||(ParentStored&&!Next.Stored.Contains(k)))return false;
            }
        }
        if(!Array(TEXT("sand")))return false;
        if(!Data->Num())return !Next.Stored.Contains(TrayID);
        if(Data->Num()<9||Data->Num()>LabTray::MaxPoints*2+3||Data->Num()%2==0)return false;
        n=0;
        auto& T=Next.Tray;T.Height=Num();T.Depth=Num();double Finish=Num();T.Finish=int32(Finish);if(Finish!=T.Finish)return false;
        while(n<Data->Num()){double X=Num();double Y=Num();T.Ring.Add(FVector2D(X,Y));}
        if(!LabTray::Usable(T))return false;
        auto& N=Next.Objects[TrayID];N.P.Z=Original.Objects[TrayID].P.Z;
        for(auto V:T.Ring){
            auto P=V.GetRotated(N.Angle)+FVector2D(N.P);
            if(P.X< -360.001||P.X>422.001||P.Y<238.999||P.Y>738.001)return false;
        }
        return true;
    };
    if(!Decode())return false;
    FString Value;
    Read->TryGetStringField(TEXT("title"),Value);
    Title=LabFiles::CleanTitle(Value);
    if(Title.IsEmpty())Title=LabFiles::CleanTitle(FPaths::GetBaseFilename(File));
    if(Title.IsEmpty())Title=TEXT("外部布局");
    State=MoveTemp(Next);
    return true;
}
void ALabController::UseLayout(FLayout701 State){
    if(bNudging){FinishEdit();bNudging=false;}
    BeginEdit();TraceMode(false);bFollow=false;Layout=MoveTemp(State);Apply();bChanged=true;FinishEdit();
    if(bDecor&&Valid(TrayID))Selected=TrayID;
}
void ALabController::Slot(bool Save,bool InventoryQA){
    const FString Name=FPaths::ProjectSavedDir()/(bTest?(InventoryQA?TEXT("QA/InventoryCheck.json"):TEXT("QA/LayoutCheck.json")):TEXT("Lab701-Layout.json"));
    if(Save){
        Message(WriteLayout(Name,Layout,FString(),true)?TEXT("已快速保存   ·   F9 恢复"):TEXT("写入布局失败"));return;
    }
    FLayout701 Next;FString Title;
    if(!ReadLayout(Name,Next,Title)){
        Message(FPaths::FileExists(Name)?TEXT("布局格式或轮廓无效，已保留当前场景"):TEXT("没有快速存档   ·   F5 保存"));return;
    }
    UseLayout(MoveTemp(Next));Message(TEXT("已恢复快速存档   ·   Ctrl + Z 撤销"));
}
FString ALabController::LibraryDir() const{
    return FPaths::ConvertRelativePathToFull(bTest?TestFolder:FPaths::ProjectSavedDir()/TEXT("Layouts"));
}
void ALabController::RefreshLibrary(){
    Favorites.Reset();
    const auto Dir=LibraryDir();TArray<FString> Names;
    auto& IO=IFileManager::Get();
    IO.FindFiles(Names,*(Dir/TEXT("*.json")),true,false);
    Names.Sort([](const FString& A,const FString& B){return A>B;});
    for(const auto& Item:Names){
        const FString Path=Dir/Item,Base=FPaths::GetBaseFilename(Item);
        int32 Sep=Base.Find(TEXT("__"));
        const auto Name=LabFiles::CleanTitle(Sep<0?Base:Base.Mid(Sep+2));
        FString Date=IO.GetTimeStamp(*Path).ToString(TEXT("%m-%d %H:%M"));
        if(Sep==28&&Base[8]=='-'&&Base[15]=='-')
            Date=Base.Mid(4,2)+TEXT("/") + Base.Mid(6,2)+TEXT("  ")+Base.Mid(9,2)+TEXT(":")+Base.Mid(11,2);
        Favorites.Add({Path,Name,Date});
    }
    LibraryPage=FMath::Clamp(LibraryPage,0,FMath::Max(0,(Favorites.Num()-1)/FavoriteRows));
}
bool ALabController::SaveFavorite(const FString& Name,const FLayout701& State){
    const FString Clean=LabFiles::CleanTitle(Name);
    if(Clean.IsEmpty()){Message(TEXT("请输入有效的布局名称"));return false;}
    const auto Now=FDateTime::Now();
    const auto File=LibraryDir()/(Now.ToString(TEXT("%Y%m%d-%H%M%S-"))+FString::Printf(TEXT("%03d-"),Now.GetMillisecond())+
        FGuid::NewGuid().ToString(EGuidFormats::Digits).Left(8)+TEXT("__")+Clean+TEXT(".json"));
    if(!IFileManager::Get().MakeDirectory(*LibraryDir(),true)||!WriteLayout(File,State,Clean)){
        Message(TEXT("未能保存收藏，请检查目录权限"));return false;
    }
    RefreshLibrary();LibraryPage=0;
    PreviewFile.Reset();PreviewName.Reset();
    Message(TEXT("已加入收藏   ·   选择方案可预览或导出"));return true;
}
bool ALabController::PreviewLayout(const FString& File){
    FLayout701 Next;FString Name;
    if(!ReadLayout(File,Next,Name)){
        PreviewFile.Reset();PreviewName.Reset();
        Message(TEXT("布局无效或版本不符，当前场景未更改"));return false;
    }
    Preview=MoveTemp(Next);PreviewName=Name;PreviewFile=File;
    return true;
}
bool ALabController::ExchangeLayout(bool Import,bool FromPreview,const FString& TestFile){
    if(FromPreview&&PreviewFile.IsEmpty())return false;
    const auto Title=FromPreview?PreviewName:FDateTime::Now().ToString(TEXT("布局 %m-%d %H.%M.%S"));
    FString File;
    if(bTest)File=TestFile.IsEmpty()?TestExchange:TestFile;
    else{
        auto* Desktop=FDesktopPlatformModule::Get();
        if(!Desktop||!FSlateApplication::IsInitialized()){Message(TEXT("无法打开文件选择窗口"));return false;}
        const void* Handle=FSlateApplication::Get().FindBestParentWindowHandleForDialogs(nullptr);
        TArray<FString> Paths;
        if(ExchangeDir.IsEmpty())ExchangeDir=FPaths::ConvertRelativePathToFull(FPaths::ProjectDir());
        const FString Types=TEXT("701 实验室布局 (*.json)|*.json");
        const bool Picked=Import?
            Desktop->OpenFileDialog(Handle,TEXT("导入布局并预览"),ExchangeDir,FString(),Types,EFileDialogFlags::None,Paths):
            Desktop->SaveFileDialog(Handle,TEXT("导出布局给其他人"),ExchangeDir,TEXT("Lab701-")+Title+TEXT(".json"),Types,EFileDialogFlags::None,Paths);
        FlushPressedKeys();
        if(!Picked||!Paths.Num())return false;
        File=FPaths::ConvertRelativePathToFull(Paths[0]);
        ExchangeDir=FPaths::GetPath(File);
    }
    if(File.IsEmpty())return false;
    if(!FPaths::GetExtension(File).Equals(TEXT("json"),ESearchCase::IgnoreCase)){
        Message(TEXT("请选择 .json 布局文件"));return false;
    }
    if(Import){
        if(!PreviewLayout(File))return false;
        Message(TEXT("预览已就绪   ·   点击应用后切换场景"));return true;
    }
    if(FPaths::IsUnderDirectory(File,LibraryDir())||FPaths::IsSamePath(File,FPaths::ProjectSavedDir()/TEXT("Lab701-Layout.json"))){
        Message(TEXT("请导出到收藏和快速存档之外的位置"));return false;
    }
    // Native Save As performs overwrite confirmation. Keep user-selected names for direct exports.
    FString ShareName=FPaths::GetBaseFilename(File);ShareName.RemoveFromStart(TEXT("Lab701-"));
    const bool OK=WriteLayout(File,FromPreview?Preview:Layout,FromPreview?Title:LabFiles::CleanTitle(ShareName),true);
    Message(OK?TEXT("已导出   ·   可以分享这份 JSON 文件"):TEXT("导出失败，请检查文件和目录权限"));
    return OK;
}
void ALabController::LibraryAction(int32 Id){
    if(Id==1500){
        const bool Open=!bLibrary;ShowDecor(false);bLibrary=Open;
        if(Open){LibraryPage=0;RefreshLibrary();NoticeTime=0;}
        return;
    }
    if(!bLibrary)return;
    if(Id>=1520&&Id<1520+FavoriteRows){
        const int i=LibraryPage*FavoriteRows+Id-1520;
        if(Favorites.IsValidIndex(i)){
            NoticeTime=0;
            if(Favorites[i].File==PreviewFile){PreviewFile.Reset();PreviewName.Reset();}
            else PreviewLayout(Favorites[i].File);
        }
        return;
    }
    const bool Viewing=!PreviewFile.IsEmpty();
    switch(Id){
    case 1501:NameFavorite(Viewing);break;
    case 1502:ExchangeLayout(false,Viewing);break;
    case 1503:ExchangeLayout(true,false);break;
    case 1504:if(Viewing){
        UseLayout(Preview);Selected=Hover=-1;ShowDecor(false);
        Message(TEXT("已应用布局   ·   Ctrl + Z 可恢复原场景"));
    }break;
    case 1505:PreviewFile.Reset();PreviewName.Reset();NoticeTime=0;break;
    case 1506:if(LibraryPage>0)--LibraryPage;break;
    case 1507:if((LibraryPage+1)*FavoriteRows<Favorites.Num())++LibraryPage;break;
    case 1508:RefreshLibrary();Message(TEXT("已刷新收藏列表"));break;
    case 1509:if(!bTest&&IFileManager::Get().MakeDirectory(*LibraryDir(),true))FPlatformProcess::ExploreFolder(*LibraryDir());break;
    }
}
// A real Slate text field keeps native IME, selection and paste support.
void ALabController::NameFavorite(bool FromPreview){
    auto* Viewport=GetWorld()->GetGameViewport();
    if(!Viewport||NameOverlay.IsValid()||!FSlateApplication::IsInitialized())return;
    bNamingPreview=FromPreview;
    const FString Default=FromPreview?PreviewName:FDateTime::Now().ToString(TEXT("方案 %m-%d %H.%M"));
    const auto* Brush=FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"));
    const FLinearColor Blue(.035f,.14f,.86f,1.f),Night(.009f,.013f,.031f,1.f);
    const auto MainFont=FCoreStyle::GetDefaultFontStyle(TEXT("Regular"),15);
    TWeakObjectPtr<ALabController> WeakPC(this);
    auto Button=[WeakPC,MainFont,Brush](bool OK,FLinearColor Color){
        return SNew(SBorder).BorderImage(Brush).BorderBackgroundColor(Color).Padding(0)
        [SNew(SButton).ButtonStyle(FCoreStyle::Get(),TEXT("NoBorder")).ContentPadding(FMargin(23,9))
            .OnClicked_Lambda([WeakPC,OK](){if(WeakPC.IsValid())WeakPC->FinishName(OK);return FReply::Handled();})
            [SNew(STextBlock).Text(FText::FromString(OK?TEXT("保存收藏"):TEXT("取消"))).Font(MainFont).ColorAndOpacity(FLinearColor::White)]];
    };
    NameOverlay=SNew(SBorder).BorderImage(Brush).BorderBackgroundColor(FLinearColor(0,0,.005f,.62f)).HAlign(HAlign_Center).VAlign(VAlign_Center)
    [SNew(SBox).WidthOverride(476)
        [SNew(SBorder).BorderImage(Brush).BorderBackgroundColor(Night).Padding(0)
            [SNew(SVerticalBox)
                +SVerticalBox::Slot().AutoHeight()[SNew(SBox).HeightOverride(3)[SNew(SBorder).BorderImage(Brush).BorderBackgroundColor(Blue)]]
                +SVerticalBox::Slot().AutoHeight().Padding(26,22,26,12)
                [SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),19)).ColorAndOpacity(FLinearColor::White)
                    .Text(FText::FromString(FromPreview?TEXT("收藏预览方案"):TEXT("收藏当前布局")))]
                +SVerticalBox::Slot().AutoHeight().Padding(26,5)
                [SAssignNew(NameField,SEditableTextBox).Font(MainFont).SelectAllTextWhenFocused(true)
                    .Text(FText::FromString(Default)).Padding(FMargin(9,9))
                    .ForegroundColor(FLinearColor::White).FocusedForegroundColor(FLinearColor::White)
                    .BackgroundColor(FLinearColor(.08f,.12f,.23f,1.f))
                    .OnKeyDownHandler_Lambda([WeakPC](const FGeometry&,const FKeyEvent& Event){
                        if(Event.GetKey()!=EKeys::Escape)return FReply::Unhandled();
                        if(WeakPC.IsValid())WeakPC->FinishName(false);return FReply::Handled();})
                    .OnTextCommitted_Lambda([WeakPC](const FText&,ETextCommit::Type How){
                        if(How==ETextCommit::OnEnter&&WeakPC.IsValid())WeakPC->FinishName(true);})]
                +SVerticalBox::Slot().AutoHeight().Padding(26,5,26,15)
                [SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle(TEXT("Regular"),13)).ColorAndOpacity(FLinearColor(.52f,.63f,.89f))
                    .Text(FText::FromString(TEXT("名称最多 24 个字符，同名方案会分别保留。")))]
                +SVerticalBox::Slot().AutoHeight().Padding(26,4,26,22).HAlign(HAlign_Right)
                [SNew(SHorizontalBox)
                    +SHorizontalBox::Slot().AutoWidth().Padding(0,0,10,0)[Button(false,FLinearColor(.039f,.053f,.108f))]
                    +SHorizontalBox::Slot().AutoWidth()[Button(true,Blue)]]
            ]
        ]
    ];
    Viewport->AddViewportWidgetContent(NameOverlay.ToSharedRef(),100);
    FSlateApplication::Get().SetKeyboardFocus(NameField,EFocusCause::SetDirectly);
    Pressed=-1;
}
void ALabController::FinishName(bool Save){
    if(!NameOverlay.IsValid())return;
    if(Save){
        FString Name=NameField->GetText().ToString().TrimStartAndEnd();
        if(Name.IsEmpty()||Name!=LabFiles::CleanTitle(Name)){
            NameField->SetError(FString(TEXT("请使用 1 至 24 个字，避开文件名特殊字符")));
            FSlateApplication::Get().SetKeyboardFocus(NameField);return;
        }
        if(!SaveFavorite(Name,bNamingPreview?Preview:Layout)){
            NameField->SetError(FString(TEXT("写入失败，请检查目录权限")));return;
        }
    }
    if(auto* Viewport=GetWorld()->GetGameViewport())Viewport->RemoveViewportWidgetContent(NameOverlay.ToSharedRef());
    NameOverlay.Reset();NameField.Reset();FlushPressedKeys();
    if(FSlateApplication::IsInitialized())FSlateApplication::Get().SetAllUserFocusToGameViewport();
}
