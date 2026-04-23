#ifndef PHYSICS_GRID_ENTRY_GLSL
#define PHYSICS_GRID_ENTRY_GLSL

struct PhysicsGridEntry {
    ivec3 cellMin;
    int   isValid;
    ivec3 cellMax;
    int   inGrid;
};

#endif