                        #include "Maths.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtx/quaternion.hpp>

namespace Maths
{
    // --- Reinterpret helpers ---
    static inline glm::vec2& ToGLM(Vec2& v) { return reinterpret_cast<glm::vec2&>(v); }
    static inline glm::vec3& ToGLM(Vec3& v) { return reinterpret_cast<glm::vec3&>(v); }
    static inline glm::vec4& ToGLM(Vec4& v) { return reinterpret_cast<glm::vec4&>(v); }
    static inline glm::quat& ToGLM(Quat& v) { return reinterpret_cast<glm::quat&>(v); }
    static inline glm::mat4& ToGLM(Mat4& v) { return reinterpret_cast<glm::mat4&>(v); }

    static inline const glm::vec2& ToGLM(const Vec2& v) { return reinterpret_cast<const glm::vec2&>(v); }
    static inline const glm::vec3& ToGLM(const Vec3& v) { return reinterpret_cast<const glm::vec3&>(v); }
    static inline const glm::vec4& ToGLM(const Vec4& v) { return reinterpret_cast<const glm::vec4&>(v); }
    static inline const glm::quat& ToGLM(const Quat& v) { return reinterpret_cast<const glm::quat&>(v); }
    static inline const glm::mat4& ToGLM(const Mat4& v) { return reinterpret_cast<const glm::mat4&>(v); }

    static inline Vec2& FromGLM(glm::vec2& v) { return reinterpret_cast<Vec2&>(v); }
    static inline Vec3& FromGLM(glm::vec3& v) { return reinterpret_cast<Vec3&>(v); }
    static inline Vec4& FromGLM(glm::vec4& v) { return reinterpret_cast<Vec4&>(v); }
    static inline Quat& FromGLM(glm::quat& v) { return reinterpret_cast<Quat&>(v); }
    static inline Mat4& FromGLM(glm::mat4& v) { return reinterpret_cast<Mat4&>(v); }

    // --- Vec2 ---
    Vec2 Add(const Vec2& a, const Vec2& b)               { auto r = ToGLM(a) + ToGLM(b);                    return FromGLM(r); }
    Vec2 Sub(const Vec2& a, const Vec2& b)               { auto r = ToGLM(a) - ToGLM(b);                    return FromGLM(r); }
    Vec2 Scale(const Vec2& v, float s)                   { auto r = ToGLM(v) * s;                            return FromGLM(r); }
    Vec2 Lerp(const Vec2& a, const Vec2& b, float t)     { auto r = glm::mix(ToGLM(a), ToGLM(b), t);        return FromGLM(r); }
    Vec2 Min(const Vec2& a, const Vec2& b)               { auto r = glm::min(ToGLM(a), ToGLM(b));            return FromGLM(r); }
    Vec2 Max(const Vec2& a, const Vec2& b)               { auto r = glm::max(ToGLM(a), ToGLM(b));            return FromGLM(r); }
    Vec2 Normalise(const Vec2& v)                        { auto r = glm::normalize(ToGLM(v));                return FromGLM(r); }
    float Dot(const Vec2& a, const Vec2& b)              { return glm::dot(ToGLM(a), ToGLM(b));                               }
    float Length(const Vec2& v)                          { return glm::length(ToGLM(v));                                       }

    // --- Vec3 ---
    Vec3 Add(const Vec3& a, const Vec3& b)               { auto r = ToGLM(a) + ToGLM(b);                    return FromGLM(r); }
    Vec3 Sub(const Vec3& a, const Vec3& b)               { auto r = ToGLM(a) - ToGLM(b);                    return FromGLM(r); }
    Vec3 Scale(const Vec3& v, float s)                   { auto r = ToGLM(v) * s;                            return FromGLM(r); }
    Vec3 Lerp(const Vec3& a, const Vec3& b, float t)     { auto r = glm::mix(ToGLM(a), ToGLM(b), t);        return FromGLM(r); }
    Vec3 Min(const Vec3& a, const Vec3& b)               { auto r = glm::min(ToGLM(a), ToGLM(b));            return FromGLM(r); }
    Vec3 Max(const Vec3& a, const Vec3& b)               { auto r = glm::max(ToGLM(a), ToGLM(b));            return FromGLM(r); }
    Vec3 Normalise(const Vec3& v)                        { auto r = glm::normalize(ToGLM(v));                return FromGLM(r); }
    Vec3 Cross(const Vec3& a, const Vec3& b)             { auto r = glm::cross(ToGLM(a), ToGLM(b));         return FromGLM(r); }
    float Dot(const Vec3& a, const Vec3& b)              { return glm::dot(ToGLM(a), ToGLM(b));                               }
    float Length(const Vec3& v)                          { return glm::length(ToGLM(v));                                       }

    // --- Vec4 ---
    Vec4 Add(const Vec4& a, const Vec4& b)               { auto r = ToGLM(a) + ToGLM(b);                    return FromGLM(r); }
    Vec4 Sub(const Vec4& a, const Vec4& b)               { auto r = ToGLM(a) - ToGLM(b);                    return FromGLM(r); }
    Vec4 Scale(const Vec4& v, float s)                   { auto r = ToGLM(v) * s;                            return FromGLM(r); }
    Vec4 Lerp(const Vec4& a, const Vec4& b, float t)     { auto r = glm::mix(ToGLM(a), ToGLM(b), t);        return FromGLM(r); }
    Vec4 Min(const Vec4& a, const Vec4& b)               { auto r = glm::min(ToGLM(a), ToGLM(b));            return FromGLM(r); }
    Vec4 Max(const Vec4& a, const Vec4& b)               { auto r = glm::max(ToGLM(a), ToGLM(b));            return FromGLM(r); }
    Vec4 Normalise(const Vec4& v)                        { auto r = glm::normalize(ToGLM(v));                return FromGLM(r); }
    float Dot(const Vec4& a, const Vec4& b)              { return glm::dot(ToGLM(a), ToGLM(b));                               }
    float Length(const Vec4& v)                          { return glm::length(ToGLM(v));                                       }

    // --- Quat ---
    Quat Identity()                                      { auto r = glm::identity<glm::quat>();              return FromGLM(r); }
    Quat Multiply(const Quat& a, const Quat& b)          { auto r = ToGLM(a) * ToGLM(b);                    return FromGLM(r); }
    Quat Normalise(const Quat& q)                        { auto r = glm::normalize(ToGLM(q));                return FromGLM(r); }
    Quat Slerp(const Quat& a, const Quat& b, float t)   { auto r = glm::slerp(ToGLM(a), ToGLM(b), t);      return FromGLM(r); }
    Quat FromAxisAngle(const Vec3& axis, float angle)    { auto r = glm::angleAxis(angle, ToGLM(axis));      return FromGLM(r); }
    Quat FromEuler(const Vec3& euler)                    { auto r = glm::quat(ToGLM(euler));                 return FromGLM(r); }
    Vec3 Rotate(const Quat& q, const Vec3& v)            { auto r = glm::rotate(ToGLM(q), ToGLM(v));        return FromGLM(r); }

    // --- Mat4 ---
    Mat4 Mat4::Identity()                                { auto r = glm::identity<glm::mat4>();              return FromGLM(r); }
    Mat4 Multiply(const Mat4& a, const Mat4& b)          { auto r = ToGLM(a) * ToGLM(b);                    return FromGLM(r); }
    Mat4 Transpose(const Mat4& m)                        { auto r = glm::transpose(ToGLM(m));                return FromGLM(r); }
    Mat4 Inverse(const Mat4& m)                          { auto r = glm::inverse(ToGLM(m));                  return FromGLM(r); }
    Mat4 Translate(const Vec3& t)                        { auto r = glm::translate(glm::mat4(1.0f), ToGLM(t)); return FromGLM(r); }
    Mat4 Rotate(const Quat& q)                           { auto r = glm::toMat4(ToGLM(q));                   return FromGLM(r); }
    Mat4 Scale(const Vec3& s)                            { auto r = glm::scale(glm::mat4(1.0f), ToGLM(s));  return FromGLM(r); }
    Mat4 TRS(const Vec3& t, const Quat& r, const Vec3& s)
    {
        glm::mat4 result = glm::translate(glm::mat4(1.0f), ToGLM(t))
                         * glm::toMat4(ToGLM(r))
                         * glm::scale(glm::mat4(1.0f), ToGLM(s));
        return FromGLM(result);
    }
    Mat4 LookAt(const Vec3& eye, const Vec3& center, const Vec3& up)
    {
        auto r = glm::lookAt(ToGLM(eye), ToGLM(center), ToGLM(up));
        return FromGLM(r);
    }
    Mat4 Perspective(float fov, float aspect, float near, float far)
    {
        auto r = glm::perspective(fov, aspect, near, far);
        return FromGLM(r);
    }
    Mat4 Orthographic(float left, float right, float bottom, float top, float near, float far)
    {
        auto r = glm::ortho(left, right, bottom, top, near, far);
        return FromGLM(r);
    }
    Vec3 TransformPoint(const Mat4& m, const Vec3& v)
    {
        auto r = glm::vec3(ToGLM(m) * glm::vec4(ToGLM(v), 1.0f));
        return FromGLM(r);
    }
    Vec3 TransformDirection(const Mat4& m, const Vec3& v)
    {
        auto r = glm::vec3(ToGLM(m) * glm::vec4(ToGLM(v), 0.0f));
        return FromGLM(r);
    }
    Vec4 Transform(const Mat4& m, const Vec4& v)
    {
        auto r = ToGLM(m) * ToGLM(v);
        return FromGLM(r);
    }

    // --- Scalar ---
    float Lerp(float a, float b, float t)                { return glm::mix(a, b, t);        }
    float Clamp(float v, float min, float max)           { return glm::clamp(v, min, max);  }
    float Min(float a, float b)                          { return glm::min(a, b);           }
    float Max(float a, float b)                          { return glm::max(a, b);           }
    float Abs(float v)                                   { return glm::abs(v);              }
    float Sqrt(float v)                                  { return glm::sqrt(v);             }
    float Sin(float v)                                   { return glm::sin(v);              }
    float Cos(float v)                                   { return glm::cos(v);              }
    float Tan(float v)                                   { return glm::tan(v);              }
    float Radians(float degrees)                         { return glm::radians(degrees);    }
    float Degrees(float radians)                         { return glm::degrees(radians);    }
}