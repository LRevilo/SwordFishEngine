#pragma once
#include "SF/Maths/Maths.h"  
#include <cstdint>

namespace SF {




template<typename T, uint32_t N> struct CellQueryView; // forward declare // forward declare


template<typename T,uint32_t N>
struct SpatialGrid                      
{
    static_assert((N & (N - 1)) == 0, "N must be a power of 2");
    static constexpr uint32_t Size = N;

    
    void Init(float cellSize, Maths::IVec2 origin = Maths::IVec2(0))
    {
        CellSize    = cellSize;
        InvCellSize = 1.0f / cellSize;
        WorldOrigin = origin;
        Offset      = Maths::IVec2(0);
    }


    float      CellSize;
    float      InvCellSize; // 1.0f / CellSize  

    int        HysteresisThreshold = 2;

    Maths::IVec2 WorldOrigin;
    Maths::IVec2 Offset;

    std::array<std::vector<T>, N * N> Cells;

    Maths::IVec2 WorldToCell(Maths::Vec3 worldPos) const
    {
        return Maths::IVec2(Maths::Floor(Maths::Vec2(worldPos.x, worldPos.y) * InvCellSize));
    }

    std::vector<T>* GetCell(Maths::IVec2 worldCell)
    {
        Maths::IVec2 relative = worldCell - WorldOrigin + Maths::IVec2(N / 2);

        if (relative.x < 0 || relative.x >= (int)N ||
            relative.y < 0 || relative.y >= (int)N)
            return nullptr;

        int x = (relative.x + Offset.x) & (N - 1);
        int y = (relative.y + Offset.y) & (N - 1);

        return &Cells[y * N + x];
    }

    void Insert(T obj, Maths::Vec3 aabbMin, Maths::Vec3 aabbMax)
    {
        Maths::IVec2 cellMin = WorldToCell(aabbMin);
        Maths::IVec2 cellMax = WorldToCell(aabbMax);

        for (int y = cellMin.y; y <= cellMax.y; y++)
        for (int x = cellMin.x; x <= cellMax.x; x++)
            if (auto* cell = GetCell({x, y}))
                cell->push_back(obj);
    }

    void Remove(T obj, Maths::Vec3 aabbMin, Maths::Vec3 aabbMax)
    {
        Maths::IVec2 cellMin = WorldToCell(aabbMin);
        Maths::IVec2 cellMax = WorldToCell(aabbMax);

        for (int y = cellMin.y; y <= cellMax.y; y++)
        for (int x = cellMin.x; x <= cellMax.x; x++)
        {
            auto* cell = GetCell({x, y});
            if (!cell) continue;
            for (uint32_t i = 0; i < cell->size(); i++)
            {
                if ((*cell)[i] == obj)
                {
                    (*cell)[i] = cell->back();
                    cell->pop_back();
                    break;
                }
            }
        }
    }

    // inserts results into a vector (can be slot)
    void GetCells(Maths::Vec3 aabbMin, Maths::Vec3 aabbMax,
                  std::vector<T>& results)
    {
        Maths::IVec2 cellMin = WorldToCell(aabbMin);
        Maths::IVec2 cellMax = WorldToCell(aabbMax);

        for (int y = cellMin.y; y <= cellMax.y; y++)
        for (int x = cellMin.x; x <= cellMax.x; x++)
            if (auto* cell = GetCell({x, y}))
                results.insert(results.end(), cell->begin(), cell->end());
    }
    
    // returns iterator for all cells
    // for (auto e : grid.GetCells(aabbmin, aabbmax) ) { doSomething(e);}
    CellQueryView<T,N> GetCells(Maths::Vec3 aabbMin, Maths::Vec3 aabbMax)
    {
        Maths::IVec2 cellMin = WorldToCell(aabbMin);
        Maths::IVec2 cellMax = WorldToCell(aabbMax);

        Maths::IVec2 gridMin = WorldOrigin - Maths::IVec2(N / 2);
        Maths::IVec2 gridMax = WorldOrigin + Maths::IVec2(N / 2 - 1);

        cellMin = Maths::Max(cellMin, gridMin);
        cellMax = Maths::Min(cellMax, gridMax);

        return { this, cellMin, cellMax };
    }

    void Shift(Maths::IVec2 delta)
    {
        // clamp clear count to N — if delta >= N, everything gets cleared
        int clearX = Maths::Min(Maths::Abs(delta.x), (int32_t)N);
        int clearY = Maths::Min(Maths::Abs(delta.y), (int32_t)N);

        // clear exposed columns in X
        for (int i = 0; i < clearX; i++)
        {
            int exposedX = delta.x > 0
                ? WorldOrigin.x + N/2 - i
                : WorldOrigin.x - N/2 + i;

            for (int y = 0; y < (int)N; y++)
                if (auto* cell = GetCell({exposedX, WorldOrigin.y - (int32_t)N/2 + y}))
                    cell->clear();
        }

        // clear exposed rows in Y
        for (int i = 0; i < clearY; i++)
        {
            int exposedY = delta.y > 0
                ? WorldOrigin.y + N/2 - i
                : WorldOrigin.y - N/2 + i;

            for (int x = 0; x < (int)N; x++)
                if (auto* cell = GetCell({WorldOrigin.x - (int32_t)N/2 + x, exposedY}))
                    cell->clear();
        }

        WorldOrigin += delta;
        Offset = (Offset + delta + Maths::IVec2((int32_t)N)) & Maths::IVec2((int32_t)(N - 1));
    }

void SetOrigin(Maths::IVec2 newOrigin)
{
    Maths::IVec2 delta = newOrigin - WorldOrigin;

    Maths::IVec2 shiftDelta = Maths::IVec2(0);
    if (Maths::Abs(delta.x) >= HysteresisThreshold) shiftDelta.x = delta.x;
    if (Maths::Abs(delta.y) >= HysteresisThreshold) shiftDelta.y = delta.y;

    if (shiftDelta == Maths::IVec2(0)) return;

    Shift(shiftDelta);

}
};  

template<typename T, uint32_t N>
struct CellQueryView
{
    SpatialGrid<T,N>* Grid;
    Maths::IVec2      CellMin;
    Maths::IVec2      CellMax;

    struct Iterator
    {
        SpatialGrid<T,N>* Grid;
        Maths::IVec2      CellMin;
        Maths::IVec2      CellMax;
        Maths::IVec2      Cell;
        uint32_t          TypeIndex;

        void AdvanceToValid()
        {
            while (Cell.y <= CellMax.y)
            {
                auto* cell = Grid->GetCell(Cell);
                if (cell && TypeIndex < cell->size()) return;
                TypeIndex = 0;
                Cell.x++;
                if (Cell.x > CellMax.x)
                {
                    Cell.x = CellMin.x;
                    Cell.y++;
                }
            }
        }

        T operator*() const
        {
            return (*Grid->GetCell(Cell))[TypeIndex];
        }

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
        return { Grid, CellMin, CellMax, { CellMin.x, CellMax.y + 1 }, 0 };
    }
};

} // namespace SF
