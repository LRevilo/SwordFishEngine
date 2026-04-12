#pragma once

namespace Maths
{
    // Types
    struct Vec2
    {
        float x, y;
    };

    struct Vec3
    {
        float x, y, z;
    };

    struct Vec4
    {
        float x, y, z, w;
    };

    struct Quat
    {
        float x, y, z, w;
        static Quat Identity() { return { 0.0f, 0.0f, 0.0f, 1.0f }; }
    };

    struct Mat4
    {
        float data[16];
        static Mat4 Identity();
    };

    // Vec2
    Vec2  Add(const Vec2& a, const Vec2& b);
    Vec2  Sub(const Vec2& a, const Vec2& b);
    Vec2  Scale(const Vec2& v, float s);
    Vec2  Lerp(const Vec2& a, const Vec2& b, float t);
    Vec2  Min(const Vec2& a, const Vec2& b);
    Vec2  Max(const Vec2& a, const Vec2& b);
    Vec2  Normalise(const Vec2& v);
    float Dot(const Vec2& a, const Vec2& b);
    float Length(const Vec2& v);

    // Vec3
    Vec3  Add(const Vec3& a, const Vec3& b);
    Vec3  Sub(const Vec3& a, const Vec3& b);
    Vec3  Scale(const Vec3& v, float s);
    Vec3  Lerp(const Vec3& a, const Vec3& b, float t);
    Vec3  Min(const Vec3& a, const Vec3& b);
    Vec3  Max(const Vec3& a, const Vec3& b);
    Vec3  Normalise(const Vec3& v);
    Vec3  Cross(const Vec3& a, const Vec3& b);
    float Dot(const Vec3& a, const Vec3& b);
    float Length(const Vec3& v);

    // Vec4
    Vec4  Add(const Vec4& a, const Vec4& b);
    Vec4  Sub(const Vec4& a, const Vec4& b);
    Vec4  Scale(const Vec4& v, float s);
    Vec4  Lerp(const Vec4& a, const Vec4& b, float t);
    Vec4  Min(const Vec4& a, const Vec4& b);
    Vec4  Max(const Vec4& a, const Vec4& b);
    Vec4  Normalise(const Vec4& v);
    float Dot(const Vec4& a, const Vec4& b);
    float Length(const Vec4& v);

    // Quat

    Quat  Multiply(const Quat& a, const Quat& b);
    Quat  Normalise(const Quat& q);
    Quat  Slerp(const Quat& a, const Quat& b, float t);
    Quat  FromAxisAngle(const Vec3& axis, float angle);
    Quat  FromEuler(const Vec3& euler);
    Vec3  Rotate(const Quat& q, const Vec3& v);

    // Mat4

    Mat4  Multiply(const Mat4& a, const Mat4& b);
    Mat4  Transpose(const Mat4& m);
    Mat4  Inverse(const Mat4& m);
    Mat4  Translate(const Vec3& t);
    Mat4  Rotate(const Quat& q);
    Mat4  Scale(const Vec3& s);
    Mat4  TRS(const Vec3& t, const Quat& r, const Vec3& s);
    Mat4  LookAt(const Vec3& eye, const Vec3& center, const Vec3& up);
    Mat4  Perspective(float fov, float aspect, float near, float far);
    Mat4  Orthographic(float left, float right, float bottom, float top, float near, float far);
    Vec3  TransformPoint(const Mat4& m, const Vec3& v);
    Vec3  TransformDirection(const Mat4& m, const Vec3& v);
    Vec4  Transform(const Mat4& m, const Vec4& v);

    // Scalar
    float Lerp(float a, float b, float t);
    float Clamp(float v, float min, float max);
    float Min(float a, float b);
    float Max(float a, float b);
    float Abs(float v);
    float Sqrt(float v);
    float Sin(float v);
    float Cos(float v);
    float Tan(float v);
    float Radians(float degrees);
    float Degrees(float radians);
}