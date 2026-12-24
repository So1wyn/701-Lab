// The inventory is part of each layout snapshot. A stored object retains its mesh,
// transform, parent and any specialised pose, but cannot render, block or be picked.
bool ALabController::InventoryItem(int32 K,const FLayout701& State) const{
    return Parts.IsValidIndex(K)&&Parts[K].Actor&&Order.Contains(K)&&(K!=TrayID||State.Tray.Exists());
}
bool ALabController::IsStored(int32 K,const FLayout701& State) const{
    if(State.Stored.IsEmpty())return false;
    if(K>=121&&K<=125)K=55;
    if(K>=131&&K<=134)K=56;
    if(Parts.IsValidIndex(K)&&Parts[K].Type==EItem::Child)K=State.Objects[K].Parent;
    return State.Stored.Contains(K);
}
void ALabController::SyncStored(){
    for(int i=0;i<Parts.Num();++i){
        auto& Part=Parts[i];auto* A=Part.Actor;
        if(!A)continue;
        const bool Stored=IsStored(i);
        if(Part.bInStorage==Stored&&i!=TrayID)continue;
        Part.bInStorage=Stored;
        const bool Hidden=Stored||(i==TrayID&&!Layout.Tray.Exists());
        if(A->IsHidden()!=Hidden)A->SetActorHiddenInGame(Hidden);
        if(A->GetActorEnableCollision()==Hidden)A->SetActorEnableCollision(!Hidden);
        // The workbench lamp is a light actor, not just a mesh.
        if(i==140)if(auto* Light=A->FindComponentByClass<ULightComponent>())Light->SetVisibility(!Hidden);
    }
    if(Selected>=0&&!Valid(Selected)){Selected=-1;bFollow=false;}
    if(Hover>=0&&!Valid(Hover))Hover=-1;
}
void ALabController::OpenInventory(bool Open,bool StoredTab){
    if(Open){
        ShowDecor(false);bHiddenUI=false;
        bStoredTab=StoredTab;InventoryPage=0;InventoryFilter=0;
        bResumeInventory=false;
    }else if(bInventory)bResumeInventory=true;
    bInventory=Open;
}
int32 ALabController::InventoryCategory(int32 K) const{
    const EItem T=Parts[K].Type;
    if(T==EItem::Desk||T==EItem::Chair)return 1;
    if(T==EItem::Tower||T==EItem::Surface||T==EItem::Panel||K==87)return 2;
    if(T==EItem::Rig||K==TrayID)return 5;
    if(T==EItem::Cabinet||StorageCategory(K)==2||K==86)return 3;
    return 4;
}
TArray<int32> ALabController::InventoryRows() const{
    TArray<int32> Rows;
    for(int K:(bStoredTab?Layout.Stored:Order)){
        if(!InventoryItem(K,Layout)||IsStored(K)!=bStoredTab)continue;
        if(InventoryFilter&&InventoryCategory(K)!=InventoryFilter)continue;
        Rows.Add(K);
    }
    return Rows;
}
int32 ALabController::Pack(int32 K){
    if(!InventoryItem(K,Layout)||IsStored(K))return 0;
    int Count=1;
    for(int i:Order)if(i!=K&&IsPart(i,K,Layout)&&!IsStored(i)){
        Layout.Stored.Insert(i,0);Layout.WithParent.Add(i);++Count;
    }
    Layout.Stored.Insert(K,0);
    return Count;
}
bool ALabController::ReturnPosition(FLayout701& Candidate,int32 Root,bool& Relocated) const{
    if(Parts[Root].Type==EItem::Rig||CanPlace(Candidate,Root))return true;
    const auto& BaseNode=Layout.Objects[Root];
    const FVector Start=BaseNode.P;
    TArray<int32> Group;
    for(int i=0;i<Layout.Objects.Num();i++)if(IsPart(i,Root,Layout))Group.Add(i);
    auto Try=[&](FVector P,int Parent){
        for(int i:Group)Candidate.Objects[i].P=Layout.Objects[i].P+P-Start;
        Candidate.Objects[Root].Parent=Parent;
        if(!CanPlace(Candidate,Root))return false;
        Relocated=true;return true;
    };
    const auto Kind=Parts[Root].Type;
    if(Kind==EItem::Panel)return false;
    // Keep equipment on an appropriate surface. Try its current support first.
    if(BaseNode.Parent>=0&&(Kind==EItem::Surface||Kind==EItem::Shelf)){
        const bool Shelf=Kind==EItem::Shelf;
        for(int pass=0;pass<2;pass++)for(int k:Order){
            if((k==BaseNode.Parent)!=(pass==0)||IsStored(k,Candidate))continue;
            if(Shelf?(k<47||k>54):(Parts[k].Type!=EItem::Desk||(Root==28&&k!=27)))continue;
            const FNode701& Support=Candidate.Objects[k];
            const auto& Half=Parts[k].Extent;
            const auto& Obj=Parts[Root].Extent;
            const double Edge=Shelf?FMath::Min(Obj.X,Obj.Y)*.76:(Root==101?14.:Root==105?12.:Root==109?4.:8.9);
            const double MX=FMath::Max(0.,Half.X-Edge),MY=FMath::Max(0.,Half.Y-Edge);
            FVector Offset=pass?FVector::ZeroVector:Turn(Start-Support.P,-Support.Angle);
            const int Home=Original.Objects[Root].Parent;
            const double Z=Half.Z+Original.Objects[Root].P.Z-Original.Objects[Home].P.Z-Parts[Home].Extent.Z;
            for(int r=0;r<=24;++r)for(int x=-r;x<=r;x++)for(int y=-r;y<=r;y++){
                if(FMath::Max(FMath::Abs(x),FMath::Abs(y))!=r)continue;
                const FVector Local(Offset.X+x*5.,Offset.Y+y*5.,Z);
                if(FMath::Abs(Local.X)>MX||FMath::Abs(Local.Y)>MY)continue;
                if(Try(Support.P+Turn(Local,Support.Angle),k))return true;
            }
        }
        if(!Shelf)return false;
    }
    // Search around the last pose, expanding across the room. No uncommitted actor
    // is shown or moved during the search. Positions of attached parts stay relative.
    FVector P=Start;
    if(Kind==EItem::Shelf)P.Z=2.18+Parts[Root].Extent.Z;
    for(int r=0;r<=70;r++){
        for(int i=-r;i<=r;i++)for(int side:{-1,1}){
            const double U=12.*i,W=12.*r*side;
            if(Try(P+FVector(U,W,0.),-1))return true;
            if(FMath::Abs(i)<r&&Try(P+FVector(W,U,0.),-1))return true;
        }
    }
    return false;
}
int32 ALabController::Unpack(int32 K,bool& Relocated){
    Relocated=false;
    if(!InventoryItem(K,Layout)||!IsStored(K))return 0;
    FLayout701 Trial=Layout;
    // A requested component brings back only the supports it needs, not its siblings.
    int Root=K;
    for(int i=0;i<5;i++){
        int Parent=Trial.Objects[Root].Parent;
        if(Parent<0||!IsStored(Parent,Trial))break;
        Root=Parent;
    }
    for(int j=K;j>=0&&IsStored(j,Trial);j=Trial.Objects[j].Parent)Trial.Stored.Remove(j);
    for(int j:Layout.WithParent){
        int p=j;
        while(p>=0&&p!=K&&Layout.WithParent.Contains(p))p=Layout.Objects[p].Parent;
        if(p==K)Trial.Stored.Remove(j);
    }
    Trial.WithParent.RemoveAll([&](int i){return !Trial.Stored.Contains(i)||!Trial.Stored.Contains(Trial.Objects[i].Parent);});
    if(!ReturnPosition(Trial,Root,Relocated))return 0;
    const int Number=Layout.Stored.Num()-Trial.Stored.Num();
    Layout=MoveTemp(Trial);
    return Number;
}
void ALabController::StoreItem(int32 K,bool Open){
    if(!InventoryItem(K,Layout)||IsStored(K)){
        Message(TEXT("先选中物件，或按 I 从场景列表收起"));return;
    }
    if(bNudging){FinishEdit();bNudging=false;}
    BeginEdit();const int Count=Pack(K);
    if(!Count)return;
    TraceMode(false);bChanged=true;Apply();FinishEdit();
    if(Open)OpenInventory(true);
    Message(Count==1?Parts[K].Label+TEXT("  已收起"):FString::Printf(TEXT("已收起 %s 和 %d 件附属物品"),*Parts[K].Label,Count-1));
}
void ALabController::RetrieveItem(int32 K){
    if(!IsStored(K))return;
    if(bNudging){FinishEdit();bNudging=false;}
    BeginEdit();bool Moved=false;
    const int n=Unpack(K,Moved);
    if(!n){Message(TEXT("没有合适的空位，物件仍在收纳中"));return;}
    TraceMode(false);bChanged=true;Selected=K;bFollow=false;Apply();FinishEdit();
    if(Moved)Message(TEXT("原位置被占用，已放到附近的空位"));
    else if(n>1)Message(FString::Printf(TEXT("已取回 %s 等 %d 件物品"),*Parts[K].Label,n));
    else Message(Parts[K].Label+TEXT("  已取回"));
}
void ALabController::InventoryAction(int32 Id){
    if(Id==700){
        if(bInventory)OpenInventory(false);
        else if(bResumeInventory){
            // Reuse the previous list and filter. The HUD clamps a now-empty final page.
            ShowDecor(false);bInventory=true;bResumeInventory=false;
        }else OpenInventory(true,!Layout.Stored.IsEmpty());
        return;
    }
    if(Id==701){
        const bool EditingTray=bDecor&&Selected==TrayID;
        StoreItem(Selected,false);
        if(EditingTray&&IsStored(TrayID))ShowDecor(false);
        return;
    }
    if(Id==702||Id==703){bStoredTab=Id==702;InventoryPage=InventoryFilter=0;return;}
    if(Id==704||Id==705){InventoryPage+=Id==704?-1:1;return;}
    if(Id>=710&&Id<=715){InventoryFilter=Id-710;InventoryPage=0;return;}
    if(Id==716){RetrieveItem(TrayID);if(Valid(TrayID)){ShowDecor(true);FocusTray();}return;}
    if(Id>=800&&Id<950){StoreItem(Id-800,false);return;}
    if(Id>=1000&&Id<1150){RetrieveItem(Id-1000);return;}
    if(Id>=1200&&Id<1350){
        const int K=Id-1200;
        if(Valid(K)){Selected=K;bFollow=false;}
        return;
    }
    if(Id!=706&&Id!=707)return;
    const auto Items=InventoryRows();if(Items.IsEmpty())return;
    const bool Returning=Id==706;
    if(Returning!=bStoredTab)return;
    if(bNudging){FinishEdit();bNudging=false;}
    int Count=0,Relocations=0;
    BeginEdit();
    // Process supports first so an independently packed device remains independent.
    for(int depth=0;depth<=4;depth++)for(int k:Items){
        int level=0;
        for(int j=Layout.Objects[k].Parent;j>=0&&level<5;j=Layout.Objects[j].Parent)++level;
        if(level!=depth)continue;
        bool Moved=false;
        Count+=Returning?Unpack(k,Moved):Pack(k);
        if(Moved)Relocations++;
    }
    if(!Count){Message(TEXT("空间不足，请先腾出位置"));return;}
    TraceMode(false);bChanged=true;Apply();FinishEdit();
    int Left=0;
    for(int k:Items)if(Returning&&IsStored(k))Left++;
    if(Left)Message(FString::Printf(TEXT("取回 %d 件，还有 %d 件需要空位"),Count,Left));
    else if(Relocations)Message(FString::Printf(TEXT("取回 %d 件，%d 组改放在附近"),Count,Relocations));
    else Message(FString::Printf(TEXT("已%s %d 件   ·   Ctrl + Z 撤销"),Returning?TEXT("取回"):TEXT("收起"),Count));
    bStoredTab=!Returning||Left>0;InventoryPage=InventoryFilter=0;
}
