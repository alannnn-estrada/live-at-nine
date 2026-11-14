#include "World/LanCitySprawl.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

namespace
{
	constexpr float GroundTopZ = -4.0f;
	constexpr float RoadTopZ = 2.0f;
	constexpr float MeshHalfHeight = 95.0f;
	constexpr float RoadHeight = 6.0f;
	constexpr int32 FirstBoxRing = 2; // ring 1 keeps the detailed Meshy kit; from ring 2 on, facade boxes (detailed meshes turn into black blobs there)
	constexpr float GroundHeight = 8.0f;
	constexpr float BoardClearHalfX = LanCitySprawl::BoardHalfExtentX;
	constexpr float BoardClearHalfY = LanCitySprawl::BoardHalfExtentY;

	uint32 HashGrid(const int32 Seed, const FIntPoint& Grid)
	{
		uint32 Hash = static_cast<uint32>(Seed) ^ 0x9E3779B9u;
		Hash ^= static_cast<uint32>(Grid.X) * 0x85EBCA6Bu;
		Hash = (Hash << 13u) | (Hash >> 19u);
		Hash ^= static_cast<uint32>(Grid.Y) * 0xC2B2AE35u;
		Hash *= 0x27D4EB2Du;
		return Hash ^ (Hash >> 16u);
	}

	float UnitFromHash(const int32 Seed, const FIntPoint& Grid, const int32 Salt)
	{
		const uint32 Hash = HashGrid(Seed + Salt * 7919, Grid);
		return static_cast<float>(Hash % 1000u) / 999.0f;
	}

	bool IsWithinBoardClearance(const FVector2D& Center, const FVector2D& HalfExtent)
	{
		return LanCitySprawl::IsBoardOverlap(Center, HalfExtent);
	}
}

namespace LanCitySprawl
{
	// Tall meshes scaled up can overhang their block by ~170 uu: keep that much extra clear of the board.
	static constexpr float BuildingOverhang = 0.0f; // the grid is aligned so the first block row sits flush with the board edge

	TArray<FIntPoint> BuildBlockGrid(const float ExtentUU, const float BlockSize, const float StreetWidth)
	{
		TArray<FIntPoint> Grid;
		const float CellSize = FMath::Max(BlockSize + StreetWidth, 1.0f);
		const int32 Radius = FMath::CeilToInt(FMath::Max(ExtentUU, 0.0f) / CellSize);
		const FVector2D BlockHalfExtent(FMath::Max(BlockSize, 0.0f) * 0.5f);
		for (int32 Y = -Radius; Y <= Radius; ++Y)
		{
			for (int32 X = -Radius; X <= Radius; ++X)
			{
				const FIntPoint Cell(X, Y);
				const FVector2D Center = BlockCenter(Cell, BlockSize, StreetWidth);
				if (FMath::Abs(Center.X) <= ExtentUU + BlockHalfExtent.X
					&& FMath::Abs(Center.Y) <= ExtentUU + BlockHalfExtent.Y
					&& !IsBoardOverlap(Center, BlockHalfExtent + FVector2D(BuildingOverhang)))
				{
					Grid.Add(Cell);
				}
			}
		}
		return Grid;
	}

	FVector2D BlockCenter(const FIntPoint& Grid, const float BlockSize, const float StreetWidth)
	{
		const float CellSize = FMath::Max(BlockSize + StreetWidth, 1.0f);
		return FVector2D(static_cast<float>(Grid.X) * CellSize, static_cast<float>(Grid.Y) * CellSize);
	}

	int32 RingIndex(const FIntPoint& Grid, const float BlockSize, const float StreetWidth)
	{
		const FVector2D Center = BlockCenter(Grid, BlockSize, StreetWidth);
		const float CellSize = FMath::Max(BlockSize + StreetWidth, 1.0f);
		const float Outside = FMath::Max(
			FMath::Max((FMath::Abs(Center.X) - BoardHalfExtentX) / CellSize,
				(FMath::Abs(Center.Y) - BoardHalfExtentY) / CellSize), 0.0f);
		return FMath::Max(1, FMath::CeilToInt(Outside));
	}

	bool IsBoardOverlap(const FVector2D& Center, const FVector2D& HalfExtent, const FVector2D& BoardHalfExtent)
	{
		return FMath::Abs(Center.X) < BoardHalfExtent.X + HalfExtent.X
			&& FMath::Abs(Center.Y) < BoardHalfExtent.Y + HalfExtent.Y;
	}

	int32 DeterministicPick(const int32 Seed, const FIntPoint& Grid, const int32 ChoiceCount)
	{
		if (ChoiceCount <= 0)
		{
			return 0;
		}
		return static_cast<int32>(HashGrid(Seed, Grid) % static_cast<uint32>(ChoiceCount));
	}

	bool ShouldPopulateBlock(const int32 Seed, const FIntPoint& Grid)
	{
		return DeterministicPick(Seed + 7, Grid, 8) != 0; // ~7 of 8 blocks are built: it is a dense city
	}

	bool IsParkBlock(const int32 Seed, const FIntPoint& Grid)
	{
		return DeterministicPick(Seed + 31, Grid, 9) == 0;
	}

	float TowerHeightScale(const int32 Ring)
	{
		return FMath::Clamp(10.0f + FMath::Max(Ring - 4, 0) * 2.0f, 10.0f, 26.0f);
	}

	int32 EstimateInstanceCount(const float ExtentUU, const float BlockSize, const float StreetWidth, const int32 Seed)
	{
		const float CellSize = FMath::Max(BlockSize + StreetWidth, 1.0f);
		const int32 Radius = FMath::CeilToInt(FMath::Max(ExtentUU, 0.0f) / CellSize);
		int32 Count = 1; // ground slab
		for (int32 Index = -Radius; Index <= Radius; ++Index)
		{
			const float Offset = (static_cast<float>(Index) + 0.5f) * CellSize;
			if (FMath::Abs(Offset) <= ExtentUU + StreetWidth)
			{
				Count += FMath::Abs(Offset) <= BoardHalfExtentY + StreetWidth * 0.5f ? 2 : 1;
			}
			if (FMath::Abs(Offset) <= ExtentUU + StreetWidth)
			{
				Count += FMath::Abs(Offset) <= BoardHalfExtentX + StreetWidth * 0.5f ? 2 : 1;
			}
		}

		for (const FIntPoint& Grid : BuildBlockGrid(ExtentUU, BlockSize, StreetWidth))
		{
			if (!ShouldPopulateBlock(Seed, Grid))
			{
				continue;
			}
			Count += IsParkBlock(Seed, Grid) ? 3 : 1;
		}
		return Count;
	}
}

ALanCitySprawl::ALanCitySprawl()
{
	PrimaryActorTick.bCanEverTick = false;

	USceneComponent* SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	MeshKinds =
	{
		TEXT("apartment"), TEXT("bench"), TEXT("busstop"), TEXT("cafe"), TEXT("containers"),
		TEXT("fountain"), TEXT("house"), TEXT("hq"), TEXT("lamp"), TEXT("lighthouse"),
		TEXT("office1"), TEXT("office2"), TEXT("school"), TEXT("shop"), TEXT("tower"),
		TEXT("tree_big"), TEXT("tree_small"), TEXT("van"), TEXT("warehouse")
	};
}

void ALanCitySprawl::BeginPlay()
{
	Super::BeginPlay();
	if (bEnabled)
	{
		BuildSprawl();
	}
}

FString ALanCitySprawl::MeshPath(const FName& Kind) const
{
	const FString KindString = Kind.ToString();
	return FString::Printf(TEXT("/Game/_Game/ThirdParty/Meshy/city_%s/StaticMeshes/city_%s.city_%s"),
		*KindString, *KindString, *KindString);
}

int32 ALanCitySprawl::FindKindIndex(const FName& Kind) const
{
	return MeshKinds.IndexOfByKey(Kind);
}

UInstancedStaticMeshComponent* ALanCitySprawl::CreateComponent(const FName& Name, UStaticMesh* Mesh,
	UMaterialInterface* Material, const bool bCastShadow)
{
	if (!Mesh)
	{
		return nullptr;
	}

	UInstancedStaticMeshComponent* Component = NewObject<UInstancedStaticMeshComponent>(this, Name);
	Component->SetupAttachment(RootComponent);
	Component->SetStaticMesh(Mesh);
	Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Component->SetCanEverAffectNavigation(false);
	Component->SetCastShadow(bCastShadow);
	if (Name != FName(TEXT("SprawlGround"))) // the ground slab is one giant instance: never distance-cull it
	{
		Component->SetCullDistances(FMath::Max(0.0f, FarCullDistance * 0.65f), FarCullDistance);
	}
	if (Material)
	{
		Component->SetMaterial(0, Material);
	}
	Component->RegisterComponent();
	return Component;
}

UInstancedStaticMeshComponent* ALanCitySprawl::GetBuildingComponent(const FName& Kind, const bool bFarRing)
{
	const int32 KindIndex = FindKindIndex(Kind);
	if (KindIndex == INDEX_NONE)
	{
		return nullptr;
	}

	TArray<TObjectPtr<UInstancedStaticMeshComponent>>& Components = bFarRing ? FarBuildingComponents : NearBuildingComponents;
	if (Components[KindIndex])
	{
		return Components[KindIndex];
	}
	if (MissingMeshKinds.Contains(Kind))
	{
		return nullptr;
	}

	UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *MeshPath(Kind));
	if (!Mesh)
	{
		MissingMeshKinds.Add(Kind);
		UE_LOG(LogTemp, Warning, TEXT("LanCitySprawl skipped missing mesh kind %s"), *Kind.ToString());
		return nullptr;
	}

	const FName ComponentName = FName(*FString::Printf(TEXT("Sprawl_%s_%s"), bFarRing ? TEXT("Far") : TEXT("Near"), *Kind.ToString()));
	// The Meshy material instances parent the engine M_GLTF, which cannot be used with instanced meshes (default grey material).
	// Re-skin with the project's M_MeshyTex + the kind's own base-colour texture.
	UMaterialInterface* Skin = nullptr;
	if (UMaterialInterface* Master = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/_Game/Core/Materials/M_MeshyTex.M_MeshyTex")))
	{
		const FString KindName = Kind.ToString();
		if (UTexture* Texture = LoadObject<UTexture>(nullptr, *FString::Printf(TEXT("/Game/_Game/ThirdParty/Meshy/city_%s/Textures/city_%s_texture_0.city_%s_texture_0"), *KindName, *KindName, *KindName)))
		{
			UMaterialInstanceDynamic* Dynamic = UMaterialInstanceDynamic::Create(Master, this);
			Dynamic->SetTextureParameterValue(TEXT("Tex"), Texture);
			Skin = Dynamic;
		}
	}
	Components[KindIndex] = CreateComponent(ComponentName, Mesh, Skin, !bFarRing);
	return Components[KindIndex];
}

void ALanCitySprawl::AddRoad(const FVector2D& Center, const FVector2D& Size)
{
	if (NumSpawnedInstances >= LanCitySprawl::MaxInstanceBudget || Size.X <= 0.0f || Size.Y <= 0.0f
		|| IsWithinBoardClearance(Center, Size * 0.5f))
	{
		return;
	}
	if (!RoadComponent)
	{
		return;
	}

	const FTransform Transform(FRotator::ZeroRotator, FVector(Center.X, Center.Y, RoadTopZ - RoadHeight * 0.5f),
		FVector(Size.X * 0.01f, Size.Y * 0.01f, RoadHeight * 0.01f));
	if (RoadComponent->AddInstance(Transform) >= 0)
	{
		++NumSpawnedInstances;
	}
}

void ALanCitySprawl::BuildRoads()
{
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UMaterialInterface* Ink = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/_Game/Core/Materials/MI_Ink.MI_Ink"));
	RoadComponent = CreateComponent(TEXT("SprawlRoads"), Cube, Ink, false);
	if (!RoadComponent)
	{
		return;
	}

	const float CellSize = FMath::Max(BlockSize + StreetWidth, 1.0f);
	const int32 Radius = FMath::CeilToInt(FMath::Max(ExtentUU, 0.0f) / CellSize);
	for (int32 Index = -Radius; Index <= Radius; ++Index)
	{
		const float Offset = (static_cast<float>(Index) + 0.5f) * CellSize;
		if (FMath::Abs(Offset) > ExtentUU + StreetWidth)
		{
			continue;
		}

		if (FMath::Abs(Offset) <= BoardClearHalfY + StreetWidth * 0.5f)
		{
			AddRoad(FVector2D((-ExtentUU + -BoardClearHalfX) * 0.5f, Offset), FVector2D(ExtentUU - BoardClearHalfX, StreetWidth));
			AddRoad(FVector2D((BoardClearHalfX + ExtentUU) * 0.5f, Offset), FVector2D(ExtentUU - BoardClearHalfX, StreetWidth));
		}
		else
		{
			AddRoad(FVector2D::ZeroVector + FVector2D(0.0f, Offset), FVector2D(ExtentUU * 2.0f, StreetWidth));
		}

		if (FMath::Abs(Offset) <= BoardClearHalfX + StreetWidth * 0.5f)
		{
			AddRoad(FVector2D(Offset, (-ExtentUU + -BoardClearHalfY) * 0.5f), FVector2D(StreetWidth, ExtentUU - BoardClearHalfY));
			AddRoad(FVector2D(Offset, (BoardClearHalfY + ExtentUU) * 0.5f), FVector2D(StreetWidth, ExtentUU - BoardClearHalfY));
		}
		else
		{
			AddRoad(FVector2D(Offset, 0.0f), FVector2D(StreetWidth, ExtentUU * 2.0f));
		}
	}
}

void ALanCitySprawl::AddMesh(const FName& Kind, const FVector2D& Center, const float Yaw, const FVector& Scale, const int32 Ring)
{
	if (NumSpawnedInstances >= LanCitySprawl::MaxInstanceBudget)
	{
		return;
	}
	if (Ring >= FirstBoxRing)
	{
		// Past the middle ring only facade boxes (windows from M_Facade): small detailed meshes turn into black blobs under the outline post-process.
		if (Kind == FName(TEXT("tree_big")) || Kind == FName(TEXT("tree_small")) || Kind == FName(TEXT("bench")) || Kind == FName(TEXT("fountain")))
		{
			return;
		}
		AddSkylineBox(Center, Scale);
		return;
	}
	const bool bFarRing = Ring >= 2; // Only the nearest ring keeps dynamic shadows on the iGPU.
	UInstancedStaticMeshComponent* Component = GetBuildingComponent(Kind, bFarRing);
	if (!Component)
	{
		return;
	}

	FVector SafeScale = Scale;
	if (Center.Size() < 6000.0f)
	{
		SafeScale.Z = FMath::Min(SafeScale.Z, 2500.0f / MeshHalfHeight);
	}
	const FTransform Transform(FRotator(0.0f, Yaw, 0.0f),
		FVector(Center.X, Center.Y, GroundTopZ + MeshHalfHeight * SafeScale.Z), SafeScale);
	if (Component->AddInstance(Transform) >= 0)
	{
		++NumSpawnedInstances;
	}
}

void ALanCitySprawl::AddSkylineBox(const FVector2D& Center, const FVector& Scale)
{
	if (SkylineBoxComponents.IsEmpty())
	{
		return;
	}
	const int32 Pick = FMath::Abs(FMath::FloorToInt(Center.X * 0.0137f) + FMath::FloorToInt(Center.Y * 0.0191f)) % SkylineBoxComponents.Num();
	UInstancedStaticMeshComponent* Component = SkylineBoxComponents[Pick];
	if (!Component)
	{
		return;
	}
	const float HeightVariety = FMath::Lerp(0.6f, 1.5f, FMath::Frac(FMath::Sin(Center.X * 0.013f + Center.Y * 0.007f) * 43758.5f));
	const float Height = MeshHalfHeight * 2.0f * Scale.Z * HeightVariety;
	const float Footprint = FMath::Min(BlockSize * 0.9f, MeshHalfHeight * 2.0f * Scale.X * 0.6f);
	const FTransform Transform(FRotator::ZeroRotator, FVector(Center.X, Center.Y, GroundTopZ + Height * 0.5f),
		FVector(Footprint * 0.01f, Footprint * 0.01f, Height * 0.01f));
	if (Component->AddInstance(Transform) >= 0)
	{
		++NumSpawnedInstances;
	}
}

void ALanCitySprawl::AddPark(const FVector2D& Center, const int32 Ring, const FIntPoint& Grid)
{
	AddMesh(TEXT("tree_big"), Center + FVector2D(-170.0f, -150.0f), 0.0f, FVector(3.0f, 3.0f, 3.2f), Ring);
	AddMesh(TEXT("tree_small"), Center + FVector2D(170.0f, 150.0f), 20.0f, FVector(2.6f, 2.6f, 2.8f), Ring);
	AddMesh(LanCitySprawl::DeterministicPick(Seed, Grid, 2) == 0 ? FName(TEXT("fountain")) : FName(TEXT("bench")), Center, 90.0f,
		FVector(2.4f, 2.4f, 2.4f), Ring);
}

void ALanCitySprawl::BuildBuildings()
{
	const TArray<FIntPoint> Grid = LanCitySprawl::BuildBlockGrid(ExtentUU, BlockSize, StreetWidth);
	for (const FIntPoint& Cell : Grid)
	{
		if (!LanCitySprawl::ShouldPopulateBlock(Seed, Cell))
		{
			continue;
		}

		const FVector2D Center = LanCitySprawl::BlockCenter(Cell, BlockSize, StreetWidth);
		const int32 Ring = LanCitySprawl::RingIndex(Cell, BlockSize, StreetWidth);
		if (LanCitySprawl::IsParkBlock(Seed, Cell))
		{
			AddPark(Center, Ring, Cell);
			continue;
		}

		// Ring 1 continues the board with the same low-rise kit (offices/towers stay in the facade-box skyline behind).
		static const FName NearKinds[] = { TEXT("cafe"), TEXT("shop"), TEXT("apartment"), TEXT("house"), TEXT("shop"), TEXT("cafe") };
		static const FName MidKinds[] = { TEXT("apartment"), TEXT("office1"), TEXT("office2"), TEXT("hq"), TEXT("tower") };
		static const FName FarKinds[] = { TEXT("tower"), TEXT("hq"), TEXT("office1"), TEXT("office2"), TEXT("apartment") };
		const FName* Kinds = Ring <= 1 ? NearKinds : Ring <= 3 ? MidKinds : FarKinds;
		const int32 KindCount = Ring <= 1 ? UE_ARRAY_COUNT(NearKinds) : Ring <= 3 ? UE_ARRAY_COUNT(MidKinds) : UE_ARRAY_COUNT(FarKinds);
		const FName Kind = Kinds[LanCitySprawl::DeterministicPick(Seed, Cell, KindCount)];

		const float Variety = UnitFromHash(Seed, Cell, 1);
		float XYScale = 4.0f;
		float ZScale = 4.0f;
		if (Ring <= 1)
		{
			XYScale = FMath::Lerp(3.2f, 4.0f, Variety);
			ZScale = XYScale * FMath::Lerp(0.95f, 1.05f, UnitFromHash(Seed, Cell, 2));
		}
		else if (Ring <= 3)
		{
			XYScale = FMath::Lerp(6.0f, 9.0f, Variety);
			ZScale = XYScale * FMath::Lerp(0.9f, 1.1f, UnitFromHash(Seed, Cell, 2));
		}
		else
		{
			XYScale = FMath::Lerp(6.0f, 9.0f, Variety);
			ZScale = LanCitySprawl::TowerHeightScale(Ring) + FMath::Lerp(-0.75f, 0.75f, UnitFromHash(Seed, Cell, 2));
		}

		// Ring 1 faces the Recon/Broadcast camera like the board buildings (yaw 90), so its walls are lit instead of a dark backside.
		const float BaseYaw = (Ring <= 1 || FMath::Abs(Center.X) > FMath::Abs(Center.Y)) ? 90.0f : 0.0f;
		const float YawJitter = UnitFromHash(Seed, Cell, 3) < 0.5f ? -1.0f : 1.0f;
		AddMesh(Kind, Center, BaseYaw + YawJitter * FMath::Lerp(0.0f, 5.0f, UnitFromHash(Seed, Cell, 4)),
			FVector(XYScale, XYScale, ZScale), Ring);
	}
}

void ALanCitySprawl::BuildSprawl()
{
	NumSpawnedInstances = 0;
	NearBuildingComponents.SetNum(MeshKinds.Num());
	FarBuildingComponents.SetNum(MeshKinds.Num());
	for (const FName& Kind : MeshKinds)
	{
		GetBuildingComponent(Kind, false);
		GetBuildingComponent(Kind, true);
	}

	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	// Skyline boxes get a procedural window facade (M_Facade, params Tint = wall colour); palette tints only.
	UMaterialInterface* Facade = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/_Game/Core/Materials/M_Facade.M_Facade"));
	static const FLinearColor FacadeTints[] =
	{
		FLinearColor(0.201f, 0.262f, 1.0f, 1.0f), // periwinkle #7C8CFF
		FLinearColor(0.42f, 0.66f, 0.52f, 1.0f),  // ground green, darker step
		FLinearColor(0.95f, 0.80f, 0.60f, 1.0f),  // warm cream
	};
	static const TCHAR* SkylineMaterials[] = { TEXT("MI_Periwinkle"), TEXT("MI_GroundDark"), TEXT("MI_Ground") };
	SkylineBoxComponents.Reset();
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(SkylineMaterials); ++Index)
	{
		UMaterialInterface* Material = nullptr;
		if (Facade)
		{
			UMaterialInstanceDynamic* Dynamic = UMaterialInstanceDynamic::Create(Facade, this);
			Dynamic->SetVectorParameterValue(TEXT("Tint"), FacadeTints[Index]);
			Material = Dynamic;
		}
		else
		{
			Material = LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/_Game/Core/Materials/%s.%s"), SkylineMaterials[Index], SkylineMaterials[Index]));
		}
		SkylineBoxComponents.Add(CreateComponent(*FString::Printf(TEXT("SprawlSkyline_%d"), Index), Cube, Material, false));
	}
	UMaterialInterface* Sand = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/_Game/Core/Materials/MI_Sand.MI_Sand"));
	GroundComponent = CreateComponent(TEXT("SprawlGround"), Cube, Sand, false);
	if (GroundComponent && NumSpawnedInstances < LanCitySprawl::MaxInstanceBudget)
	{
		const float GroundSize = ExtentUU * 2.0f + BlockSize + StreetWidth;
		const FTransform Transform(FRotator::ZeroRotator, FVector(0.0f, 0.0f, GroundTopZ - GroundHeight * 0.5f),
			FVector(GroundSize * 0.01f, GroundSize * 0.01f, GroundHeight * 0.01f));
		if (GroundComponent->AddInstance(Transform) >= 0)
		{
			++NumSpawnedInstances;
		}
	}

	BuildRoads();
	BuildBuildings();
	UE_LOG(LogTemp, Display, TEXT("LanCitySprawl built: %d instances (ground=%d roads=%d)"), NumSpawnedInstances, GroundComponent ? GroundComponent->GetInstanceCount() : -1, RoadComponent ? RoadComponent->GetInstanceCount() : -1);
}
