#pragma once
#include "SF/Maths/Maths.h"  
#include <cstdint>
#include <array>
#include <vector>

namespace SF {

template<typename T, uint32_t NX, uint32_t NY, uint32_t NZ> struct CellQueryView3D;

template<typename T, uint32_t NX, uint32_t NY, uint32_t NZ>
struct SpatialGrid3D                      
{
    static_assert((NX & (NX - 1)) == 0, "NX must be a power of 2");
    static_assert((NY & (NY - 1)) == 0, "NY must be a power of 2");
    static_assert((NZ & (NZ - 1)) == 0, "NZ must be a power of 2");

    void Init(float cellSize, Maths::IVec3 origin = Maths::IVec3(0))
    {
        CellSize    = cellSize;
        InvCellSize = 1.0f / cellSize;
        WorldOrigin = origin;
        Offset      = Maths::IVec3(0);
    }

    float        CellSize    = 0.f;
    float        InvCellSize = 0.f;
    int          HysteresisThreshold = 2;
    Maths::IVec3 WorldOrigin;
    Maths::IVec3 Offset;

    std::array<std::vector<T>, NX * NY * NZ> Cells;   

    Maths::IVec3 GetGridCellMin() const
    {
        return WorldOrigin - Maths::IVec3(NX / 2, NY / 2, NZ / 2);
    }

    Maths::IVec3 GetGridCellMax() const
    {
        return WorldOrigin + Maths::IVec3(NX / 2 - 1, NY / 2 - 1, NZ / 2 - 1);
    }
    Maths::IVec3 WorldToCell(Maths::Vec3 worldPos) const
    {
        return Maths::IVec3(Maths::Floor(worldPos * InvCellSize));
    }

    std::vector<T>* GetCell(Maths::IVec3 worldCell)
    {
        Maths::IVec3 relative = worldCell - WorldOrigin + Maths::IVec3(NX / 2, NY / 2, NZ / 2);

        if (relative.x < 0 || relative.x >= (int)NX ||
            relative.y < 0 || relative.y >= (int)NY ||
            relative.z < 0 || relative.z >= (int)NZ)
            return nullptr;

        int x = (relative.x + Offset.x) & (NX - 1);
        int y = (relative.y + Offset.y) & (NY - 1);
        int z = (relative.z + Offset.z) & (NZ - 1);

        return &Cells[z * NX * NY + y * NX + x];
    }

void Insert(T obj, Maths::Vec3 aabbMin, Maths::Vec3 aabbMax)
{
    AddToCells(obj, WorldToCell(aabbMin), WorldToCell(aabbMax));
}

void AddToCells(T obj, Maths::IVec3 cellMin, Maths::IVec3 cellMax)
{
    for (int z = cellMin.z; z <= cellMax.z; z++)
    for (int y = cellMin.y; y <= cellMax.y; y++)
    for (int x = cellMin.x; x <= cellMax.x; x++)
        if (auto* cell = GetCell({x, y, z}))
            cell->push_back(obj);
}

void Remove(T obj, Maths::Vec3 aabbMin, Maths::Vec3 aabbMax)
{
    RemoveFromCells(obj, WorldToCell(aabbMin), WorldToCell(aabbMax));
}

void RemoveFromCells(T obj, Maths::IVec3 cellMin, Maths::IVec3 cellMax)
{
    for (int z = cellMin.z; z <= cellMax.z; z++)
    for (int y = cellMin.y; y <= cellMax.y; y++)
    for (int x = cellMin.x; x <= cellMax.x; x++)
    {
        auto* cell = GetCell({x, y, z});
        if (!cell) continue;
        auto& vec = *cell;
        for (uint32_t i = 0; i < vec.size();)
        {
            if (vec[i] == obj) { vec[i] = vec.back(); vec.pop_back(); }
            else i++;
        }
    }
}

    void GetCells(Maths::Vec3 aabbMin, Maths::Vec3 aabbMax, std::vector<T>& results)
    {
        Maths::IVec3 cellMin = WorldToCell(aabbMin);
        Maths::IVec3 cellMax = WorldToCell(aabbMax);

        for (int z = cellMin.z; z <= cellMax.z; z++)
        for (int y = cellMin.y; y <= cellMax.y; y++)
        for (int x = cellMin.x; x <= cellMax.x; x++)
            if (auto* cell = GetCell({x, y, z}))
                results.insert(results.end(), cell->begin(), cell->end());
    }

    void Query(Maths::Vec3 aabbMin, Maths::Vec3 aabbMax, std::vector<T>& results)
    {
        QueryCells(WorldToCell(aabbMin), WorldToCell(aabbMax), results);
    }
    
    void QueryCells(Maths::IVec3 cellMin, Maths::IVec3 cellMax, std::vector<T>& results)
    {
        for (int z = cellMin.z; z <= cellMax.z; z++)
        for (int y = cellMin.y; y <= cellMax.y; y++)
        for (int x = cellMin.x; x <= cellMax.x; x++)
            if (auto* cell = GetCell({x, y, z}))
                results.insert(results.end(), cell->begin(), cell->end());
    }
    
    CellQueryView3D<T, NX, NY, NZ> QueryView(Maths::Vec3 aabbMin, Maths::Vec3 aabbMax)
    {
        return QueryViewCells(WorldToCell(aabbMin), WorldToCell(aabbMax));
    }
    
    CellQueryView3D<T, NX, NY, NZ> QueryViewCells(Maths::IVec3 cellMin, Maths::IVec3 cellMax)
    {
        cellMin = Maths::Max(cellMin, GetGridCellMin());
        cellMax = Maths::Min(cellMax, GetGridCellMax());
        return { this, cellMin, cellMax };
    }

    void Shift(Maths::IVec3 delta)
    {
        int clearX = Maths::Min(Maths::Abs(delta.x), (int32_t)NX);
        int clearY = Maths::Min(Maths::Abs(delta.y), (int32_t)NY);
        int clearZ = Maths::Min(Maths::Abs(delta.z), (int32_t)NZ);

        for (int i = 0; i < clearX; i++)
        {
            int exposedX = delta.x > 0
                ? WorldOrigin.x + NX/2 - i
                : WorldOrigin.x - NX/2 + i;
            for (int z = 0; z < (int)NZ; z++)
            for (int y = 0; y < (int)NY; y++)
                if (auto* cell = GetCell({exposedX, WorldOrigin.y - (int32_t)NY/2 + y, WorldOrigin.z - (int32_t)NZ/2 + z}))
                    cell->clear();
        }

        for (int i = 0; i < clearY; i++)
        {
            int exposedY = delta.y > 0
                ? WorldOrigin.y + NY/2 - i
                : WorldOrigin.y - NY/2 + i;
            for (int z = 0; z < (int)NZ; z++)
            for (int x = 0; x < (int)NX; x++)
                if (auto* cell = GetCell({WorldOrigin.x - (int32_t)NX/2 + x, exposedY, WorldOrigin.z - (int32_t)NZ/2 + z}))
                    cell->clear();
        }

        for (int i = 0; i < clearZ; i++)
        {
            int exposedZ = delta.z > 0
                ? WorldOrigin.z + NZ/2 - i
                : WorldOrigin.z - NZ/2 + i;
            for (int y = 0; y < (int)NY; y++)
            for (int x = 0; x < (int)NX; x++)
                if (auto* cell = GetCell({WorldOrigin.x - (int32_t)NX/2 + x, WorldOrigin.y - (int32_t)NY/2 + y, exposedZ}))
                    cell->clear();
        }

        WorldOrigin += delta;
        Offset.x = (Offset.x + delta.x + NX) & (NX - 1);
        Offset.y = (Offset.y + delta.y + NY) & (NY - 1);
        Offset.z = (Offset.z + delta.z + NZ) & (NZ - 1);
    }

    void SetOrigin(Maths::IVec3 newOrigin)
    {
        Maths::IVec3 delta = newOrigin - WorldOrigin;
        Maths::IVec3 shiftDelta = Maths::IVec3(0);
        if (Maths::Abs(delta.x) >= HysteresisThreshold) shiftDelta.x = delta.x;
        if (Maths::Abs(delta.y) >= HysteresisThreshold) shiftDelta.y = delta.y;
        if (Maths::Abs(delta.z) >= HysteresisThreshold) shiftDelta.z = delta.z;
        if (shiftDelta == Maths::IVec3(0)) return;
        Shift(shiftDelta);
    }

    bool IsInGridCellBounds(Maths::IVec3 cellMin, Maths::IVec3 cellMax) const
    {
        Maths::IVec3 gridMin = GetGridCellMin();
        Maths::IVec3 gridMax = GetGridCellMax();
        return cellMin.x >= gridMin.x && cellMax.x <= gridMax.x &&
               cellMin.y >= gridMin.y && cellMax.y <= gridMax.y &&
               cellMin.z >= gridMin.z && cellMax.z <= gridMax.z;
    }
};

template<typename T, uint32_t NX, uint32_t NY, uint32_t NZ>
struct CellQueryView3D
{
    SpatialGrid3D<T, NX, NY, NZ>* Grid;
    Maths::IVec3                  CellMin;
    Maths::IVec3                  CellMax;

    struct Iterator
    {
        SpatialGrid3D<T, NX, NY, NZ>* Grid;
        Maths::IVec3                  CellMin;
        Maths::IVec3                  CellMax;
        Maths::IVec3                  Cell;
        uint32_t                      TypeIndex;

        void AdvanceToValid()
        {
            while (Cell.z <= CellMax.z)
            {
                auto* cell = Grid->GetCell(Cell);
                if (cell && TypeIndex < cell->size()) return;
                TypeIndex = 0;
                Cell.x++;
                if (Cell.x > CellMax.x)
                {
                    Cell.x = CellMin.x;
                    Cell.y++;
                    if (Cell.y > CellMax.y)
                    {
                        Cell.y = CellMin.y;
                        Cell.z++;
                    }
                }
            }
        }

        T operator*() const { return (*Grid->GetCell(Cell))[TypeIndex]; }

        Iterator& operator++()
        {
            TypeIndex++;
            AdvanceToValid();
            return *this;
        }

        bool operator!=(const Iterator& other) const
        {
            return Cell != other.Cell || TypeIndex != other.TypeIndex;
        }
    };

    Iterator begin()
    {
        Iterator it{ Grid, CellMin, CellMax, CellMin, 0 };
        it.AdvanceToValid();
        return it;
    }

    Iterator end()
    {
        return { Grid, CellMin, CellMax, { CellMin.x, CellMin.y, CellMax.z + 1 }, 0 };
    }
};

} // namespace SF
