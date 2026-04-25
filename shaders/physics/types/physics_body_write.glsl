#ifndef PHYSICS_BODY_WRITE_GLSL
#define PHYSICS_BODY_WRITE_GLSL

// don't use physics body struct for 'write', since we need
// to store the sum of the impulse magnitudes (repurpose mass and restitution to keep 64 bytes)
//  'max impulse magnitude', but atomicMax isn't availabe on floats'
//  so use atomicMax on an int, which gives the same result for +ve floats
//  if we interpret the float as an int.


struct PhysicsBodyWrite {
    vec3  position;
    uint  motionType;
    vec3  velocity;
    float sumOfMagnitudes;
    vec4  rotation;
    vec3  angVelocity;
    uint  maxMagnitude;
};

#endif