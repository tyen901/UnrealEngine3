#include "DynamicMeshBuilder.h"
#include "EngineMaterialClasses.h"
#include "ScenePrivate.h"

IMPLEMENT_CLASS(UFluidSurfaceComponent);

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
static_assert(sizeof(UFluidSurfaceComponent) == 0x1f0, "Engine.FluidSurfaceComponent");
static_assert(offsetof(UFluidSurfaceComponent, FluidMaterial) == 0x1bc, "FluidMaterial");
static_assert(offsetof(UFluidSurfaceComponent, FluidSpeed) == 0x1c0, "FluidSpeed");
static_assert(offsetof(UFluidSurfaceComponent, TestRippleSpeed) == 0x1d4, "TestRippleSpeed");
static_assert(offsetof(UFluidSurfaceComponent, TestRippleAngle) == 0x1e0, "TestRippleAngle");
static_assert(offsetof(UFluidSurfaceComponent, FluidSurfaceInfo) == 0x1e4, "FluidSurfaceInfo");
#endif

namespace
{
	const FLOAT GridWidth = 200.0f;
	const FLOAT BoundsHalfHeight = 10.0f;
	const FLOAT SimulationStep = 1.0f / 30.0f;
	const FLOAT TestRippleOrbitFraction = 0.3f;
	const FLOAT DebugNormalLength = 30.0f;
	const INT MaxGridQuads = 255;

	INT GetQuads(FLOAT RequestedSpacing)
	{
		// The retail mesh has a 16-bit vertex index.
		return appTrunc(Clamp(GridWidth / Max(RequestedSpacing, GridWidth / MaxGridQuads), 1.0f, (FLOAT)MaxGridQuads));
	}
}

class FFluidSurfaceInfo
{
public:
	explicit FFluidSurfaceInfo(FLOAT RequestedSpacing)
	: Quads(GetQuads(RequestedSpacing))
	, Spacing(GridWidth / Quads)
	, Current(0)
	, Remainder(0.0f)
	{
		const INT VertexCount = Square(Quads + 1);
		Heights[0].AddZeroed(VertexCount);
		Heights[1].AddZeroed(VertexCount);
	}

	UBOOL Tick(UFluidSurfaceComponent& Component, FLOAT DeltaTime)
	{
		Remainder += DeltaTime;
		if (Remainder <= SimulationStep)
		{
			return FALSE;
		}

		do
		{
			Step(Component);
			Remainder -= SimulationStep;
		}
		while (Remainder > SimulationStep);
		return TRUE;
	}

	const TArray<FLOAT>& GetHeights() const { return Heights[Current]; }
	const INT Quads;
	const FLOAT Spacing;

private:
	void ApplyForce(const FVector& Position, FLOAT Strength, FLOAT Radius)
	{
		const INT Side = Quads + 1;
		const FLOAT HalfLength = 0.5f * Side * Spacing;
		const INT CenterX = appRound(Position.X / Spacing) + Side / 2;
		const INT CenterY = appRound(Position.Y / Spacing) + Side / 2;
		const FLOAT CenterPositionX = CenterX * Spacing - HalfLength;
		const FLOAT CenterPositionY = CenterY * Spacing - HalfLength;
		const INT CellRadius = appTrunc(Radius / Spacing);
		const FLOAT RadiusSquared = Square(Radius);
		for (INT Y = Max(1, CenterY - CellRadius); Y <= Min(Quads - 1, CenterY + CellRadius); ++Y)
		{
			for (INT X = Max(1, CenterX - CellRadius); X <= Min(Quads - 1, CenterX + CellRadius); ++X)
			{
				const FLOAT DistanceSquared = Square(X * Spacing - HalfLength - CenterPositionX) +
					Square(Y * Spacing - HalfLength - CenterPositionY);
				if (DistanceSquared < RadiusSquared)
				{
					Heights[Current](Y * Side + X) += Strength * SimulationStep *
						appSqrt(RadiusSquared - DistanceSquared) / Radius;
				}
			}
		}
	}

	void Step(UFluidSurfaceComponent& Component)
	{
		if (GIsEditor && Component.bTestRipple)
		{
			Component.TestRippleAngle += Component.TestRippleSpeed * SimulationStep;
			const FLOAT Orbit = TestRippleOrbitFraction * (Quads - 1) * Spacing;
			const FVector Position(appSin(Component.TestRippleAngle) * Orbit,
				appCos(Component.TestRippleAngle) * Orbit, 0.0f);
			const AActor* Owner = Component.GetOwner();
			const FLOAT Scale = Owner ? Owner->DrawScale *
				(Owner->DrawScale3D.X + Owner->DrawScale3D.Y + Owner->DrawScale3D.Z) / 3.0f : 1.0f;
			if (Scale > 0.0f && Component.TestRippleRadius > 0.0f)
			{
				const FVector WorldPosition = Component.LocalToWorld.TransformFVector(Position);
				const FVector ForcePosition = Owner ? Owner->WorldToLocal().TransformFVector(WorldPosition) : Position;
				ApplyForce(ForcePosition, Component.TestRippleStrength, Component.TestRippleRadius / Scale);
			}
		}

		const INT Side = Quads + 1;
		const TArray<FLOAT>& Source = Heights[Current];
		Current ^= 1;
		TArray<FLOAT>& Dest = Heights[Current];
		const FLOAT Propagation = Square(Component.FluidSpeed * SimulationStep) / Square(Spacing);
		const FLOAT Damping = 1.0f - Component.FluidDamping * SimulationStep;
		for (INT Y = 1; Y < Quads; ++Y)
		{
			for (INT X = 1; X < Quads; ++X)
			{
				const INT Vertex = Y * Side + X;
				const FLOAT Height = Source(Vertex);
				const FLOAT Laplacian = Source(Vertex - Side) + Source(Vertex + Side) +
					Source(Vertex - 1) + Source(Vertex + 1) - 4.0f * Height;
				Dest(Vertex) = (Laplacian * Propagation + 2.0f * Height - Dest(Vertex)) * Damping;
			}
		}
	}

	TArray<FLOAT> Heights[2];
	INT Current;
	FLOAT Remainder;
};

namespace
{
	class FFluidSurfaceSceneProxy : public FPrimitiveSceneProxy
	{
	public:
		FFluidSurfaceSceneProxy(const UFluidSurfaceComponent* Component, UMaterialInterface* Material)
		: FPrimitiveSceneProxy(Component)
		, Quads(Component->FluidSurfaceInfo->Quads)
		, Spacing(Component->FluidSurfaceInfo->Spacing)
		, Heights(Component->FluidSurfaceInfo->GetHeights())
		, MaterialProxy(Material->GetRenderProxy(FALSE))
		, SelectedMaterialProxy(Material->GetRenderProxy(TRUE))
		, MaterialRelevance(Material->GetViewRelevance())
		, bDrawNormals(Component->bDrawNormals)
		{
		}

		void SetHeights(TArray<FLOAT>& NewHeights)
		{
			Exchange(Heights, NewHeights);
		}

		virtual DWORD GetMemoryFootprint() const override
		{
			return sizeof(*this) + FPrimitiveSceneProxy::GetAllocatedSize() + Heights.GetAllocatedSize();
		}

		virtual FPrimitiveViewRelevance GetViewRelevance(const FSceneView* View) override
		{
			FPrimitiveViewRelevance Result;
			if (IsShown(View))
			{
				Result.bDynamicRelevance = TRUE;
				Result.SetDPG(GetDepthPriorityGroup(View), TRUE);
				MaterialRelevance.SetPrimitiveViewRelevance(Result);
			}
			return Result;
		}

		virtual void DrawDynamicElements(FPrimitiveDrawInterface* PDI, const FSceneView* View,
			UINT DPGIndex, DWORD Flags) override
		{
			if (DPGIndex != GetDepthPriorityGroup(View))
			{
				return;
			}


			const INT Side = Quads + 1;
			const FLOAT HalfLength = 0.5f * Side * Spacing;
			const FLOAT UVScale = 1.0f / Side;
			TArray<FDynamicMeshVertex> Vertices;
			Vertices.Empty(Heights.Num());
			for (INT Y = 0; Y < Side; ++Y)
			{
				for (INT X = 0; X < Side; ++X)
				{
					const FVector Position(X * Spacing - HalfLength, Y * Spacing - HalfLength, Heights(Y * Side + X));
					FDynamicMeshVertex Vertex(Position);
					Vertex.TextureCoordinate = FVector2D(X * UVScale, Y * UVScale);
					Vertices.AddItem(Vertex);
				}
			}

			FDynamicMeshBuilder Mesh;
			for (INT Y = 0; Y < Quads; ++Y)
			{
				for (INT X = 0; X < Quads; ++X)
				{
					const INT Vertex = Y * Side + X;
					AddTriangle(Mesh, Vertices, Vertex, Vertex + Side, Vertex + 1);
					AddTriangle(Mesh, Vertices, Vertex + Side, Vertex + Side + 1, Vertex + 1);
				}
			}
			Mesh.AddVertices(Vertices);

			if (bDrawNormals)
			{
				for (INT Y = 0; Y < Quads; ++Y)
				{
					for (INT X = 0; X < Quads; ++X)
					{
						const FDynamicMeshVertex& Vertex = Vertices(Y * Side + X);
						PDI->DrawLine(GetLocalToWorld().TransformFVector(Vertex.Position),
							GetLocalToWorld().TransformFVector(Vertex.Position + FVector(Vertex.TangentZ) * DebugNormalLength),
							FLinearColor(0.0f, 1.0f, 0.0f), DPGIndex);
					}
				}
			}
			Mesh.Draw(PDI, GetLocalToWorld(), IsSelected() ? SelectedMaterialProxy : MaterialProxy, DPGIndex, 0.0f);
		}

	private:
		static void AddTriangle(FDynamicMeshBuilder& Mesh, TArray<FDynamicMeshVertex>& Vertices,
			INT A, INT B, INT C)
		{
			// Grid triangles write their basis in index order to their shared vertices.
			const FVector& P = Vertices(A).Position;
			const FVector Normal = ((Vertices(C).Position - P) ^ (Vertices(B).Position - P)).SafeNormal();
			const FVector Tangent = Normal ^ FVector(0, 1, 0);
			Vertices(A).SetTangents(Tangent, Normal ^ Tangent, Normal);
			Vertices(B).SetTangents(Tangent, Normal ^ Tangent, Normal);
			Vertices(C).SetTangents(Tangent, Normal ^ Tangent, Normal);
			Mesh.AddTriangle(A, B, C);
		}

		INT Quads;
		FLOAT Spacing;
		TArray<FLOAT> Heights;
		const FMaterialRenderProxy* MaterialProxy;
		const FMaterialRenderProxy* SelectedMaterialProxy;
		FMaterialViewRelevance MaterialRelevance;
		UBOOL bDrawNormals;
	};
}

UFluidSurfaceComponent::UFluidSurfaceComponent()
: FluidSurfaceInfo(NULL)
{
}

void UFluidSurfaceComponent::PreEditChange(UProperty* PropertyAboutToChange)
{
	Super::PreEditChange(PropertyAboutToChange);
	delete FluidSurfaceInfo;
	FluidSurfaceInfo = NULL;
}

void UFluidSurfaceComponent::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	FComponentReattachContext Reattach(this);
	delete FluidSurfaceInfo;
	FluidSurfaceInfo = new FFluidSurfaceInfo(GridSpacing);
}

void UFluidSurfaceComponent::FinishDestroy()
{
	delete FluidSurfaceInfo;
	FluidSurfaceInfo = NULL;
	Super::FinishDestroy();
}

void UFluidSurfaceComponent::Attach()
{
	if (!FluidSurfaceInfo)
	{
		FluidSurfaceInfo = new FFluidSurfaceInfo(GridSpacing);
	}
	Super::Attach();
}

void UFluidSurfaceComponent::Tick(FLOAT DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!FluidSurfaceInfo)
	{
		return;
	}

	if (FluidSurfaceInfo->Tick(*this, DeltaTime) && SceneInfo)
	{
		TArray<FLOAT>* Heights = new TArray<FLOAT>(FluidSurfaceInfo->GetHeights());
		ENQUEUE_UNIQUE_RENDER_COMMAND_TWOPARAMETER(
			UpdateFluidSurfaceHeights,
			FFluidSurfaceSceneProxy*, Proxy, static_cast<FFluidSurfaceSceneProxy*>(SceneInfo->Proxy),
			TArray<FLOAT>*, Heights, Heights,
		{
			Proxy->SetHeights(*Heights);
			delete Heights;
		});
	}
}

void UFluidSurfaceComponent::UpdateBounds()
{
	const INT Quads = FluidSurfaceInfo ? FluidSurfaceInfo->Quads : GetQuads(GridSpacing);
	const FLOAT Spacing = FluidSurfaceInfo ? FluidSurfaceInfo->Spacing : GridWidth / Quads;
	const FLOAT HalfLength = 0.5f * (Quads + 1) * Spacing;
	const FVector Extent(HalfLength, HalfLength, BoundsHalfHeight);
	Bounds = FBoxSphereBounds(FBox(-Extent, Extent).TransformBy(LocalToWorld));
}

FPrimitiveSceneProxy* UFluidSurfaceComponent::CreateSceneProxy()
{
	UMaterialInterface* Material = FluidMaterial ? FluidMaterial : GEngine->DefaultMaterial;
	return FluidSurfaceInfo ? new FFluidSurfaceSceneProxy(this, Material) : NULL;
}
