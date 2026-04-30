#include "SF/Maths/Maths.h"

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtx/quaternion.hpp>
#include <glm/gtx/matrix_decompose.hpp>    

#include <immintrin.h>

#include <cstring>

namespace SF {

// ---------------------------------------------------------------------------
// Layout asserts
// ---------------------------------------------------------------------------
static_assert(sizeof(Maths::TVec2<float>)    == sizeof(glm::vec<2, float>));
static_assert(sizeof(Maths::TVec3<float>)    == sizeof(glm::vec<3, float>));
static_assert(sizeof(Maths::TVec4<float>)    == sizeof(glm::vec<4, float>));
static_assert(sizeof(Maths::TVec2<int32_t>)  == sizeof(glm::vec<2, int32_t>));
static_assert(sizeof(Maths::TVec3<int32_t>)  == sizeof(glm::vec<3, int32_t>));
static_assert(sizeof(Maths::TVec4<int32_t>)  == sizeof(glm::vec<4, int32_t>));
static_assert(sizeof(Maths::TVec2<uint32_t>) == sizeof(glm::vec<2, uint32_t>));
static_assert(sizeof(Maths::TVec3<uint32_t>) == sizeof(glm::vec<3, uint32_t>));
static_assert(sizeof(Maths::TVec4<uint32_t>) == sizeof(glm::vec<4, uint32_t>));
static_assert(sizeof(Maths::Quat)            == sizeof(glm::quat));
static_assert(sizeof(Maths::Mat4)            == sizeof(glm::mat4));
static_assert(sizeof(Maths::Mat3)            == sizeof(glm::mat3));
static_assert(sizeof(Maths::Mat2)            == sizeof(glm::mat2)); 

static_assert(alignof(Maths::Mat3)           == alignof(glm::mat3));


// ---------------------------------------------------------------------------
// ToGLM / FromGLM — reinterpret between Maths and GLM types, zero cost
// ---------------------------------------------------------------------------
namespace
{
    template<typename T> const glm::vec<2,T>& ToGLM(const Maths::TVec2<T>& v) { return reinterpret_cast<const glm::vec<2,T>&>(v); }
    template<typename T> const glm::vec<3,T>& ToGLM(const Maths::TVec3<T>& v) { return reinterpret_cast<const glm::vec<3,T>&>(v); }
    template<typename T> const glm::vec<4,T>& ToGLM(const Maths::TVec4<T>& v) { return reinterpret_cast<const glm::vec<4,T>&>(v); }

    template<typename T> const Maths::TVec2<T>& FromGLM(const glm::vec<2,T>& r) { return reinterpret_cast<const Maths::TVec2<T>&>(r); }
    template<typename T> const Maths::TVec3<T>& FromGLM(const glm::vec<3,T>& r) { return reinterpret_cast<const Maths::TVec3<T>&>(r); }
    template<typename T> const Maths::TVec4<T>& FromGLM(const glm::vec<4,T>& r) { return reinterpret_cast<const Maths::TVec4<T>&>(r); }

    const glm::quat& ToGLM(const Maths::Quat& q) { return reinterpret_cast<const glm::quat&>(q); }
    const glm::mat4& ToGLM(const Maths::Mat4& m) { return reinterpret_cast<const glm::mat4&>(m); }
    const glm::mat3& ToGLM(const Maths::Mat3& m) { return reinterpret_cast<const glm::mat3&>(m); }
    const glm::mat2& ToGLM(const Maths::Mat2& m) { return reinterpret_cast<const glm::mat2&>(m); }

    const Maths::Quat& FromGLM(const glm::quat& r) { return reinterpret_cast<const Maths::Quat&>(r); }
    const Maths::Mat4& FromGLM(const glm::mat4& r) { return reinterpret_cast<const Maths::Mat4&>(r); }
    const Maths::Mat3& FromGLM(const glm::mat3& r) { return reinterpret_cast<const Maths::Mat3&>(r); }
    const Maths::Mat2& FromGLM(const glm::mat2& r) { return reinterpret_cast<const Maths::Mat2&>(r); }
}

// ---------------------------------------------------------------------------
// Template function bodies
// ---------------------------------------------------------------------------
namespace Maths
{

template<typename T> TVec2<T> Add  (const TVec2<T>& a, const TVec2<T>& b)         { return FromGLM(ToGLM(a) + ToGLM(b)); }
template<typename T> TVec2<T> Sub  (const TVec2<T>& a, const TVec2<T>& b)         { return FromGLM(ToGLM(a) - ToGLM(b)); }
template<typename T> TVec2<T> Mul  (const TVec2<T>& a, const TVec2<T>& b)         { return FromGLM(ToGLM(a) * ToGLM(b)); }
template<typename T> TVec2<T> Scale(const TVec2<T>& v, T s)                       { return FromGLM(ToGLM(v) * s); }
template<typename T> TVec2<T> Div  (const TVec2<T>& v, T s)                       { return FromGLM(ToGLM(v) / s); }
template<typename T> TVec2<T> Min  (const TVec2<T>& a, const TVec2<T>& b)         { return FromGLM(glm::min(ToGLM(a), ToGLM(b))); }
template<typename T> TVec2<T> Max  (const TVec2<T>& a, const TVec2<T>& b)         { return FromGLM(glm::max(ToGLM(a), ToGLM(b))); }
template<typename T> T        Dot  (const TVec2<T>& a, const TVec2<T>& b)         { return a.x*b.x + a.y*b.y; }
template<>           float    Dot  (const TVec2<float>& a, const TVec2<float>& b) { return glm::dot(ToGLM(a), ToGLM(b)); }

TVec2<float> Lerp    (const TVec2<float>& a, const TVec2<float>& b, float t)  { return FromGLM(glm::mix(ToGLM(a), ToGLM(b), t)); }
TVec2<float> Normalise(const TVec2<float>& v)                                 { return FromGLM(glm::normalize(ToGLM(v))); }
TVec2<float> Floor(const TVec2<float>& v)                                     { return FromGLM(glm::floor(ToGLM(v))); }
float        Length  (const TVec2<float>& v)                                  { return glm::length(ToGLM(v)); }
float        LengthSq(const TVec2<float>& v)                                  { return glm::dot(ToGLM(v), ToGLM(v)); }
float        Distance  (const TVec2<float>& a, const TVec2<float>& b)         { return glm::distance(ToGLM(a), ToGLM(b)); }
float        DistanceSq(const TVec2<float>& a, const TVec2<float>& b)         { auto d = a - b; return d.x*d.x + d.y*d.y; }


template<typename T> TVec3<T> Add  (const TVec3<T>& a, const TVec3<T>& b)         { return FromGLM(ToGLM(a) + ToGLM(b)); }
template<typename T> TVec3<T> Sub  (const TVec3<T>& a, const TVec3<T>& b)         { return FromGLM(ToGLM(a) - ToGLM(b)); }
template<typename T> TVec3<T> Mul  (const TVec3<T>& a, const TVec3<T>& b)         { return FromGLM(ToGLM(a) * ToGLM(b)); }
template<typename T> TVec3<T> Scale(const TVec3<T>& v, T s)                       { return FromGLM(ToGLM(v) * s); }
template<typename T> TVec3<T> Div  (const TVec3<T>& v, T s)                       { return FromGLM(ToGLM(v) / s); }
template<typename T> TVec3<T> Min  (const TVec3<T>& a, const TVec3<T>& b)         { return FromGLM(glm::min(ToGLM(a), ToGLM(b))); }
template<typename T> TVec3<T> Max  (const TVec3<T>& a, const TVec3<T>& b)         { return FromGLM(glm::max(ToGLM(a), ToGLM(b))); }
template<typename T> T        Dot  (const TVec3<T>& a, const TVec3<T>& b)         { return a.x*b.x + a.y*b.y + a.z*b.z; }
template<>           float    Dot  (const TVec3<float>& a, const TVec3<float>& b) { return glm::dot(ToGLM(a), ToGLM(b)); }

//TVec3<float> Lerp    (const TVec3<float>& a, const TVec3<float>& b, float t)   { return FromGLM(glm::mix(ToGLM(a), ToGLM(b), t)); } 
TVec3<float> Lerp(const TVec3<float>& a, const TVec3<float>& b, float t)
{
    __m128 va   = _mm_set_ps(0.f, a.z, a.y, a.x);
    __m128 vb   = _mm_set_ps(0.f, b.z, b.y, b.x);
    __m128 vt   = _mm_set1_ps(t);
    __m128 r    = _mm_add_ps(va, _mm_mul_ps(_mm_sub_ps(vb, va), vt));

    TVec3<float> result;
    result.x = _mm_cvtss_f32(r);
    result.y = _mm_cvtss_f32(_mm_shuffle_ps(r, r, _MM_SHUFFLE(0,0,0,1)));
    result.z = _mm_cvtss_f32(_mm_shuffle_ps(r, r, _MM_SHUFFLE(0,0,0,2)));
    return result;
}

TVec3<float> Normalise(const TVec3<float>& v)                                  { return FromGLM(glm::normalize(ToGLM(v))); }
TVec3<float> Floor(const TVec3<float>& v)                                      { return FromGLM(glm::floor(ToGLM(v))); }
TVec3<float> Cross   (const TVec3<float>& a, const TVec3<float>& b)            { return FromGLM(glm::cross(ToGLM(a), ToGLM(b))); }
float        Length  (const TVec3<float>& v)                                   { return glm::length(ToGLM(v)); }
float        LengthSq(const TVec3<float>& v)                                   { return glm::dot(ToGLM(v), ToGLM(v)); }
float        Distance  (const TVec3<float>& a, const TVec3<float>& b)          { return glm::distance(ToGLM(a), ToGLM(b)); }
float        DistanceSq(const TVec3<float>& a, const TVec3<float>& b)          { auto d = a - b; return d.x*d.x + d.y*d.y + d.z*d.z; }


template<typename T> TVec4<T> Add  (const TVec4<T>& a, const TVec4<T>& b)         { return FromGLM(ToGLM(a) + ToGLM(b)); }
template<typename T> TVec4<T> Sub  (const TVec4<T>& a, const TVec4<T>& b)         { return FromGLM(ToGLM(a) - ToGLM(b)); }
template<typename T> TVec4<T> Mul  (const TVec4<T>& a, const TVec4<T>& b)         { return FromGLM(ToGLM(a) * ToGLM(b)); }
template<typename T> TVec4<T> Scale(const TVec4<T>& v, T s)                       { return FromGLM(ToGLM(v) * s); }
template<typename T> TVec4<T> Div  (const TVec4<T>& v, T s)                       { return FromGLM(ToGLM(v) / s); }
template<typename T> TVec4<T> Min  (const TVec4<T>& a, const TVec4<T>& b)         { return FromGLM(glm::min(ToGLM(a), ToGLM(b))); }
template<typename T> TVec4<T> Max  (const TVec4<T>& a, const TVec4<T>& b)         { return FromGLM(glm::max(ToGLM(a), ToGLM(b))); }
template<typename T> T        Dot  (const TVec4<T>& a, const TVec4<T>& b)         { return a.x*b.x + a.y*b.y + a.z*b.z + a.w*b.w; }
template<>           float    Dot  (const TVec4<float>& a, const TVec4<float>& b) { return glm::dot(ToGLM(a), ToGLM(b)); }


//TVec4<float> Lerp    (const TVec4<float>& a, const TVec4<float>& b, float t)  { return FromGLM(glm::mix(ToGLM(a), ToGLM(b), t)); }
TVec4<float> Lerp(const TVec4<float>& a, const TVec4<float>& b, float t)
{
    __m128 va = _mm_set_ps(a.w, a.z, a.y, a.x);
    __m128 vb = _mm_set_ps(b.w, b.z, b.y, b.x);
    __m128 vt = _mm_set1_ps(t);
    __m128 r  = _mm_add_ps(va, _mm_mul_ps(_mm_sub_ps(vb, va), vt));

    TVec4<float> result;
    result.x = _mm_cvtss_f32(r);
    result.y = _mm_cvtss_f32(_mm_shuffle_ps(r, r, _MM_SHUFFLE(0,0,0,1)));
    result.z = _mm_cvtss_f32(_mm_shuffle_ps(r, r, _MM_SHUFFLE(0,0,0,2)));
    result.w = _mm_cvtss_f32(_mm_shuffle_ps(r, r, _MM_SHUFFLE(0,0,0,3)));
    return result;
}
TVec4<float> Normalise(const TVec4<float>& v)                                 { return FromGLM(glm::normalize(ToGLM(v))); } 
TVec4<float> Floor(const TVec4<float>& v)                                     { return FromGLM(glm::floor(ToGLM(v))); }
float        Length  (const TVec4<float>& v)                                  { return glm::length(ToGLM(v)); }
float        LengthSq(const TVec4<float>& v)                                  { return glm::dot(ToGLM(v), ToGLM(v)); }
float        Distance  (const TVec4<float>& a, const TVec4<float>& b)         { return glm::distance(ToGLM(a), ToGLM(b)); }
float        DistanceSq(const TVec4<float>& a, const TVec4<float>& b)         { auto d = a - b; return d.x*d.x + d.y*d.y + d.z*d.z + d.w*d.w; }

// ---------------------------------------------------------------------------
// Explicit instantiation macro
// To add a new element type: INSTANTIATE_VEC(double)
// ---------------------------------------------------------------------------
#define INSTANTIATE_VEC(T)                                          \
    template struct TVec2<T>;                                       \
    template struct TVec3<T>;                                       \
    template struct TVec4<T>;                                       \
    template TVec2<T> Add  (const TVec2<T>&, const TVec2<T>&);     \
    template TVec2<T> Sub  (const TVec2<T>&, const TVec2<T>&);     \
    template TVec2<T> Mul  (const TVec2<T>&, const TVec2<T>&);     \
    template TVec2<T> Scale(const TVec2<T>&, T);                   \
    template TVec2<T> Div  (const TVec2<T>&, T);                   \
    template TVec2<T> Min  (const TVec2<T>&, const TVec2<T>&);     \
    template TVec2<T> Max  (const TVec2<T>&, const TVec2<T>&);     \
    template T        Dot  (const TVec2<T>&, const TVec2<T>&);     \
    template TVec3<T> Add  (const TVec3<T>&, const TVec3<T>&);     \
    template TVec3<T> Sub  (const TVec3<T>&, const TVec3<T>&);     \
    template TVec3<T> Mul  (const TVec3<T>&, const TVec3<T>&);     \
    template TVec3<T> Scale(const TVec3<T>&, T);                   \
    template TVec3<T> Div  (const TVec3<T>&, T);                   \
    template TVec3<T> Min  (const TVec3<T>&, const TVec3<T>&);     \
    template TVec3<T> Max  (const TVec3<T>&, const TVec3<T>&);     \
    template T        Dot  (const TVec3<T>&, const TVec3<T>&);     \
    template TVec4<T> Add  (const TVec4<T>&, const TVec4<T>&);     \
    template TVec4<T> Sub  (const TVec4<T>&, const TVec4<T>&);     \
    template TVec4<T> Mul  (const TVec4<T>&, const TVec4<T>&);     \
    template TVec4<T> Scale(const TVec4<T>&, T);                   \
    template TVec4<T> Div  (const TVec4<T>&, T);                   \
    template TVec4<T> Min  (const TVec4<T>&, const TVec4<T>&);     \
    template TVec4<T> Max  (const TVec4<T>&, const TVec4<T>&);     \
    template T        Dot  (const TVec4<T>&, const TVec4<T>&);

INSTANTIATE_VEC(float)
INSTANTIATE_VEC(int32_t)
INSTANTIATE_VEC(uint32_t)

#undef INSTANTIATE_VEC


// ---------------------------------------------------------------------------
// Quat
// ---------------------------------------------------------------------------
// Quat Multiply    (const Quat& a, const Quat& b)          { return FromGLM(ToGLM(a) * ToGLM(b)); } 
// Quat Multiply    (const Quat& a, const Quat& b) {
// 
//     float x = a.w*b.x + a.x*b.w + a.y*b.z - a.z*b.y;
//     float y = a.w*b.y - a.x*b.z + a.y*b.w + a.z*b.x;
//     float z = a.w*b.z + a.x*b.y - a.y*b.x + a.z*b.w;
//     float w = a.w*b.w - a.x*b.x - a.y*b.y - a.z*b.z;    
//     return Maths::Quat(x,y,z,w);
// }
Quat Multiply(const Quat& a, const Quat& b)
{
    __m128 qa = _mm_set_ps(a.w, a.z, a.y, a.x);
    __m128 qb = _mm_set_ps(b.w, b.z, b.y, b.x);

    __m128 r = _mm_add_ps(
        _mm_add_ps(
            _mm_mul_ps(_mm_set1_ps(a.w), qb),
            _mm_mul_ps(_mm_set1_ps(a.x), _mm_set_ps(-b.x,  b.y, -b.z,  b.w))
        ),
        _mm_add_ps(
            _mm_mul_ps(_mm_set1_ps(a.y), _mm_set_ps(-b.y,  b.x,  b.w, -b.z)),
            _mm_mul_ps(_mm_set1_ps(a.z), _mm_set_ps(-b.z,  b.w, -b.x,  b.y))
        )
    );

    Quat result;
    result.x = _mm_cvtss_f32(r);
    result.y = _mm_cvtss_f32(_mm_shuffle_ps(r, r, _MM_SHUFFLE(0,0,0,1)));
    result.z = _mm_cvtss_f32(_mm_shuffle_ps(r, r, _MM_SHUFFLE(0,0,0,2)));
    result.w = _mm_cvtss_f32(_mm_shuffle_ps(r, r, _MM_SHUFFLE(0,0,0,3)));
    return result;
}


Quat Normalise   (const Quat& q)                         { return FromGLM(glm::normalize(ToGLM(q))); }
Quat Slerp       (const Quat& a, const Quat& b, float t) { return FromGLM(glm::slerp(ToGLM(a), ToGLM(b), t)); } 
Quat Slerp_Fast(const Quat& a, const Quat& b, float t)
{
    float dot = a.x*b.x + a.y*b.y + a.z*b.z + a.w*b.w;

    __m128 qa = _mm_set_ps(a.w, a.z, a.y, a.x);
    __m128 qb = _mm_set_ps(b.w, b.z, b.y, b.x);

    // take shortest path
    if (dot < 0.f)
    {
        qb  = _mm_sub_ps(_mm_setzero_ps(), qb);
        dot = -dot;
    }

    // quaternions nearly identical, just lerp
    if (dot > 0.9995f)
    {
        __m128 r = _mm_add_ps(qa, _mm_mul_ps(_mm_sub_ps(qb, qa), _mm_set1_ps(t)));
        // normalize
        float nx = a.x, ny = a.y, nz = a.z, nw = a.w;
        float len = 1.f / sqrtf(nx*nx + ny*ny + nz*nz + nw*nw);
        r = _mm_mul_ps(r, _mm_set1_ps(len));

        Quat result;
        result.x = _mm_cvtss_f32(r);
        result.y = _mm_cvtss_f32(_mm_shuffle_ps(r, r, _MM_SHUFFLE(0,0,0,1)));
        result.z = _mm_cvtss_f32(_mm_shuffle_ps(r, r, _MM_SHUFFLE(0,0,0,2)));
        result.w = _mm_cvtss_f32(_mm_shuffle_ps(r, r, _MM_SHUFFLE(0,0,0,3)));
        return result;
    }

    float normTheta = 1.f - Arcsin_Fast_Normalised(dot);
    float sinTheta  = SinHalfPi_Fast(normTheta);
    
    float sa = SinHalfPi_Fast((1.f - t) * normTheta) / sinTheta;
    float sb = SinHalfPi_Fast(t         * normTheta)  / sinTheta;

    __m128 r = _mm_add_ps(_mm_mul_ps(qa, _mm_set1_ps(sa)),
                          _mm_mul_ps(qb, _mm_set1_ps(sb)));

    Quat result;
    result.x = _mm_cvtss_f32(r);
    result.y = _mm_cvtss_f32(_mm_shuffle_ps(r, r, _MM_SHUFFLE(0,0,0,1)));
    result.z = _mm_cvtss_f32(_mm_shuffle_ps(r, r, _MM_SHUFFLE(0,0,0,2)));
    result.w = _mm_cvtss_f32(_mm_shuffle_ps(r, r, _MM_SHUFFLE(0,0,0,3)));
    return result;
}
// Quat Slerp(const Quat& a, const Quat& b, float t)
// {
//     float dot = a.x*b.x + a.y*b.y + a.z*b.z + a.w*b.w;
// 
//     __m128 qa = _mm_set_ps(a.w, a.z, a.y, a.x);
//     __m128 qb = _mm_set_ps(b.w, b.z, b.y, b.x);
// 
//     // take shortest path
//     if (dot < 0.f)
//     {
//         qb  = _mm_sub_ps(_mm_setzero_ps(), qb);
//         dot = -dot;
//     }
// 
//     // quaternions nearly identical, just lerp
//     if (dot > 0.9995f)
//     {
//         __m128 r = _mm_add_ps(qa, _mm_mul_ps(_mm_sub_ps(qb, qa), _mm_set1_ps(t)));
//         // normalize
//         float nx = a.x, ny = a.y, nz = a.z, nw = a.w;
//         float len = 1.f / sqrtf(nx*nx + ny*ny + nz*nz + nw*nw);
//         r = _mm_mul_ps(r, _mm_set1_ps(len));
// 
//         Quat result;
//         result.x = _mm_cvtss_f32(r);
//         result.y = _mm_cvtss_f32(_mm_shuffle_ps(r, r, _MM_SHUFFLE(0,0,0,1)));
//         result.z = _mm_cvtss_f32(_mm_shuffle_ps(r, r, _MM_SHUFFLE(0,0,0,2)));
//         result.w = _mm_cvtss_f32(_mm_shuffle_ps(r, r, _MM_SHUFFLE(0,0,0,3)));
//         return result;
//     }
// 
//     float theta    = acosf(dot);
//     float sinTheta = sinf(theta);
//     float sa       = sinf((1.f - t) * theta) / sinTheta;
//     float sb       = sinf(t * theta)          / sinTheta;
// 
//     __m128 r = _mm_add_ps(_mm_mul_ps(qa, _mm_set1_ps(sa)),
//                           _mm_mul_ps(qb, _mm_set1_ps(sb)));
// 
//     Quat result;
//     result.x = _mm_cvtss_f32(r);
//     result.y = _mm_cvtss_f32(_mm_shuffle_ps(r, r, _MM_SHUFFLE(0,0,0,1)));
//     result.z = _mm_cvtss_f32(_mm_shuffle_ps(r, r, _MM_SHUFFLE(0,0,0,2)));
//     result.w = _mm_cvtss_f32(_mm_shuffle_ps(r, r, _MM_SHUFFLE(0,0,0,3)));
//     return result;
// }


Quat QuatFromAxisAngle(const Vec3& axis, float angle)    { return FromGLM(glm::angleAxis(angle, ToGLM(axis))); }
Quat QuatFromEuler   (const Vec3& euler)                 { return FromGLM(glm::quat(ToGLM(euler))); }
Vec3 QuatToEulerAngles(const Quat& q)                    { return FromGLM(glm::eulerAngles(ToGLM(q))); }
Vec3 Rotate      (const Quat& q, const Vec3& v)          { return FromGLM(glm::rotate(ToGLM(q), ToGLM(v))); } 


Quat  Quat::operator* (const Quat& o) const { return Multiply(*this, o); }
Quat& Quat::operator*=(const Quat& o)       { *this = Multiply(*this, o); return *this; }
bool  Quat::operator==(const Quat& o) const { return x==o.x && y==o.y && z==o.z && w==o.w; }
bool  Quat::operator!=(const Quat& o) const { return !(*this == o); }


// ---------------------------------------------------------------------------
// Mat4
// ---------------------------------------------------------------------------
Mat4 Mat4::Identity()                                  { return FromGLM(glm::identity<glm::mat4>()); }

// Mat4 Multiply      (const Mat4& a, const Mat4& b)      { return FromGLM(ToGLM(a) * ToGLM(b)); } 
// Basic 
//Mat4 Multiply(const Mat4& a, const Mat4& b)
//{
//    Mat4 result;
//
//    __m128 a0 = _mm_load_ps(&a.data[0]);
//    __m128 a1 = _mm_load_ps(&a.data[4]);
//    __m128 a2 = _mm_load_ps(&a.data[8]);
//    __m128 a3 = _mm_load_ps(&a.data[12]);
//
//    for (int i = 0; i < 4; i++)
//    {
//        __m128 r = _mm_add_ps(
//            _mm_add_ps(_mm_mul_ps(a0, _mm_set1_ps(b.data[i*4 + 0])),
//                       _mm_mul_ps(a1, _mm_set1_ps(b.data[i*4 + 1]))),
//            _mm_add_ps(_mm_mul_ps(a2, _mm_set1_ps(b.data[i*4 + 2])),
//                       _mm_mul_ps(a3, _mm_set1_ps(b.data[i*4 + 3])))
//        );
//        _mm_store_ps(&result.data[i*4], r);
//    }
//
//    return result;
//}

// fuse multiply add
Mat4 Multiply(const Mat4& a, const Mat4& b)
{
    Mat4 result;
    __m128 a0 = _mm_load_ps(&a.data[0]);
    __m128 a1 = _mm_load_ps(&a.data[4]);
    __m128 a2 = _mm_load_ps(&a.data[8]);
    __m128 a3 = _mm_load_ps(&a.data[12]);

    for (int i = 0; i < 4; i++)
    {
        __m128 b0 = _mm_set1_ps(b.data[i*4 + 0]);
        __m128 b1 = _mm_set1_ps(b.data[i*4 + 1]);
        __m128 b2 = _mm_set1_ps(b.data[i*4 + 2]);
        __m128 b3 = _mm_set1_ps(b.data[i*4 + 3]);

        __m128 r = _mm_fmadd_ps(a0, b0,
                   _mm_fmadd_ps(a1, b1,
                   _mm_fmadd_ps(a2, b2,
                   _mm_mul_ps  (a3, b3))));

        _mm_store_ps(&result.data[i*4], r);
    }
    return result;
} 




Mat4 Transpose     (const Mat4& m)                     { return FromGLM(glm::transpose(ToGLM(m))); }
Mat4 Inverse       (const Mat4& m)                     { return FromGLM(glm::inverse(ToGLM(m))); }
//Mat4 Scale         (const Mat4& m, float s)            { return FromGLM(ToGLM(m) * s); }
Mat4 Scale(const Mat4& m, float s)
{
    Mat4 result;
    __m128 scalar = _mm_set1_ps(s);
    _mm_store_ps(&result.data[0],  _mm_mul_ps(_mm_load_ps(&m.data[0]),  scalar));
    _mm_store_ps(&result.data[4],  _mm_mul_ps(_mm_load_ps(&m.data[4]),  scalar));
    _mm_store_ps(&result.data[8],  _mm_mul_ps(_mm_load_ps(&m.data[8]),  scalar));
    _mm_store_ps(&result.data[12], _mm_mul_ps(_mm_load_ps(&m.data[12]), scalar));
    return result;
}

Mat4 Translate     (const Vec3& t)                     { return FromGLM(glm::translate(glm::mat4(1.f), ToGLM(t))); }
Mat4 Translate     (const Mat4& m, const Vec3& t)      { return FromGLM(glm::translate(ToGLM(m), ToGLM(t))); }    

Mat4 Rotate        (const Quat& q)                     { return FromGLM(glm::toMat4(ToGLM(q))); }
Mat4 Rotate        (const Mat4& m, float angle, const Vec3& axis) { return FromGLM(glm::rotate(ToGLM(m), angle, ToGLM(axis))); }   

Mat4 Scale         (const Vec3& s)                     { return FromGLM(glm::scale(glm::mat4(1.f), ToGLM(s))); }
Vec3 TransformPoint(const Mat4& m, const Vec3& v)      { return FromGLM(glm::vec3(ToGLM(m) * glm::vec4(ToGLM(v), 1.f))); }
Vec3 TransformDirection(const Mat4& m, const Vec3& v)  { return FromGLM(glm::vec3(ToGLM(m) * glm::vec4(ToGLM(v), 0.f))); } 

Vec4 Transform     (const Mat4& m, const Vec4& v)      { return FromGLM(ToGLM(m) * ToGLM(v)); }

// Mat4 TRS(const Vec3& t, const Quat& r, const Vec3& s)
// {
//     return FromGLM(glm::translate(glm::mat4(1.f), ToGLM(t))
//                  * glm::toMat4(ToGLM(r))
//                  * glm::scale(glm::mat4(1.f), ToGLM(s)));
// } 

Mat4 Mat4FromTRS(const Vec3& t, const Quat& r, const Vec3& s)
{
    float x = r.x, y = r.y, z = r.z, w = r.w;

    float x2 = x + x,       y2 = y + y,         z2 = z + z;  

    float xx = x * x2,      xy = x * y2,        xz = x * z2;
    float yy = y * y2,      yz = y * z2,        zz = z * z2;
    float wx = w * x2,      wy = w * y2,        wz = w * z2;

    Mat4 result;
    _mm_store_ps(&result.data[0],  _mm_mul_ps(_mm_set_ps(0.f, xz - wy, xy + wz, 1.f - (yy + zz)), _mm_set1_ps(s.x)));
    _mm_store_ps(&result.data[4],  _mm_mul_ps(_mm_set_ps(0.f, yz + wx, 1.f - (xx + zz), xy - wz), _mm_set1_ps(s.y)));
    _mm_store_ps(&result.data[8],  _mm_mul_ps(_mm_set_ps(0.f, 1.f - (xx + yy), yz - wx, xz + wy), _mm_set1_ps(s.z)));
    _mm_store_ps(&result.data[12], _mm_set_ps(1.f, t.z, t.y, t.x));
    return result;
}


Mat4 LookAt(const Vec3& eye, const Vec3& center, const Vec3& up)
{
    return FromGLM(glm::lookAt(ToGLM(eye), ToGLM(center), ToGLM(up)));
}
Mat4 Perspective(float fov, float aspect, float near, float far)
{
    return FromGLM(glm::perspective(fov, aspect, near, far));
}
Mat4 Orthographic(float left, float right, float bottom, float top, float near, float far)
{
    return FromGLM(glm::ortho(left, right, bottom, top, near, far));
}
void Decompose(const Mat4& m, Vec3& translation, Quat& rotation, Vec3& scale, Vec3& skew, Vec4& perspective)
{
    glm::vec3 t, s, sk;
    glm::vec4 persp;
    glm::quat r;
    glm::decompose(ToGLM(m), s, r, t, sk, persp);
    translation = FromGLM(t);
    rotation    = FromGLM(r);
    scale       = FromGLM(s);
    skew        = FromGLM(sk);
    perspective = FromGLM(persp);
}

Mat4  Mat4::operator* (const Mat4& o)  const { return Multiply(*this, o); }
Vec4  Mat4::operator* (const Vec4& o)  const { return Transform(*this, o); }
Mat4& Mat4::operator*=(const Mat4& o)        { *this = Multiply(*this, o); return *this; }
bool  Mat4::operator==(const Mat4& o)  const { return memcmp(data, o.data, sizeof(data)) == 0; }
bool  Mat4::operator!=(const Mat4& o)  const { return !(*this == o); }

Mat4 operator*(float s, const Mat4& m) { return Scale(m, s); }
Mat4 operator*(const Mat4& m, float s) { return Scale(m, s); }




// ---------------------------------------------------------------------------
// Mat4
// ---------------------------------------------------------------------------



Mat4x3 Multiply(const Mat4x3& a, const Mat4x3& b)
{
    Mat4x3 r;

    // load a's columns
    __m128 a0 = _mm_set_ps(0.f, a.data[2],  a.data[1],  a.data[0]);
    __m128 a1 = _mm_set_ps(0.f, a.data[5],  a.data[4],  a.data[3]);
    __m128 a2 = _mm_set_ps(0.f, a.data[8],  a.data[7],  a.data[6]);
    __m128 a3 = _mm_set_ps(0.f, a.data[11], a.data[10], a.data[9]);

    // process first 3 columns of b (last row implicit 0)
    for (int i = 0; i < 3; i++)
    {
        __m128 b0 = _mm_set1_ps(b.data[i*3 + 0]);
        __m128 b1 = _mm_set1_ps(b.data[i*3 + 1]);
        __m128 b2 = _mm_set1_ps(b.data[i*3 + 2]);

        __m128 res = _mm_fmadd_ps(a0, b0,
                     _mm_fmadd_ps(a1, b1,
                     _mm_mul_ps  (a2, b2)));

        r.data[i*3 + 0] = _mm_cvtss_f32(res);
        r.data[i*3 + 1] = _mm_cvtss_f32(_mm_shuffle_ps(res, res, _MM_SHUFFLE(0,0,0,1)));
        r.data[i*3 + 2] = _mm_cvtss_f32(_mm_shuffle_ps(res, res, _MM_SHUFFLE(0,0,0,2)));
    }

    // last column of b has implicit w=1, so add a3
    __m128 b0 = _mm_set1_ps(b.data[9]);
    __m128 b1 = _mm_set1_ps(b.data[10]);
    __m128 b2 = _mm_set1_ps(b.data[11]);

    __m128 res = _mm_fmadd_ps(a0, b0,
                 _mm_fmadd_ps(a1, b1,
                 _mm_fmadd_ps(a2, b2,
                 a3)));

    r.data[9]  = _mm_cvtss_f32(res);
    r.data[10] = _mm_cvtss_f32(_mm_shuffle_ps(res, res, _MM_SHUFFLE(0,0,0,1)));
    r.data[11] = _mm_cvtss_f32(_mm_shuffle_ps(res, res, _MM_SHUFFLE(0,0,0,2)));

    return r;
}

Vec3 TransformPoint(const Mat4x3& m, const Vec3& v)
{
    __m128 a0 = _mm_set_ps(0.f, m.data[2],  m.data[1],  m.data[0]);
    __m128 a1 = _mm_set_ps(0.f, m.data[5],  m.data[4],  m.data[3]);
    __m128 a2 = _mm_set_ps(0.f, m.data[8],  m.data[7],  m.data[6]);
    __m128 a3 = _mm_set_ps(0.f, m.data[11], m.data[10], m.data[9]);

    __m128 res = _mm_fmadd_ps(a0, _mm_set1_ps(v.x),
                 _mm_fmadd_ps(a1, _mm_set1_ps(v.y),
                 _mm_fmadd_ps(a2, _mm_set1_ps(v.z),
                 a3)));

    Vec3 result;
    result.x = _mm_cvtss_f32(res);
    result.y = _mm_cvtss_f32(_mm_shuffle_ps(res, res, _MM_SHUFFLE(0,0,0,1)));
    result.z = _mm_cvtss_f32(_mm_shuffle_ps(res, res, _MM_SHUFFLE(0,0,0,2)));
    return result;
}

Vec3 TransformDirection(const Mat4x3& m, const Vec3& v)
{
    __m128 a0 = _mm_set_ps(0.f, m.data[2], m.data[1], m.data[0]);
    __m128 a1 = _mm_set_ps(0.f, m.data[5], m.data[4], m.data[3]);
    __m128 a2 = _mm_set_ps(0.f, m.data[8], m.data[7], m.data[6]);

    __m128 res = _mm_fmadd_ps(a0, _mm_set1_ps(v.x),
                 _mm_fmadd_ps(a1, _mm_set1_ps(v.y),
                 _mm_mul_ps  (a2, _mm_set1_ps(v.z))));

    Vec3 result;
    result.x = _mm_cvtss_f32(res);
    result.y = _mm_cvtss_f32(_mm_shuffle_ps(res, res, _MM_SHUFFLE(0,0,0,1)));
    result.z = _mm_cvtss_f32(_mm_shuffle_ps(res, res, _MM_SHUFFLE(0,0,0,2)));
    return result;
}

Mat4x3 Mat4x3FromTRS(const Vec3& t, const Quat& r, const Vec3& s)
{
    float x = r.x, y = r.y, z = r.z, w = r.w;
    float x2 = x+x, y2 = y+y, z2 = z+z;
    float xx = x*x2, xy = x*y2, xz = x*z2;
    float yy = y*y2, yz = y*z2, zz = z*z2;
    float wx = w*x2, wy = w*y2, wz = w*z2;

    Mat4x3 result;
    _mm_storeu_ps(&result.data[0], _mm_mul_ps(_mm_set_ps(0.f, xz-wy, xy+wz, 1.f-(yy+zz)), _mm_set1_ps(s.x)));
    _mm_storeu_ps(&result.data[3], _mm_mul_ps(_mm_set_ps(0.f, yz+wx, 1.f-(xx+zz), xy-wz), _mm_set1_ps(s.y)));
    _mm_storeu_ps(&result.data[6], _mm_mul_ps(_mm_set_ps(0.f, 1.f-(xx+yy), yz-wx, xz+wy), _mm_set1_ps(s.z)));
    result.data[9]  = t.x;
    result.data[10] = t.y;
    result.data[11] = t.z;
    return result;
}

Mat4x3 Mat4x3::FromMat4(const Mat4& m)
{
    Mat4x3 r;
    __m128 col0 = _mm_load_ps(&m.data[0]);
    __m128 col1 = _mm_load_ps(&m.data[4]);
    __m128 col2 = _mm_load_ps(&m.data[8]);
    __m128 col3 = _mm_load_ps(&m.data[12]);

    _mm_storeu_ps(&r.data[0], col0); // stores 4 floats, 4th is discarded (overlaps)
    _mm_storeu_ps(&r.data[3], col1);
    _mm_storeu_ps(&r.data[6], col2);
    r.data[9]  = m.data[12];
    r.data[10] = m.data[13];
    r.data[11] = m.data[14];
    return r;
} 

Mat4 Mat4x3::ToMat4() const
{
    Mat4 m;
    _mm_store_ps(&m.data[0],  _mm_set_ps(0.f, data[2],  data[1],  data[0]));
    _mm_store_ps(&m.data[4],  _mm_set_ps(0.f, data[5],  data[4],  data[3]));
    _mm_store_ps(&m.data[8],  _mm_set_ps(0.f, data[8],  data[7],  data[6]));
    _mm_store_ps(&m.data[12], _mm_set_ps(1.f, data[11], data[10], data[9]));
    return m;
}


// ---------------------------------------------------------------------------
// Mat3
// ---------------------------------------------------------------------------
Mat3 Mat3::Identity()                        { return FromGLM(glm::identity<glm::mat3>()); }
Mat3::Mat3(const Mat4& m)                    { *this = FromGLM(glm::mat3(ToGLM(m))); }
Mat3 Multiply  (const Mat3& a, const Mat3& b){ return FromGLM(ToGLM(a) * ToGLM(b)); }
Mat3 Transpose (const Mat3& m)               { return FromGLM(glm::transpose(ToGLM(m))); }
Mat3 Inverse   (const Mat3& m)               { return FromGLM(glm::inverse(ToGLM(m))); }
Vec3 Transform (const Mat3& m, const Vec3& v){ return FromGLM(ToGLM(m) * ToGLM(v)); }

Mat3  Mat3::operator* (const Mat3& o)  const { return Multiply(*this, o); }
Vec3  Mat3::operator* (const Vec3& v)  const { return Transform(*this, v); }
Mat3& Mat3::operator*=(const Mat3& o)        { *this = Multiply(*this, o); return *this; }
bool  Mat3::operator==(const Mat3& o)  const { return memcmp(data, o.data, sizeof(data)) == 0; }
bool  Mat3::operator!=(const Mat3& o)  const { return !(*this == o); }


// ---------------------------------------------------------------------------
// Mat2
// ---------------------------------------------------------------------------
Mat2 Mat2::Identity()                        { return FromGLM(glm::identity<glm::mat2>()); }
Mat2 Multiply  (const Mat2& a, const Mat2& b){ return FromGLM(ToGLM(a) * ToGLM(b)); }
Mat2 Transpose (const Mat2& m)               { return FromGLM(glm::transpose(ToGLM(m))); }
Mat2 Inverse   (const Mat2& m)               { return FromGLM(glm::inverse(ToGLM(m))); }
Vec2 Transform (const Mat2& m, const Vec2& v){ return FromGLM(ToGLM(m) * ToGLM(v)); }

Mat2  Mat2::operator* (const Mat2& o)  const { return Multiply(*this, o); }
Vec2  Mat2::operator* (const Vec2& v)  const { return Transform(*this, v); }
Mat2& Mat2::operator*=(const Mat2& o)        { *this = Multiply(*this, o); return *this; }
bool  Mat2::operator==(const Mat2& o)  const { return memcmp(data, o.data, sizeof(data)) == 0; }
bool  Mat2::operator!=(const Mat2& o)  const { return !(*this == o); }




// ---------------------------------------------------------------------------
// Scalar
// ---------------------------------------------------------------------------
float Lerp   (float a, float b, float t)   { return glm::mix(a, b, t); }
float Clamp  (float v, float mn, float mx) { return glm::clamp(v, mn, mx); }
float Min    (float a, float b)            { return glm::min(a, b); }
float Max    (float a, float b)            { return glm::max(a, b); }
float Abs    (float v)                     { return glm::abs(v); }
float Sqrt   (float v)                     { return glm::sqrt(v); }
float Sin    (float v)                     { return glm::sin(v); }
float Cos    (float v)                     { return glm::cos(v); }
float Tan    (float v)                     { return glm::tan(v); }  



int32_t Abs(int32_t v)                     { return v < 0 ? -v : v; }
int32_t Min(int32_t a, int32_t b)          { return a < b ? a : b; }
int32_t Max(int32_t a, int32_t b)          { return a > b ? a : b; }

uint32_t Abs(uint32_t v)                   { return v < 0 ? -v : v; }
uint32_t Min(uint32_t a, uint32_t b)       { return a < b ? a : b; }
uint32_t Max(uint32_t a, uint32_t b)       { return a > b ? a : b; }

float Radians(float degrees)               { return glm::radians(degrees); }
Vec3 Radians(const Vec3& v)                { return FromGLM(glm::radians(ToGLM(v))); }

float Degrees(float radians)               { return glm::degrees(radians); }
Vec3 Degrees(const Vec3& v)                { return FromGLM(glm::degrees(ToGLM(v))); }


// Handbook of Mathematical Functions
// M. Abramowitz and I.A. Stegun, Ed.

float Arcsin_Fast(float x) {
  float negate = float(x < 0);
  x = abs(x);
  float ret = -0.0187293;
  ret *= x;
  ret += 0.0742610;
  ret *= x;
  ret -= 0.2121144;
  ret *= x;
  ret += 1.5707288;
  ret = 3.14159265358979*0.5 - sqrt(1.0 - x)*ret;
  return ret - 2 * negate * ret;
}     

float Arccos_Fast(float x)
{
    return 3.14159265358979*0.5 - Arcsin_Fast(x);
}

float Arcsin_Fast_Normalised(float x) {
  float sign = (float)((x>=0.f) - (x<=0.f));  
  x = fabs(x);
  float ret = -0.0187293;
  ret *= x;
  ret += 0.0742610;
  ret *= x;
  ret -= 0.2121144;
  ret *= x;
  ret += 1.5707288;

  return (1.f - (2.f/Pi)*sqrt(1.0 - x)*ret)*sign;
}   

float SinHalfPi_Fast(float x) {
    float x2 = x*x;
    float ret = -0.004284352588;
    ret *= x2;
    ret += 0.07935067784;
    ret *= x2;
    ret += -0.6458482979;
    ret *= x2;
    ret += 1.570781972;
    ret *= x;
    return ret;
}

} // namespace Maths

} // namespace SF
