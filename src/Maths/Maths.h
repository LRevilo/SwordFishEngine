#pragma once
#include <cstdint>
#include <type_traits>


#define SWZ2(T, a, b)       TVec2<T> a##b()    const { return { a, b }; }
#define SWZ3(T, a, b, c)    TVec3<T> a##b##c() const { return { a, b, c }; }
#define SWZ4(T, a, b, c, d) TVec4<T> a##b##c##d() const { return { a, b, c, d }; }

namespace Maths
{

template<typename T> struct TVec2;
template<typename T> struct TVec3;
template<typename T> struct TVec4;
struct Quat;
struct Mat4;


// ---------------------------------------------------------------------------
// TVec2
// ---------------------------------------------------------------------------
template<typename T>
struct TVec2
{
    T x{}, y{};

    TVec2() = default;
    TVec2(T x, T y) : x(x), y(y) {}
    explicit TVec2(T v) : x(v), y(v) {}

    TVec2  operator+ (const TVec2& o) const { return Add(*this, o); }
    TVec2  operator- (const TVec2& o) const { return Sub(*this, o); }
    TVec2  operator* (const TVec2& o) const { return Mul(*this, o); }
    TVec2  operator* (T s)            const { return Scale(*this, s); }
    TVec2  operator/ (T s)            const { return Div(*this, s); }
    TVec2& operator+=(const TVec2& o)       { *this = Add(*this, o);   return *this; }
    TVec2& operator-=(const TVec2& o)       { *this = Sub(*this, o);   return *this; }
    TVec2& operator*=(const TVec2& o)       { *this = Mul(*this, o);   return *this; }
    TVec2& operator*=(T s)                  { *this = Scale(*this, s); return *this; }
    TVec2& operator/=(T s)                  { *this = Div(*this, s);   return *this; }
    bool   operator==(const TVec2& o) const { return x == o.x && y == o.y; }
    bool   operator!=(const TVec2& o) const { return !(*this == o); }

    SWZ2(T, x, y)
    SWZ2(T, y, x)
};

template<typename T> TVec2<T> operator*(T s, const TVec2<T>& v) { return Scale(v, s); }

template<typename T> TVec2<T> Add  (const TVec2<T>& a, const TVec2<T>& b);
template<typename T> TVec2<T> Sub  (const TVec2<T>& a, const TVec2<T>& b);
template<typename T> TVec2<T> Mul  (const TVec2<T>& a, const TVec2<T>& b);
template<typename T> TVec2<T> Scale(const TVec2<T>& v, T s);
template<typename T> TVec2<T> Div  (const TVec2<T>& v, T s);
template<typename T> TVec2<T> Min  (const TVec2<T>& a, const TVec2<T>& b);
template<typename T> TVec2<T> Max  (const TVec2<T>& a, const TVec2<T>& b);
template<typename T> T        Dot  (const TVec2<T>& a, const TVec2<T>& b);

TVec2<float> Lerp    (const TVec2<float>& a, const TVec2<float>& b, float t);
TVec2<float> Normalise(const TVec2<float>& v);
float        Length  (const TVec2<float>& v);
float        LengthSq(const TVec2<float>& v);


// ---------------------------------------------------------------------------
// TVec3
// ---------------------------------------------------------------------------
template<typename T>
struct TVec3
{
    T x{}, y{}, z{};

    TVec3() = default;
    TVec3(T x, T y, T z) : x(x), y(y), z(z) {}
    explicit TVec3(T v) : x(v), y(v), z(v) {}
    TVec3(const TVec2<T>& v, T z) : x(v.x), y(v.y), z(z) {}
    TVec3(T x, const TVec2<T>& v) : x(x), y(v.x), z(v.y) {}

    TVec3  operator+ (const TVec3& o) const { return Add(*this, o); }
    TVec3  operator- (const TVec3& o) const { return Sub(*this, o); }
    TVec3  operator* (const TVec3& o) const { return Mul(*this, o); }
    TVec3  operator* (T s)            const { return Scale(*this, s); }
    TVec3  operator/ (T s)            const { return Div(*this, s); }
    TVec3& operator+=(const TVec3& o)       { *this = Add(*this, o);   return *this; }
    TVec3& operator-=(const TVec3& o)       { *this = Sub(*this, o);   return *this; }
    TVec3& operator*=(const TVec3& o)       { *this = Mul(*this, o);   return *this; }
    TVec3& operator*=(T s)                  { *this = Scale(*this, s); return *this; }
    TVec3& operator/=(T s)                  { *this = Div(*this, s);   return *this; }
    bool   operator==(const TVec3& o) const { return x == o.x && y == o.y && z == o.z; }
    bool   operator!=(const TVec3& o) const { return !(*this == o); }

    template<typename U = T>
    TVec3 operator^(const TVec3& o) const requires std::is_same_v<U, float>
    { return Cross(*this, o); }
    
    template<typename U = T>
    TVec3& operator^=(const TVec3& o) requires std::is_same_v<U, float>
    { *this = Cross(*this, o); return *this; }

    
    SWZ2(T, x, y)  SWZ2(T, x, z)  SWZ2(T, y, z)
    SWZ2(T, y, x)  SWZ2(T, z, x)  SWZ2(T, z, y)
    SWZ3(T, x, y, z)  SWZ3(T, x, z, y)
    SWZ3(T, y, x, z)  SWZ3(T, y, z, x)
    SWZ3(T, z, x, y)  SWZ3(T, z, y, x)
};

template<typename T> TVec3<T> operator*(T s, const TVec3<T>& v) { return Scale(v, s); }

template<typename T> TVec3<T> Add  (const TVec3<T>& a, const TVec3<T>& b);
template<typename T> TVec3<T> Sub  (const TVec3<T>& a, const TVec3<T>& b);
template<typename T> TVec3<T> Mul  (const TVec3<T>& a, const TVec3<T>& b);
template<typename T> TVec3<T> Scale(const TVec3<T>& v, T s);
template<typename T> TVec3<T> Div  (const TVec3<T>& v, T s);
template<typename T> TVec3<T> Min  (const TVec3<T>& a, const TVec3<T>& b);
template<typename T> TVec3<T> Max  (const TVec3<T>& a, const TVec3<T>& b);
template<typename T> T        Dot  (const TVec3<T>& a, const TVec3<T>& b);

TVec3<float> Lerp    (const TVec3<float>& a, const TVec3<float>& b, float t);
TVec3<float> Normalise(const TVec3<float>& v);
TVec3<float> Cross   (const TVec3<float>& a, const TVec3<float>& b);
float        Length  (const TVec3<float>& v);
float        LengthSq(const TVec3<float>& v);



// ---------------------------------------------------------------------------
// TVec4
// ---------------------------------------------------------------------------
template<typename T>
struct TVec4
{
    T x{}, y{}, z{}, w{};

    TVec4() = default;
    TVec4(T x, T y, T z, T w) : x(x), y(y), z(z), w(w) {}
    explicit TVec4(T v) : x(v), y(v), z(v), w(v) {}
    TVec4(const TVec2<T>& v, T z, T w)          : x(v.x), y(v.y), z(z),   w(w)   {}
    TVec4(T x, const TVec2<T>& v, T w)          : x(x),   y(v.x), z(v.y), w(w)   {}
    TVec4(T x, T y, const TVec2<T>& v)          : x(x),   y(y),   z(v.x), w(v.y) {}
    TVec4(const TVec3<T>& v, T w)               : x(v.x), y(v.y), z(v.z), w(w)   {}
    TVec4(T x, const TVec3<T>& v)               : x(x),   y(v.x), z(v.y), w(v.z) {}
    TVec4(const TVec2<T>& a, const TVec2<T>& b) : x(a.x), y(a.y), z(b.x), w(b.y) {}

    TVec4  operator+ (const TVec4& o) const { return Add(*this, o); }
    TVec4  operator- (const TVec4& o) const { return Sub(*this, o); }
    TVec4  operator* (const TVec4& o) const { return Mul(*this, o); }
    TVec4  operator* (T s)            const { return Scale(*this, s); }
    TVec4  operator/ (T s)            const { return Div(*this, s); }
    TVec4& operator+=(const TVec4& o)       { *this = Add(*this, o);   return *this; }
    TVec4& operator-=(const TVec4& o)       { *this = Sub(*this, o);   return *this; }
    TVec4& operator*=(const TVec4& o)       { *this = Mul(*this, o);   return *this; }
    TVec4& operator*=(T s)                  { *this = Scale(*this, s); return *this; }
    TVec4& operator/=(T s)                  { *this = Div(*this, s);   return *this; }
    bool   operator==(const TVec4& o) const { return x == o.x && y == o.y && z == o.z && w == o.w; }
    bool   operator!=(const TVec4& o) const { return !(*this == o); }

    SWZ2(T, x, y)  SWZ2(T, x, z)  SWZ2(T, x, w)
    SWZ2(T, y, x)  SWZ2(T, y, z)  SWZ2(T, y, w)
    SWZ2(T, z, x)  SWZ2(T, z, y)  SWZ2(T, z, w)
    SWZ2(T, w, x)  SWZ2(T, w, y)  SWZ2(T, w, z)

    SWZ3(T, x, y, z)  SWZ3(T, x, y, w)  SWZ3(T, x, z, y)  SWZ3(T, x, z, w)
    SWZ3(T, x, w, y)  SWZ3(T, x, w, z)
    SWZ3(T, y, x, z)  SWZ3(T, y, x, w)  SWZ3(T, y, z, x)  SWZ3(T, y, z, w)
    SWZ3(T, y, w, x)  SWZ3(T, y, w, z)
    SWZ3(T, z, x, y)  SWZ3(T, z, x, w)  SWZ3(T, z, y, x)  SWZ3(T, z, y, w)
    SWZ3(T, z, w, x)  SWZ3(T, z, w, y)
    SWZ3(T, w, x, y)  SWZ3(T, w, x, z)  SWZ3(T, w, y, x)  SWZ3(T, w, y, z)
    SWZ3(T, w, z, x)  SWZ3(T, w, z, y)

    SWZ4(T, x, y, z, w)  SWZ4(T, x, y, w, z)  SWZ4(T, x, z, y, w)  SWZ4(T, x, z, w, y)
    SWZ4(T, x, w, y, z)  SWZ4(T, x, w, z, y)
    SWZ4(T, y, x, z, w)  SWZ4(T, y, x, w, z)  SWZ4(T, y, z, x, w)  SWZ4(T, y, z, w, x)
    SWZ4(T, y, w, x, z)  SWZ4(T, y, w, z, x)
    SWZ4(T, z, x, y, w)  SWZ4(T, z, x, w, y)  SWZ4(T, z, y, x, w)  SWZ4(T, z, y, w, x)
    SWZ4(T, z, w, x, y)  SWZ4(T, z, w, y, x)
    SWZ4(T, w, x, y, z)  SWZ4(T, w, x, z, y)  SWZ4(T, w, y, x, z)  SWZ4(T, w, y, z, x)
    SWZ4(T, w, z, x, y)  SWZ4(T, w, z, y, x)
};

template<typename T> TVec4<T> operator*(T s, const TVec4<T>& v) { return Scale(v, s); }

template<typename T> TVec4<T> Add  (const TVec4<T>& a, const TVec4<T>& b);
template<typename T> TVec4<T> Sub  (const TVec4<T>& a, const TVec4<T>& b);
template<typename T> TVec4<T> Mul  (const TVec4<T>& a, const TVec4<T>& b);
template<typename T> TVec4<T> Scale(const TVec4<T>& v, T s);
template<typename T> TVec4<T> Div  (const TVec4<T>& v, T s);
template<typename T> TVec4<T> Min  (const TVec4<T>& a, const TVec4<T>& b);
template<typename T> TVec4<T> Max  (const TVec4<T>& a, const TVec4<T>& b);
template<typename T> T        Dot  (const TVec4<T>& a, const TVec4<T>& b);

TVec4<float> Lerp    (const TVec4<float>& a, const TVec4<float>& b, float t);
TVec4<float> Normalise(const TVec4<float>& v);
float        Length  (const TVec4<float>& v);
float        LengthSq(const TVec4<float>& v);


// ---------------------------------------------------------------------------
// Aliases
// ---------------------------------------------------------------------------
using Vec2  = TVec2<float>;
using Vec3  = TVec3<float>;
using Vec4  = TVec4<float>;
using IVec2 = TVec2<int32_t>;
using IVec3 = TVec3<int32_t>;
using IVec4 = TVec4<int32_t>;
using UVec2 = TVec2<uint32_t>;
using UVec3 = TVec3<uint32_t>;
using UVec4 = TVec4<uint32_t>;


// ---------------------------------------------------------------------------
// Quat
// ---------------------------------------------------------------------------
struct Quat
{
    float x = 0.f, y = 0.f, z = 0.f, w = 1.f;

    Quat() = default;
    Quat(float x, float y, float z, float w) : x(x), y(y), z(z), w(w) {}

    static Quat Identity() { return {}; }

    Quat  operator* (const Quat& o) const;
    Quat& operator*=(const Quat& o);
    bool  operator==(const Quat& o) const;
    bool  operator!=(const Quat& o) const;
};

Quat Multiply    (const Quat& a, const Quat& b);
Quat Normalise   (const Quat& q);
Quat Slerp       (const Quat& a, const Quat& b, float t);
Quat FromAxisAngle(const Vec3& axis, float angle);
Quat FromEuler   (const Vec3& euler);
Vec3 Rotate      (const Quat& q, const Vec3& v);


// ---------------------------------------------------------------------------
// Mat4
// ---------------------------------------------------------------------------
struct Mat4
{
    float data[16] = {};

    Mat4() { *this = Identity(); }

    static Mat4 Identity();

    Mat4  operator* (const Mat4& o)  const;
    Vec4  operator* (const Vec4& o)  const;
    Mat4& operator*=(const Mat4& o);
    bool  operator==(const Mat4& o)  const;
    bool  operator!=(const Mat4& o)  const;
};

Mat4 operator*(float s, const Mat4& m);
Mat4 operator*(const Mat4& m, float s);

Mat4 Multiply        (const Mat4& a, const Mat4& b);
Mat4 Transpose       (const Mat4& m);
Mat4 Inverse         (const Mat4& m);
Mat4 Scale           (const Mat4& m, float s);
Mat4 Translate       (const Vec3& t);
Mat4 Rotate          (const Quat& q);
Mat4 Scale           (const Vec3& s);
Mat4 TRS             (const Vec3& t, const Quat& r, const Vec3& s);
Mat4 LookAt          (const Vec3& eye, const Vec3& center, const Vec3& up);
Mat4 Perspective     (float fov, float aspect, float near, float far);
Mat4 Orthographic    (float left, float right, float bottom, float top, float near, float far);
Vec3 TransformPoint  (const Mat4& m, const Vec3& v);
Vec3 TransformDirection(const Mat4& m, const Vec3& v);
Vec4 Transform       (const Mat4& m, const Vec4& v);


// ---------------------------------------------------------------------------
// Scalar
// ---------------------------------------------------------------------------
float Lerp   (float a, float b, float t);
float Clamp  (float v, float min, float max);
float Min    (float a, float b);
float Max    (float a, float b);
float Abs    (float v);
float Sqrt   (float v);
float Sin    (float v);
float Cos    (float v);
float Tan    (float v);
float Radians(float degrees);
float Degrees(float radians);

} // namespace Maths

#undef SWZ2
#undef SWZ3
#undef SWZ4