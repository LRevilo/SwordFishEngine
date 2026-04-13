#include "Maths.h"

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtx/quaternion.hpp>    

#include <cstring>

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

// ---------------------------------------------------------------------------
// ToGLM / FromGLM — reinterpret between Maths and GLM types, zero cost
// ---------------------------------------------------------------------------
namespace
{
    template<typename T> const glm::vec<2,T>& ToGLM(const Maths::TVec2<T>& v) { return reinterpret_cast<const glm::vec<2,T>&>(v); }
    template<typename T> const glm::vec<3,T>& ToGLM(const Maths::TVec3<T>& v) { return reinterpret_cast<const glm::vec<3,T>&>(v); }
    template<typename T> const glm::vec<4,T>& ToGLM(const Maths::TVec4<T>& v) { return reinterpret_cast<const glm::vec<4,T>&>(v); }

    template<typename T> Maths::TVec2<T> FromGLM(glm::vec<2,T> r) { return reinterpret_cast<Maths::TVec2<T>&>(r); }
    template<typename T> Maths::TVec3<T> FromGLM(glm::vec<3,T> r) { return reinterpret_cast<Maths::TVec3<T>&>(r); }
    template<typename T> Maths::TVec4<T> FromGLM(glm::vec<4,T> r) { return reinterpret_cast<Maths::TVec4<T>&>(r); }

    const glm::quat& ToGLM(const Maths::Quat& q) { return reinterpret_cast<const glm::quat&>(q); }
    const glm::mat4& ToGLM(const Maths::Mat4& m) { return reinterpret_cast<const glm::mat4&>(m); }
    Maths::Quat      FromGLM(glm::quat r)         { return reinterpret_cast<Maths::Quat&>(r); }
    Maths::Mat4      FromGLM(glm::mat4 r)         { return reinterpret_cast<Maths::Mat4&>(r); }
}

// ---------------------------------------------------------------------------
// Template function bodies
// ---------------------------------------------------------------------------
namespace Maths
{

template<typename T> TVec2<T> Add  (const TVec2<T>& a, const TVec2<T>& b) { return FromGLM(ToGLM(a) + ToGLM(b)); }
template<typename T> TVec2<T> Sub  (const TVec2<T>& a, const TVec2<T>& b) { return FromGLM(ToGLM(a) - ToGLM(b)); }
template<typename T> TVec2<T> Mul  (const TVec2<T>& a, const TVec2<T>& b) { return FromGLM(ToGLM(a) * ToGLM(b)); }
template<typename T> TVec2<T> Scale(const TVec2<T>& v, T s)               { return FromGLM(ToGLM(v) * s); }
template<typename T> TVec2<T> Div  (const TVec2<T>& v, T s)               { return FromGLM(ToGLM(v) / s); }
template<typename T> TVec2<T> Min  (const TVec2<T>& a, const TVec2<T>& b) { return FromGLM(glm::min(ToGLM(a), ToGLM(b))); }
template<typename T> TVec2<T> Max  (const TVec2<T>& a, const TVec2<T>& b) { return FromGLM(glm::max(ToGLM(a), ToGLM(b))); }
template<typename T> T        Dot  (const TVec2<T>& a, const TVec2<T>& b) { return a.x*b.x + a.y*b.y; }
template<>           float    Dot  (const TVec2<float>& a, const TVec2<float>& b) { return glm::dot(ToGLM(a), ToGLM(b)); }

TVec2<float> Lerp    (const TVec2<float>& a, const TVec2<float>& b, float t) { return FromGLM(glm::mix(ToGLM(a), ToGLM(b), t)); }
TVec2<float> Normalise(const TVec2<float>& v)                                 { return FromGLM(glm::normalize(ToGLM(v))); }
float        Length  (const TVec2<float>& v)                                  { return glm::length(ToGLM(v)); }
float        LengthSq(const TVec2<float>& v)                                  { return glm::dot(ToGLM(v), ToGLM(v)); }

template<typename T> TVec3<T> Add  (const TVec3<T>& a, const TVec3<T>& b) { return FromGLM(ToGLM(a) + ToGLM(b)); }
template<typename T> TVec3<T> Sub  (const TVec3<T>& a, const TVec3<T>& b) { return FromGLM(ToGLM(a) - ToGLM(b)); }
template<typename T> TVec3<T> Mul  (const TVec3<T>& a, const TVec3<T>& b) { return FromGLM(ToGLM(a) * ToGLM(b)); }
template<typename T> TVec3<T> Scale(const TVec3<T>& v, T s)               { return FromGLM(ToGLM(v) * s); }
template<typename T> TVec3<T> Div  (const TVec3<T>& v, T s)               { return FromGLM(ToGLM(v) / s); }
template<typename T> TVec3<T> Min  (const TVec3<T>& a, const TVec3<T>& b) { return FromGLM(glm::min(ToGLM(a), ToGLM(b))); }
template<typename T> TVec3<T> Max  (const TVec3<T>& a, const TVec3<T>& b) { return FromGLM(glm::max(ToGLM(a), ToGLM(b))); }
template<typename T> T        Dot  (const TVec3<T>& a, const TVec3<T>& b) { return a.x*b.x + a.y*b.y + a.z*b.z; }
template<>           float    Dot  (const TVec3<float>& a, const TVec3<float>& b) { return glm::dot(ToGLM(a), ToGLM(b)); }

TVec3<float> Lerp    (const TVec3<float>& a, const TVec3<float>& b, float t) { return FromGLM(glm::mix(ToGLM(a), ToGLM(b), t)); }
TVec3<float> Normalise(const TVec3<float>& v)                                 { return FromGLM(glm::normalize(ToGLM(v))); }
TVec3<float> Cross   (const TVec3<float>& a, const TVec3<float>& b)          { return FromGLM(glm::cross(ToGLM(a), ToGLM(b))); }
float        Length  (const TVec3<float>& v)                                  { return glm::length(ToGLM(v)); }
float        LengthSq(const TVec3<float>& v)                                  { return glm::dot(ToGLM(v), ToGLM(v)); }


template<typename T> TVec4<T> Add  (const TVec4<T>& a, const TVec4<T>& b) { return FromGLM(ToGLM(a) + ToGLM(b)); }
template<typename T> TVec4<T> Sub  (const TVec4<T>& a, const TVec4<T>& b) { return FromGLM(ToGLM(a) - ToGLM(b)); }
template<typename T> TVec4<T> Mul  (const TVec4<T>& a, const TVec4<T>& b) { return FromGLM(ToGLM(a) * ToGLM(b)); }
template<typename T> TVec4<T> Scale(const TVec4<T>& v, T s)               { return FromGLM(ToGLM(v) * s); }
template<typename T> TVec4<T> Div  (const TVec4<T>& v, T s)               { return FromGLM(ToGLM(v) / s); }
template<typename T> TVec4<T> Min  (const TVec4<T>& a, const TVec4<T>& b) { return FromGLM(glm::min(ToGLM(a), ToGLM(b))); }
template<typename T> TVec4<T> Max  (const TVec4<T>& a, const TVec4<T>& b) { return FromGLM(glm::max(ToGLM(a), ToGLM(b))); }
template<typename T> T        Dot  (const TVec4<T>& a, const TVec4<T>& b) { return a.x*b.x + a.y*b.y + a.z*b.z + a.w*b.w; }
template<>           float    Dot  (const TVec4<float>& a, const TVec4<float>& b) { return glm::dot(ToGLM(a), ToGLM(b)); }


TVec4<float> Lerp    (const TVec4<float>& a, const TVec4<float>& b, float t) { return FromGLM(glm::mix(ToGLM(a), ToGLM(b), t)); }
TVec4<float> Normalise(const TVec4<float>& v)                                 { return FromGLM(glm::normalize(ToGLM(v))); }
float        Length  (const TVec4<float>& v)                                  { return glm::length(ToGLM(v)); }
float        LengthSq(const TVec4<float>& v)                                  { return glm::dot(ToGLM(v), ToGLM(v)); }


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
Quat Multiply    (const Quat& a, const Quat& b)          { return FromGLM(ToGLM(a) * ToGLM(b)); }
Quat Normalise   (const Quat& q)                         { return FromGLM(glm::normalize(ToGLM(q))); }
Quat Slerp       (const Quat& a, const Quat& b, float t) { return FromGLM(glm::slerp(ToGLM(a), ToGLM(b), t)); }
Quat FromAxisAngle(const Vec3& axis, float angle)         { return FromGLM(glm::angleAxis(angle, ToGLM(axis))); }
Quat FromEuler   (const Vec3& euler)                     { return FromGLM(glm::quat(ToGLM(euler))); }
Vec3 Rotate      (const Quat& q, const Vec3& v)          { return FromGLM(glm::rotate(ToGLM(q), ToGLM(v))); }

Quat  Quat::operator* (const Quat& o) const { return Multiply(*this, o); }
Quat& Quat::operator*=(const Quat& o)       { *this = Multiply(*this, o); return *this; }
bool  Quat::operator==(const Quat& o) const { return x==o.x && y==o.y && z==o.z && w==o.w; }
bool  Quat::operator!=(const Quat& o) const { return !(*this == o); }


// ---------------------------------------------------------------------------
// Mat4
// ---------------------------------------------------------------------------
Mat4 Mat4::Identity()                                  { return FromGLM(glm::identity<glm::mat4>()); }
Mat4 Multiply      (const Mat4& a, const Mat4& b)      { return FromGLM(ToGLM(a) * ToGLM(b)); }
Mat4 Transpose     (const Mat4& m)                     { return FromGLM(glm::transpose(ToGLM(m))); }
Mat4 Inverse       (const Mat4& m)                     { return FromGLM(glm::inverse(ToGLM(m))); }
Mat4 Scale         (const Mat4& m, float s)            { return FromGLM(ToGLM(m) * s); }
Mat4 Translate     (const Vec3& t)                     { return FromGLM(glm::translate(glm::mat4(1.f), ToGLM(t))); }
Mat4 Rotate        (const Quat& q)                     { return FromGLM(glm::toMat4(ToGLM(q))); }
Mat4 Scale         (const Vec3& s)                     { return FromGLM(glm::scale(glm::mat4(1.f), ToGLM(s))); }
Vec3 TransformPoint(const Mat4& m, const Vec3& v)      { return FromGLM(glm::vec3(ToGLM(m) * glm::vec4(ToGLM(v), 1.f))); }
Vec3 TransformDirection(const Mat4& m, const Vec3& v)  { return FromGLM(glm::vec3(ToGLM(m) * glm::vec4(ToGLM(v), 0.f))); }
Vec4 Transform     (const Mat4& m, const Vec4& v)      { return FromGLM(ToGLM(m) * ToGLM(v)); }

Mat4 TRS(const Vec3& t, const Quat& r, const Vec3& s)
{
    return FromGLM(glm::translate(glm::mat4(1.f), ToGLM(t))
                 * glm::toMat4(ToGLM(r))
                 * glm::scale(glm::mat4(1.f), ToGLM(s)));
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

Mat4  Mat4::operator* (const Mat4& o)  const { return Multiply(*this, o); }
Vec4  Mat4::operator* (const Vec4& o)  const { return Transform(*this, o); }
Mat4& Mat4::operator*=(const Mat4& o)        { *this = Multiply(*this, o); return *this; }
bool  Mat4::operator==(const Mat4& o)  const { return memcmp(data, o.data, sizeof(data)) == 0; }
bool  Mat4::operator!=(const Mat4& o)  const { return !(*this == o); }

Mat4 operator*(float s, const Mat4& m) { return Scale(m, s); }
Mat4 operator*(const Mat4& m, float s) { return Scale(m, s); }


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
float Radians(float degrees)               { return glm::radians(degrees); }
float Degrees(float radians)               { return glm::degrees(radians); }

} // namespace Maths