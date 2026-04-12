#pragma once
#include <glm/glm.hpp>  
#include <cstdint>



template<uint32_t N> struct CellQueryView; // forward declare


template<uint32_t N>
struct SpatialGrid                      
{
    static_assert((N & (N - 1)) == 0, "N must be a power of 2");
    static constexpr uint32_t Size = N;

    
    void Init(float cellSize, glm::ivec2 origin = glm::ivec2(0))
    {
        CellSize    = cellSize;
        InvCellSize = 1.0f / cellSize;
        WorldOrigin = origin;
        Offset      = glm::ivec2(0);
    }


    float      CellSize;
    float      InvCellSize; // 1.0f / CellSize  

    int        HysteresisThreshold = 2;

    glm::ivec2 WorldOrigin;
    glm::ivec2 Offset;

    std::array<std::vector<entt::entity>, N * N> Cells;

    glm::ivec2 WorldToCell(glm::vec3 worldPos) const
    {
        return glm::ivec2(glm::floor(glm::vec2(worldPos.x, worldPos.y) * InvCellSize));
    }

    std::vector<entt::entity>* GetCell(glm::ivec2 worldCell)
    {
        glm::ivec2 relative = worldCell - WorldOrigin + glm::ivec2(N / 2);

        if (relative.x < 0 || relative.x >= (int)N ||
            relative.y < 0 || relative.y >= (int)N)
            return nullptr;

        int x = (relative.x + Offset.x) & (N - 1);
        int y = (relative.y + Offset.y) & (N - 1);

        return &Cells[y * N + x];
    }

    void Insert(entt::entity e, glm::vec3 aabbMin, glm::vec3 aabbMax)
    {
        glm::ivec2 cellMin = WorldToCell(aabbMin);
        glm::ivec2 cellMax = WorldToCell(aabbMax);

        for (int y = cellMin.y; y <= cellMax.y; y++)
        for (int x = cellMin.x; x <= cellMax.x; x++)
            if (auto* cell = GetCell({x, y}))
                cell->push_back(e);
    }

    void Remove(entt::entity e, glm::vec3 aabbMin, glm::vec3 aabbMax)
    {
        glm::ivec2 cellMin = WorldToCell(aabbMin);
        glm::ivec2 cellMax = WorldToCell(aabbMax);

        for (int y = cellMin.y; y <= cellMax.y; y++)
        for (int x = cellMin.x; x <= cellMax.x; x++)
        {
            auto* cell = GetCell({x, y});
            if (!cell) continue;
            for (uint32_t i = 0; i < cell->size(); i++)
            {
                if ((*cell)[i] == e)
                {
                    (*cell)[i] = cell->back();
                    cell->pop_back();
                    break;
                }
            }
        }
    }

    // inserts results into a vector (can be slot)
    void GetCells(glm::vec3 aabbMin, glm::vec3 aabbMax,
                  std::vector<entt::entity>& results)
    {
        glm::ivec2 cellMin = WorldToCell(aabbMin);
        glm::ivec2 cellMax = WorldToCell(aabbMax);

        for (int y = cellMin.y; y <= cellMax.y; y++)
        for (int x = cellMin.x; x <= cellMax.x; x++)
            if (auto* cell = GetCell({x, y}))
                results.insert(results.end(), cell->begin(), cell->end());
    }
    
    // returns iterator for all cells
    // for (auto e : grid.GetCells(aabbmin, aabbmax) ) { doSomething(e);}
    CellQueryView<N> GetCells(glm::vec3 aabbMin, glm::vec3 aabbMax)
    {
        glm::ivec2 cellMin = WorldToCell(aabbMin);
        glm::ivec2 cellMax = WorldToCell(aabbMax);

        glm::ivec2 gridMin = WorldOrigin - glm::ivec2(N / 2);
        glm::ivec2 gridMax = WorldOrigin + glm::ivec2(N / 2 - 1);

        cellMin = glm::max(cellMin, gridMin);
        cellMax = glm::min(cellMax, gridMax);

        return { this, cellMin, cellMax };
    }

    void Shift(glm::ivec2 delta)
    {
        // clamp clear count to N — if delta >= N, everything gets cleared
        int clearX = glm::min(glm::abs(delta.x), (int)N);
        int clearY = glm::min(glm::abs(delta.y), (int)N);

        // clear exposed columns in X
        for (int i = 0; i < clearX; i++)
        {
            int exposedX = delta.x > 0
                ? WorldOrigin.x + N/2 - i
                : WorldOrigin.x - N/2 + i;

            for (int y = 0; y < (int)N; y++)
                if (auto* cell = GetCell({exposedX, WorldOrigin.y - N/2 + y}))
                    cell->clear();
        }

        // clear exposed rows in Y
        for (int i = 0; i < clearY; i++)
        {
            int exposedY = delta.y > 0
                ? WorldOrigin.y + N/2 - i
                : WorldOrigin.y - N/2 + i;

            for (int x = 0; x < (int)N; x++)
                if (auto* cell = GetCell({WorldOrigin.x - N/2 + x, exposedY}))
                    cell->clear();
        }

        WorldOrigin += delta;
        Offset = (Offset + delta + glm::ivec2(N)) & glm::ivec2(N - 1);
    }

void SetOrigin(glm::ivec2 newOrigin)
{
    glm::ivec2 delta = newOrigin - WorldOrigin;

    glm::ivec2 shiftDelta = glm::ivec2(0);
    if (glm::abs(delta.x) >= HysteresisThreshold) shiftDelta.x = delta.x;
    if (glm::abs(delta.y) >= HysteresisThreshold) shiftDelta.y = delta.y;

    if (shiftDelta == glm::ivec2(0)) return;

    Shift(shiftDelta);

}
};  

template<uint32_t N>
struct CellQueryView
{
    SpatialGrid<N>* Grid;
    glm::ivec2      CellMin;
    glm::ivec2      CellMax;

    struct Iterator
    {
        SpatialGrid<N>* Grid;
        glm::ivec2      CellMin;
        glm::ivec2      CellMax;
        glm::ivec2      Cell;
        uint32_t        EntityIndex;

        void AdvanceToValid()
        {
            while (Cell.y <= CellMax.y)
            {
                auto* cell = Grid->GetCell(Cell);
                if (cell && EntityIndex < cell->size()) return;
                EntityIndex = 0;
                Cell.x++;
                if (Cell.x > CellMax.x)
                {
                    Cell.x = CellMin.x;
                    Cell.y++;
                }
            }
        }

        entt::entity operator*() const
        {
            return (*Grid->GetCell(Cell))[EntityIndex];
        }

        Iterator& operator++()
        {
            EntityIndex++;
            AdvanceToValid();
            return *this;
        }

        bool operator!=(const Iterator& other) const
        {
            return Cell != other.Cell || EntityIndex != other.EntityIndex;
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