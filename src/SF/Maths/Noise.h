#pragma once 
#include <cstdint>
#include <cmath>
#include "SF/Maths/Maths.h" 

namespace SF 
{                                                            


inline float SmoothStep(float z) {                                             
	return z * z * (3.f - 2.f * z);
}
inline float SmoothStepD1(float z) {
	return  z * (6.f - 6.f * z);
}
inline float SmootherStep(float z) {
	return z * z * z * (10.f - 15.f * z + 6.f * z * z);
}
inline float ArctanType(float x) {
	// pi/2
	return 1.57079632679 * x / (1.f + fabs(x));
}
inline float CosType(float x) {
	// 4/pi^2
	return 1.f - 0.405284734569f * x * x;
}
   
inline uint32_t Squirrel1D(int x, uint32_t seed = 0) {
	constexpr unsigned int P1 = 3039394381;
	constexpr unsigned int P2 = 1759714724;
	constexpr unsigned int P3 = 458671337;
	unsigned int mangled = x;
   
	mangled *= P1;
	mangled += seed;
	mangled ^= (mangled >> 8);
	mangled += P2;
	mangled ^= (mangled << 8);
	mangled *= P3;
	mangled ^= (mangled >> 8);
   
	return mangled;
} 
   
inline uint32_t Squirrel2D(int x, int y, uint32_t seed = 0) {
	constexpr unsigned int P4 = 198491317;
	constexpr unsigned int P5 = 479001599;
	constexpr unsigned int P6 = 2971215073;
	unsigned int mangled = y;
   
	mangled *= P4;
	mangled += seed;
	mangled ^= (mangled >> 8);
	mangled += P5;
	mangled ^= (mangled << 8);
	mangled *= P6;
	mangled ^= (mangled >> 8);
	return Squirrel1D(x + mangled, seed);
}
   
inline float SmoothNoise(float x, float y, uint32_t seed = 0) {
	// Returns smoothly intepolated value noise
	auto x_floor = floor(x);
	auto x_frac = x - x_floor;
	auto y_floor = floor(y);
	auto y_frac = y - y_floor;
   
	static const int scalar = 16777215; // 2^24 - 1
	static const float inv_scalar = 1.f / 16777215.f; // 2^24 - 1
   
	float n0 = (Squirrel2D(x_floor, y_floor, seed) & scalar) * inv_scalar;
	float n1 = (Squirrel2D(x_floor + 1, y_floor, seed) & scalar) * inv_scalar;
	float n2 = (Squirrel2D(x_floor, y_floor + 1, seed) & scalar) * inv_scalar;
	float n3 = (Squirrel2D(x_floor + 1, y_floor + 1, seed) & scalar) * inv_scalar;
   
	float Sx = SmoothStep(x_frac);
	float Sy = SmoothStep(y_frac);
   
	auto f0 = (1.f - Sx) * n0 + Sx * n1;
	auto f1 = (1.f - Sx) * n2 + Sx * n3;
	float g0 = (1.f - Sy) * f0 + Sy * f1;
   
	return g0;
}
   
// smooth noise with derivative info
inline Maths::Vec4 SmoothNoiseD1(float x, float y, uint32_t seed = 0) {
   
	auto x_floor = floor(x);
	auto x_frac = x - x_floor;
	auto y_floor = floor(y);
	auto y_frac = y - y_floor;
   
	static const int scalar = 16777215; // 2^24 - 1
	static const float inv_scalar = 1.f / 16777215.f; // 2^24 - 1
   
	float n0 = (Squirrel2D(x_floor, y_floor, seed) & scalar) * inv_scalar;
	float n1 = (Squirrel2D(x_floor + 1, y_floor, seed) & scalar) * inv_scalar;
	float n2 = (Squirrel2D(x_floor, y_floor + 1, seed) & scalar) * inv_scalar;
	float n3 = (Squirrel2D(x_floor + 1, y_floor + 1, seed) & scalar) * inv_scalar;
   
	// normal vector = (-dP/dx, -dp/dy, 1)
	float Sx = SmoothStep(x_frac);
	float Sy = SmoothStep(y_frac);
   
	auto f0 = (1.f - Sx) * n0 + Sx * n1;
	auto f1 = (1.f - Sx) * n2 + Sx * n3;
	float g0 = (1.f - Sy) * f0 + Sy * f1;
   
	float ddx = SmoothStepD1(x_frac) * (-n0 + n1 + (n0 - n1 - n2 + n3) * Sy);
	float ddy = SmoothStepD1(y_frac) * (-n0 + n2 + (n0 - n1 - n2 + n3) * Sx);
   
	return Maths::Vec4 (g0, ddx, ddy, 0.f);
}


inline Maths::Vec4 SimplexNoiseD1(float x, float y, uint32_t seed = 0) {
    static const float F = (sqrtf(3.f) - 1.f) / 2.f;
    static const float G = (3.f - sqrtf(3.f)) / 6.f;
    static const float scale = 70.f;

    float s = (x + y) * F;
    int32_t ix = (int32_t)floorf(x + s);
    int32_t iy = (int32_t)floorf(y + s);

    float t = (ix + iy) * G;
    float x0 = x - (ix - t);
    float y0 = y - (iy - t);

    int32_t ix1 = x0 > y0 ? 1 : 0;
    int32_t iy1 = x0 > y0 ? 0 : 1;

    float x1 = x0 - ix1 + G;
    float y1 = y0 - iy1 + G;
    float x2 = x0 - 1.f + 2.f * G;
    float y2 = y0 - 1.f + 2.f * G;

    auto Gradient = [&](int32_t gx, int32_t gy) -> Maths::Vec2 {
        static const float s = 1.f / sqrtf(2.f);
        static const float a = sinf(Maths::Pi / 8.f);
        static const float b = cosf(Maths::Pi / 8.f);
        static const Maths::Vec2 dirs[16] = {
            {  1.f,  0.f }, { -1.f,  0.f }, {  0.f,  1.f }, {  0.f, -1.f },
            {  s,    s   }, { -s,    s   }, {  s,   -s   }, { -s,   -s   },
            {  b,    a   }, { -b,    a   }, {  b,   -a   }, { -b,   -a   },
            {  a,    b   }, { -a,    b   }, {  a,   -b   }, { -a,   -b   },
        };
        return dirs[Squirrel2D(gx, gy, seed) & 15];
    };

    Maths::Vec2 g0 = Gradient(ix,       iy      );
    Maths::Vec2 g1 = Gradient(ix + ix1, iy + iy1);
    Maths::Vec2 g2 = Gradient(ix + 1,   iy + 1  );

    float n  = 0.f;
    float dx = 0.f;
    float dy = 0.f;

    auto Contribute = [&](float cx, float cy, Maths::Vec2 g) {
        float t = 0.5f - cx*cx - cy*cy;
        if (t < 0.f) return;
        float t2 = t * t;
        float t4 = t2 * t2;
        float dot = g.x * cx + g.y * cy;
        n  += t4 * dot;
        dx += -8.f * t2 * t * cx * dot + t4 * g.x;
        dy += -8.f * t2 * t * cy * dot + t4 * g.y;
    };

    Contribute(x0, y0, g0);
    Contribute(x1, y1, g1);
    Contribute(x2, y2, g2);

    n  = (n  * scale) * 0.5f + 0.5f;
    dx = (dx * scale) * 0.5f;
    dy = (dy * scale) * 0.5f;

    return Maths::Vec4(n, dx, dy, 0.f);
}

inline Maths::Vec4 PerlinNoiseD1(float x, float y, uint32_t seed = 0) {
    int32_t ix = (int32_t)floorf(x);
    int32_t iy = (int32_t)floorf(y);

    float fx = x - ix;
    float fy = y - iy;

    auto Gradient = [&](int32_t gx, int32_t gy) -> Maths::Vec2 {
        static const float s = 1.f / sqrtf(2.f);
        static const float a = sinf(Maths::Pi / 8.f);
        static const float b = cosf(Maths::Pi / 8.f);
        static const Maths::Vec2 dirs[16] = {
            {  1.f,  0.f }, { -1.f,  0.f }, {  0.f,  1.f }, {  0.f, -1.f },
            {  s,    s   }, { -s,    s   }, {  s,   -s   }, { -s,   -s   },
            {  b,    a   }, { -b,    a   }, {  b,   -a   }, { -b,   -a   },
            {  a,    b   }, { -a,    b   }, {  a,   -b   }, { -a,   -b   },
        };
        return dirs[Squirrel2D(gx, gy, seed) & 15];
    };

    Maths::Vec2 g00 = Gradient(ix,     iy    );
    Maths::Vec2 g10 = Gradient(ix + 1, iy    );
    Maths::Vec2 g01 = Gradient(ix,     iy + 1);
    Maths::Vec2 g11 = Gradient(ix + 1, iy + 1);

    float d00 = g00.x * fx         + g00.y * fy;
    float d10 = g10.x * (fx - 1.f) + g10.y * fy;
    float d01 = g01.x * fx         + g01.y * (fy - 1.f);
    float d11 = g11.x * (fx - 1.f) + g11.y * (fy - 1.f);

    float Sx  = SmoothStep(fx);
    float Sy  = SmoothStep(fy);
    float Sdx = SmoothStepD1(fx);
    float Sdy = SmoothStepD1(fy);

    float i0 = d00 + Sx * (d10 - d00);
    float i1 = d01 + Sx * (d11 - d01);
    float n  = i0  + Sy * (i1  - i0 );

    // d(i0)/dx = Sdx*(d10-d00) + Sx*(g10.x - g00.x)
    // d(i1)/dx = Sdx*(d11-d01) + Sx*(g11.x - g01.x)
    float di0dx = Sdx * (d10 - d00) + Sx * (g10.x - g00.x);
    float di1dx = Sdx * (d11 - d01) + Sx * (g11.x - g01.x);
    float dx = di0dx + Sy * (di1dx - di0dx);

    // d(i0)/dy = Sx*(g10.y - g00.y) + g00.y
    // d(i1)/dy = Sx*(g11.y - g01.y) + g01.y
    float di0dy = Sx * (g10.y - g00.y) + g00.y;
    float di1dy = Sx * (g11.y - g01.y) + g01.y;
    float dy = di0dy + Sy * (di1dy - di0dy) + Sdy * (i1 - i0);

    n  = n  * 0.5f + 0.5f;
    dx = dx * 0.5f;
    dy = dy * 0.5f;

    return Maths::Vec4(n, dx, dy, 0.f);
}

}