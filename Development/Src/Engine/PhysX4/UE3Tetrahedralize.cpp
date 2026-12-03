#include "UE3PhysX4.h"
#include "ApexIsoMesh.h"
#include "ApexQuadricSimplifier.h"
#include "ApexTetrahedralizer.h"
#include <vector>

namespace
{
    using namespace physx;
    using namespace nvidia::apex;

    struct Surface
    {
        std::vector<PxVec3> Vertices;
        std::vector<PxU32> Indices;
    };

    bool IsoSurface(Surface& Mesh, const PxBounds3& Bounds, PxU32 Subdivision)
    {
        ApexIsoMesh Iso(Subdivision, 0, false);
        if (!Iso.setBound(Bounds))
            return false;
        for (size_t I = 0; I < Mesh.Indices.size(); I += 3)
            Iso.addTriangle(Mesh.Vertices[Mesh.Indices[I]], Mesh.Vertices[Mesh.Indices[I + 1]],
                            Mesh.Vertices[Mesh.Indices[I + 2]]);
        if (!Iso.update(nullptr))
            return false;
        Mesh.Vertices.resize(Iso.getNumVertices());
        for (PxU32 I = 0; I < Iso.getNumVertices(); ++I)
            Mesh.Vertices[I] = Iso.getVertex(I);
        Mesh.Indices.resize(size_t(Iso.getNumTriangles()) * 3);
        for (PxU32 I = 0; I < Iso.getNumTriangles(); ++I)
            Iso.getTriangle(I, Mesh.Indices[I * 3], Mesh.Indices[I * 3 + 1], Mesh.Indices[I * 3 + 2]);
        return true;
    }

    bool Simplify(Surface& Mesh, PxU32 Subdivision)
    {
        ApexQuadricSimplifier Reducer;
        for (const PxVec3& Point : Mesh.Vertices)
            Reducer.registerVertex(Point);
        for (size_t I = 0; I < Mesh.Indices.size(); I += 3)
            Reducer.registerTriangle(Mesh.Indices[I], Mesh.Indices[I + 1], Mesh.Indices[I + 2]);
        const PxU32 TriangleSlots = Reducer.getNumTriangles();
        if (!Reducer.endRegistration(true, nullptr))
            return false;
        while (Reducer.getNumTriangles() &&
               Reducer.simplify(Subdivision, PxMax(1, int(Reducer.getNumTriangles() / 2)), -1.0f, nullptr))
        {}
        std::vector<PxU32> Remap(Reducer.getNumVertices());
        Mesh.Vertices.clear();
        Mesh.Indices.clear();
        for (PxU32 I = 0; I < Reducer.getNumVertices(); ++I)
        {
            PxVec3 Point;
            if (Reducer.getVertexPosition(I, Point))
            {
                Remap[I] = static_cast<PxU32>(Mesh.Vertices.size());
                Mesh.Vertices.push_back(Point);
            }
        }
        for (PxU32 I = 0; I < TriangleSlots; ++I)
        {
            PxU32 A, B, C;
            if (Reducer.getTriangle(I, A, B, C))
                Mesh.Indices.insert(Mesh.Indices.end(), {Remap[A], Remap[B], Remap[C]});
        }
        return true;
    }
}

UE3TetraResult UE3Tetrahedralize(const UE3PhysicsPoint* Points, unsigned int PointCount,
    const unsigned int* Indices, unsigned int IndexCount, unsigned int Subdivision,
    unsigned int SimplifySubdivision, int GenerateIso, UE3TetraSink Sink, void* Context)
{
    if (!Points || !Indices || !PointCount || IndexCount < 3 || IndexCount % 3 || !Subdivision || !Sink)
        return UE3_TETRA_FAILED;
    Surface Mesh;
    PxBounds3 Bounds = PxBounds3::empty();
    Mesh.Vertices.reserve(PointCount);
    for (unsigned int I = 0; I < PointCount; ++I)
    {
        PxVec3 V(Points[I].X, Points[I].Y, Points[I].Z);
        if (!V.isFinite())
            return UE3_TETRA_FAILED;
        Mesh.Vertices.push_back(V);
        Bounds.include(V);
    }
    for (unsigned int I = 0; I < IndexCount; ++I)
        if (Indices[I] >= PointCount)
            return UE3_TETRA_FAILED;
    const float Diagonal = (Bounds.maximum - Bounds.minimum).magnitude();
    if (!PxIsFinite(Diagonal) || Diagonal <= 0.0f)
        return UE3_TETRA_FAILED;
    Mesh.Indices.assign(Indices, Indices + IndexCount);
    if (GenerateIso && !IsoSurface(Mesh, Bounds, Subdivision))
        return UE3_TETRA_FAILED;
    if (SimplifySubdivision && !Mesh.Indices.empty() && !Simplify(Mesh, SimplifySubdivision))
        return UE3_TETRA_FAILED;
    if (Mesh.Indices.empty())
        return UE3_TETRA_EMPTY_SURFACE;
    ApexTetrahedralizer Tets(Subdivision);
    for (const PxVec3& Point : Mesh.Vertices)
        Tets.registerVertex(Point);
    for (size_t I = 0; I < Mesh.Indices.size(); I += 3)
        Tets.registerTriangle(Mesh.Indices[I], Mesh.Indices[I + 1], Mesh.Indices[I + 2]);
    Tets.endRegistration(nullptr);
    const PxU32 NumVerts = Tets.getNumVertices(), NumIndices = Tets.getNumIndices();
    if (!NumVerts || !NumIndices || NumVerts > INT32_MAX || NumIndices > INT32_MAX)
        return UE3_TETRA_FAILED;
    std::vector<PxVec3> Vertices(NumVerts);
    std::vector<UE3PhysicsPoint> Output(NumVerts);
    std::vector<PxU32> Cells(NumIndices);
    Tets.getVertices(Vertices.data());
    Tets.getIndices(Cells.data());
    for (PxU32 I = 0; I < NumVerts; ++I)
        Output[I] = {Vertices[I].x, Vertices[I].y, Vertices[I].z};
    Sink(Context, Output.data(), NumVerts, Cells.data(), NumIndices);
    return UE3_TETRA_CREATED;
}
