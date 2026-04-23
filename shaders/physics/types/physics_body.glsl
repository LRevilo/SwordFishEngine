#ifndef PHYSICS_BODY_GLSL
#define PHYSICS_BODY_GLSL

struct PhysicsBody {
    vec3  position;
    uint  motionType;
    vec3  velocity;
    float mass;
    vec4  rotation;
    vec3  angVelocity;
    float restitution;
};

#define MOTION_NONE      0u
#define MOTION_STATIC    1u
#define MOTION_KINEMATIC 2u
#define MOTION_DYNAMIC   3u

#define FLAG_NO_GRAVITY 0x00000100u  // bit 8


uint GetMotionType(PhysicsBody body) { return body.motionType & 0xFFu; }   

bool HasGravity(PhysicsBody body)    { return (body.motionType & FLAG_NO_GRAVITY) == 0u; }


#endif