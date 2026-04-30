#pragma once
#include <cstdint>
#include <type_traits>

namespace SF {


#define SWZ2(T, a, b)       TVec2<T> a##b()    const { return { a, b }; }
#define SWZ3(T, a, b, c)    TVec3<T> a##b##c() const { return { a, b, c }; }
#define SWZ4(T, a, b, c, d) TVec4<T> a##b##c##d() const { return { a, b, c, d }; }

namespace Maths
{

static constexpr double Pi = 3.141592653589793238462643;
static constexpr double HalfPi = Pi / 2.0;
static constexpr double TwoPi  = Pi * 2.0;


template<typename T> struct TVec2;
template<typename T> struct TVec3;
template<typename T> struct TVec4;
struct Quat;
struct Mat2;
struct Mat3;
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

    template<typename U>
    explicit TVec2(const TVec2<U>& v) requires (!std::is_same_v<T, U>) : x((T)v.x), y((T)v.y) {}

    T&       operator[](int i)              { return (&x)[i]; }
    const T& operator[](int i) const        { return (&x)[i]; }

    TVec2 operator-() const { return { -x, -y }; }  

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

    TVec2  operator& (const TVec2& o) const requires std::is_integral_v<T> { return { x & o.x, y & o.y }; }
    TVec2& operator&=(const TVec2& o)       requires std::is_integral_v<T> { x &= o.x; y &= o.y; return *this; }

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
TVec2<float> Floor(const TVec2<float>& v);
float        Length  (const TVec2<float>& v);
float        LengthSq(const TVec2<float>& v);
float        Distance  (const TVec2<float>& a, const TVec2<float>& b);
float        DistanceSq(const TVec2<float>& a, const TVec2<float>& b);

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

    template<typename U>
    explicit TVec3(const TVec3<U>& v) requires (!std::is_same_v<T, U>) : x((T)v.x), y((T)v.y), z((T)v.z) {}


    TVec3(const TVec4<T>& v) : x(v.x), y(v.y), z(v.z) {}

    TVec3(const TVec2<T>& v, T z) : x(v.x), y(v.y), z(z) {}
    TVec3(T x, const TVec2<T>& v) : x(x), y(v.x), z(v.y) {}


    T&       operator[](int i)              { return (&x)[i]; }
    const T& operator[](int i) const        { return (&x)[i]; }

    TVec3 operator-() const { return { -x, -y, -z }; }  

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

    TVec3  operator& (const TVec3& o) const requires std::is_integral_v<T> { return { x & o.x, y & o.y, z & o.z }; }
    TVec3& operator&=(const TVec3& o)       requires std::is_integral_v<T> { x &= o.x; y &= o.y; z &= o.z; return *this; }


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
TVec3<float> Floor(const TVec3<float>& v);
TVec3<float> Cross   (const TVec3<float>& a, const TVec3<float>& b);
float        Length  (const TVec3<float>& v);
float        LengthSq(const TVec3<float>& v);
float        Distance  (const TVec3<float>& a, const TVec3<float>& b);
float        DistanceSq(const TVec3<float>& a, const TVec3<float>& b);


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


    template<typename U>
    explicit TVec4(const TVec4<U>& v) requires (!std::is_same_v<T, U>) : x((T)v.x), y((T)v.y), z((T)v.z), w((T)v.w) {}


    TVec4(const TVec2<T>& v, T z, T w)          : x(v.x), y(v.y), z(z),   w(w)   {}
    TVec4(T x, const TVec2<T>& v, T w)          : x(x),   y(v.x), z(v.y), w(w)   {}
    TVec4(T x, T y, const TVec2<T>& v)          : x(x),   y(y),   z(v.x), w(v.y) {}
    TVec4(const TVec3<T>& v, T w)               : x(v.x), y(v.y), z(v.z), w(w)   {}
    TVec4(T x, const TVec3<T>& v)               : x(x),   y(v.x), z(v.y), w(v.z) {}
    TVec4(const TVec2<T>& a, const TVec2<T>& b) : x(a.x), y(a.y), z(b.x), w(b.y) {}


    T&       operator[](int i)       { return (&x)[i]; }
    const T& operator[](int i) const { return (&x)[i]; }

    TVec4 operator-() const { return { -x, -y, -z, -w }; }  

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

    TVec4  operator& (const TVec4& o) const requires std::is_integral_v<T> { return { x & o.x, y & o.y, z & o.z, w & o.w }; }
    TVec4& operator&=(const TVec4& o)       requires std::is_integral_v<T> { x &= o.x; y &= o.y; z &= o.z; w &= o.w; return *this; }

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
TVec4<float> Floor(const TVec4<float>& v);
float        Length  (const TVec4<float>& v);
float        LengthSq(const TVec4<float>& v);
float        Distance  (const TVec4<float>& a, const TVec4<float>& b);
float        DistanceSq(const TVec4<float>& a, const TVec4<float>& b);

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
Quat Slerp_Fast  (const Quat& a, const Quat& b, float t);

Quat QuatFromAxisAngle(const Vec3& axis, float angle);
Quat QuatFromEuler   (const Vec3& euler);
Vec3 QuatToEulerAngles(const Quat& q);  

Vec3 Rotate      (const Quat& q, const Vec3& v);


// ---------------------------------------------------------------------------
// Mat4
// ---------------------------------------------------------------------------
struct alignas(16) Mat4
{
    float data[16] = {};

    Mat4() { *this = Identity(); }
    explicit Mat4(float s) { *this = Identity(); for (int i = 0; i < 4; i++) data[i*5] = s; }
    static Mat4 Identity();   


    // float*       operator[](int col)       { return &data[col * 4]; }
    // const float* operator[](int col) const { return &data[col * 4]; }
    Vec4&       operator[](int col)       { return reinterpret_cast<Vec4&>(data[col * 4]); }
    const Vec4& operator[](int col) const { return reinterpret_cast<const Vec4&>(data[col * 4]); }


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
Mat4 Translate       (const Mat4& m, const Vec3& t);
Mat4 Rotate          (const Quat& q);
Mat4 Rotate          (const Mat4& m, float angle, const Vec3& axis);
Mat4 Scale           (const Vec3& s);
Mat4 Mat4FromTRS     (const Vec3& t, const Quat& r, const Vec3& s);
Mat4 LookAt          (const Vec3& eye, const Vec3& center, const Vec3& up);
Mat4 Perspective     (float fov, float aspect, float near, float far);
Mat4 Orthographic    (float left, float right, float bottom, float top, float near, float far);
Vec3 TransformPoint  (const Mat4& m, const Vec3& v);
Vec3 TransformDirection(const Mat4& m, const Vec3& v);
Vec4 Transform       (const Mat4& m, const Vec4& v);
void Decompose(const Mat4& m, Vec3& translation, Quat& rotation, Vec3& scale, Vec3& skew, Vec4& perspective);


// ---------------------------------------------------------------------------
// Mat4x3 — 4 columns, 3 rows (transform matrix without implicit last row)
// ---------------------------------------------------------------------------
struct alignas(16) Mat4x3
{
    float data[12] = {};

    Mat4x3() = default;
    static Mat4x3 Identity();
    static Mat4x3 FromMat4(const Mat4& m);
    Mat4          ToMat4()  const;

    explicit Mat4x3(float s)
    {
        memset(data, 0, sizeof(data));
        data[0] = s;
        data[4] = s;
        data[8] = s;
    }

    Vec3&       operator[](int col)       { return reinterpret_cast<Vec3&>(data[col * 3]); }
    const Vec3& operator[](int col) const { return reinterpret_cast<const Vec3&>(data[col * 3]); }

    Mat4x3  operator* (const Mat4x3& o) const;
    Vec3    operator* (const Vec3& o)   const;
    Mat4x3& operator*=(const Mat4x3& o);
    bool    operator==(const Mat4x3& o) const;
    bool    operator!=(const Mat4x3& o) const;
};

Mat4x3 Multiply        (const Mat4x3& a, const Mat4x3& b);
Mat4x3 Transpose       (const Mat4x3& m);
Mat4x3 Inverse         (const Mat4x3& m);
Mat4x3 Mat4x3FromTRS   (const Vec3& t, const Quat& r, const Vec3& s);
Vec3   TransformPoint  (const Mat4x3& m, const Vec3& v);
Vec3   TransformDirection(const Mat4x3& m, const Vec3& v);






// ---------------------------------------------------------------------------
// Mat3
// ---------------------------------------------------------------------------
struct Mat3
{
    float data[9] = {};

    Mat3() { *this = Identity(); }
    explicit Mat3(float s) { *this = Identity(); data[0] = s; data[4] = s; data[8] = s; }
    explicit Mat3(const Mat4& m);

    static Mat3 Identity();

    Vec3  operator*(const Vec3& v) const;
    Mat3  operator*(const Mat3& o) const;
    Mat3& operator*=(const Mat3& o);
    bool  operator==(const Mat3& o) const;
    bool  operator!=(const Mat3& o) const;

    float*       operator[](int col)       { return &data[col * 3]; }
    const float* operator[](int col) const { return &data[col * 3]; }
};

Mat3 Multiply        (const Mat3& a, const Mat3& b);
Mat3 Transpose       (const Mat3& m);
Mat3 Inverse         (const Mat3& m);
Vec3 Transform       (const Mat3& m, const Vec3& v);








// ---------------------------------------------------------------------------
// Mat2
// ---------------------------------------------------------------------------
struct Mat2
{
    float data[4] = {};

    Mat2() { *this = Identity(); }
    explicit Mat2(float s) { *this = Identity(); data[0] = s; data[3] = s; }

    static Mat2 Identity();

    Vec2  operator*(const Vec2& v) const;
    Mat2  operator*(const Mat2& o) const;
    Mat2& operator*=(const Mat2& o);
    bool  operator==(const Mat2& o) const;
    bool  operator!=(const Mat2& o) const;

    float*       operator[](int col)       { return &data[col * 2]; }
    const float* operator[](int col) const { return &data[col * 2]; }
};  

Mat2 Multiply  (const Mat2& a, const Mat2& b);
Mat2 Transpose (const Mat2& m);
Mat2 Inverse   (const Mat2& m);
Vec2 Transform (const Mat2& m, const Vec2& v);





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


float Arcsin_Fast(float x);
float Arccos_Fast(float x); 

float SinHalfPi_Fast(float x);
float Arcsin_Fast_Normalised(float x);

int32_t Abs(int32_t v);
int32_t Min(int32_t a, int32_t b);
int32_t Max(int32_t a, int32_t b);

uint32_t Abs(uint32_t v);
uint32_t Min(uint32_t a, uint32_t b);
uint32_t Max(uint32_t a, uint32_t b); 

float Radians(float degrees);
Vec3  Radians(const Vec3& v); 

float Degrees(float radians);
Vec3  Degrees(const Vec3& v);

} // namespace Maths

#undef SWZ2
#undef SWZ3
#undef SWZ4

} // namespace SF
