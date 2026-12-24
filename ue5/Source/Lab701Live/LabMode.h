#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/HUD.h"
#include "LabMode.generated.h"

UCLASS()
class ALabMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ALabMode();
};

enum class EItem : uint8 { Absent, Desk, Chair, Tower, Cabinet, Surface, Panel, Rig, Child, Obstacle, Prop, Shelf, Sand };
struct FUnit701 {
    AActor* Actor=nullptr;
    bool bInStorage=false;
    EItem Type=EItem::Absent;
    FString Label;
    FVector Original=FVector::ZeroVector, Extent=FVector::ZeroVector;
};
struct FNode701 {
    FVector P=FVector::ZeroVector;
    double Angle=0;
    int32 Parent=-1;
};
struct FRigPose701 {
    double Distance=0, Lift=0;
};
struct FTray701 {
    TArray<FVector2D> Ring;
    double Height=76., Depth=15.;
    int32 Finish=0;
    bool Exists() const {return Ring.Num()>=3;}
    FBox2D Bounds() const {FBox2D B(ForceInit);for(const auto& P:Ring)B+=P;return B;}
    double Area() const;
    bool Same(const FTray701& T) const {return Ring==T.Ring && Height==T.Height && Depth==T.Depth && Finish==T.Finish;}
};
struct FLayout701 {
    FTray701 Tray;
    // Newest items first. Only entries packed with their support ride back out with it.
    TArray<int32> Stored, WithParent;
    TArray<FNode701> Objects;
    FRigPose701 Pose[2];
};
struct FTrack701 {
    TArray<FVector> Points;
    TArray<double> S;
    double Total=0, Zero=0, Angle=0;
    FVector Origin=FVector::ZeroVector;
    void Init(FVector Car);
    FVector At(double D) const;
    double Yaw(double D) const;
};
struct FVolume701 { int32 Owner; FVector Mid,Half; };
struct FControl701 { FBox2D Rect; int32 Id; };
struct FFavorite701 {
    FString File, Title, Stamp;
};
class SEditableTextBox;
class ACameraActor;
class UProceduralMeshComponent;

UCLASS()
class ALabController : public APlayerController
{
    GENERATED_BODY()
public:
    ALabController();
    virtual void BeginPlay() override;
    virtual void PlayerTick(float Delta) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    friend class ALabHUD;
private:
    UPROPERTY() TObjectPtr<ACameraActor> Eye;
    static constexpr int32 TrayID=145;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> TrayMesh;
    FTray701 RenderedTray;
    bool bDecor=false,bClearance=true,bLargePlan=false,bGridSnap=false,bInvalidPoint=false;
    int32 Vertex=-1;
    FVector2D PlanCenter=FVector2D::ZeroVector,PlanOrigin=FVector2D::ZeroVector;
    double PlanScale=1.;
    FVector2D FixedCenter=FVector2D::ZeroVector,FixedOrigin=FVector2D::ZeroVector;
    double FixedScale=1.;
    void InitDecor();
    void SyncTray();
    void ShowDecor(bool Open);
    void FocusTray();
    bool SetTray(FTray701 Spec,bool Recenter=true);
    bool FitTray(const FLayout701& T,int32 K) const;
    bool AddTray();
    void DecorAction(int32 Id);
    void EditPoint(FVector2D At);
    void FinishPoint();
    void SetMeasure(int32 Axis,double Number);
    void SetDecorDial(int32 Id,FVector2D Screen);
    void NormalizeSelection();
    int32 StoragePage=-1;
    static constexpr int32 ShelfRows=9;
    bool bInventory=false,bStoredTab=true,bResumeInventory=false;
    int32 InventoryPage=0,InventoryFilter=0;
    bool IsStored(int32 K,const FLayout701& State) const;
    bool IsStored(int32 K) const {return IsStored(K,Layout);}
    bool InventoryItem(int32 K,const FLayout701& State) const;
    void SyncStored();
    void OpenInventory(bool Open,bool StoredTab=true);
    int32 InventoryCategory(int32 K) const;
    TArray<int32> InventoryRows() const;
    int32 Pack(int32 K);
    int32 Unpack(int32 K,bool& Relocated);
    bool ReturnPosition(FLayout701& Candidate,int32 Root,bool& Relocated) const;
    void InventoryAction(int32 Id);
    void StoreItem(int32 K,bool Open);
    void RetrieveItem(int32 K);
    void RunInventoryChecks(int32 Frame);
    void RunInventoryReload(int32 Frame);
    int32 StorageCategory(int32 K) const;
    void TakeOut(int32 K);
    void StorageAction(int32 Id);
    int32 Typing=-1;
    FString Entry;
    bool MeasureKeys();
    bool DrawingPoint() const {return Pressed>=200&&Pressed<264;}
    bool MeasureDrag() const {return Pressed>=110&&Pressed<=113;}
    TArray<FUnit701> Parts;
    FLayout701 Layout, Original, Before;
    TArray<FLayout701> Undo, Redo;
    FTrack701 Rail[2];
    TArray<FVolume701> Bodies;
    TArray<FVector> Views;
    TArray<FRotator> Looks;
    TArray<int32> Order;
    TArray<FControl701> Controls;
    FVector EyePos=FVector::ZeroVector;
    FRotator Look=FRotator::ZeroRotator;
    double Lens=85;
    int32 Selected=-1, Hover=-1, Drag=-1, Hot=-1, Pressed=-1, View=0;
    bool bReady=false,bHiddenUI=false,bInfo=false,bTracing=false,bChanged=false,bNudging=false,bTracking=false,bShowRail=true;
    bool bTest=false,bFollow=false,bDemo=false;
    void DemoFrame();
    FVector2D DemoPointer=FVector2D(-200,-200),DemoA=FVector2D::ZeroVector,DemoB=FVector2D::ZeroVector;
    FDelegateHandle CaptureHandle;
    TUniquePtr<FArchive> Raw;
    int32 Captured=0;
    void FollowArm();
    FRotator LampInitial=FRotator::ZeroRotator;
    FVector2D Mouse=FVector2D::ZeroVector,Last=FVector2D::ZeroVector,OriginMouse=FVector2D::ZeroVector;
    FVector Grab=FVector::ZeroVector, OriginGrab=FVector::ZeroVector;
    double GripZ=0, HUDScale=1;
    FString Notice;
    double NoticeTime=0;
    void Unit(int32 K,const TCHAR* Name,EItem T,int32 Parent,FVector P,FVector H);
    void Body(int32 K,FVector P,FVector H);
    void Apply();
    void ApplyRig(int32 R);
    void GotoView(int32 Id);
    void SyncEye();
    void MoveEye(FVector Change);
    bool IsPart(int32 K,int32 Parent,const FLayout701& A) const;
    bool IsRig() const {return (Selected==55||Selected==56)&&Valid(Selected);}
    bool Valid(int32 K) const;
    int32 Identify(AActor* A) const;
    int32 Pick(FVector2D Screen,FVector* Impact=nullptr) const;
    bool Plane(FVector2D Screen,double Height,FVector& Point) const;
    void Press(FVector2D Screen);
    void Held(FVector2D Screen,FVector2D Delta,float Seconds,bool Shift);
    void Release();
    bool Place(int32 K,FVector Point,double Angle,int32 Anchor=-2);
    bool CanPlace(const FLayout701& Trial,int32 K) const;
    bool ShiftObject(FVector V,double Turn=0);
    bool Drive(int32 Rig,double Distance,double Height);
    void BeginEdit();
    void FinishEdit();
    void Restore(bool Forward);
    void Slot(bool Save,bool InventoryQA=false);
    bool WriteLayout(const FString& File,const FLayout701& State,const FString& Title,bool Replace=false) const;
    bool ReadLayout(const FString& File,FLayout701& State,FString& Title) const;
    void UseLayout(FLayout701 State);
    static constexpr int32 FavoriteRows=4;
    bool bLibrary=false;
    int32 LibraryPage=0;
    TArray<FFavorite701> Favorites;
    FString PreviewName,PreviewFile,ExchangeDir;
    FLayout701 Preview;
    TSharedPtr<SWidget> NameOverlay;
    TSharedPtr<SEditableTextBox> NameField;
    bool bNamingPreview=false;
    FString LibraryDir() const;
    void RefreshLibrary();
    void LibraryAction(int32 Id);
    void NameFavorite(bool FromPreview);
    void FinishName(bool Save);
    bool SaveFavorite(const FString& Name,const FLayout701& State);
    bool PreviewLayout(const FString& File);
    bool ExchangeLayout(bool Import,bool FromPreview,const FString& TestFile=FString());
    void RunLibraryChecks(int32 Frame,bool Reload);
    FString TestFolder;
    FString TestExchange;
    bool bQuickLibrary=false;
    void Message(const FString& M);
    void TraceMode(bool On);
    void Action(int32 Id);
    void SetDial(int32 Id,FVector2D Screen);
    int32 HitControl(FVector2D Screen) const;
    void RunTest(float Delta);
    double Elapsed=0;
    int32 Step=0,TestFailures=0;
};

UCLASS()
class ALabHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};
