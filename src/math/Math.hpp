#pragma once
// Matematica pura (sem dependencia do jogo).
// Sistema de coordenadas Source 2: Z para cima, X para frente com yaw 0, yaw cresce anti-horario (graus).
// Pitch em graus: positivo olha para BAIXO, negativo para CIMA. Matriz de view: row-major 4x4 como lida da memoria.
#include <algorithm>
#include <cmath>

namespace cs2::math {

inline constexpr float kPi = 3.14159265358979323846f;
inline constexpr float kDegToRad = kPi / 180.0f;
inline constexpr float kRadToDeg = 180.0f / kPi;

struct Vec2 { float x{}, y{}; };
struct Vec3 {
    float x{}, y{}, z{};
    Vec3 operator+(const Vec3& o) const { return {x + o.x, y + o.y, z + o.z}; }
    Vec3 operator-(const Vec3& o) const { return {x - o.x, y - o.y, z - o.z}; }
    Vec3 operator*(float s) const { return {x * s, y * s, z * s}; }
};
struct Angles { float pitch{}, yaw{}; };  // graus
struct Mat4 { float m[4][4]{}; };

inline float Dot(const Vec3& a, const Vec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline float Length(const Vec3& v) { return std::sqrt(Dot(v, v)); }
inline bool IsFinite(const Vec3& v) { return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z); }
inline bool IsFinite(const Angles& a) { return std::isfinite(a.pitch) && std::isfinite(a.yaw); }

inline float NormalizeYaw(float yaw) {
    if (!std::isfinite(yaw)) return 0.0f;
    yaw = std::fmod(yaw + 180.0f, 360.0f);
    if (yaw < 0.0f) yaw += 360.0f;
    return yaw - 180.0f;
}
inline Angles Clamp(Angles a) {
    a.pitch = std::clamp(a.pitch, -89.0f, 89.0f);
    a.yaw = NormalizeYaw(a.yaw);
    return a;
}

// Retorna false para pontos atras da camera (w <= eps), nao finitos ou viewport invalido.
inline bool WorldToScreen(const Mat4& vm, const Vec3& p, float width, float height, Vec2& out) {
    if (!(width > 0.0f) || !(height > 0.0f) || !IsFinite(p)) return false;
    const float w = vm.m[3][0] * p.x + vm.m[3][1] * p.y + vm.m[3][2] * p.z + vm.m[3][3];
    if (!(w > 0.001f)) return false;
    const float cx = vm.m[0][0] * p.x + vm.m[0][1] * p.y + vm.m[0][2] * p.z + vm.m[0][3];
    const float cy = vm.m[1][0] * p.x + vm.m[1][1] * p.y + vm.m[1][2] * p.z + vm.m[1][3];
    out.x = (width * 0.5f) * (1.0f + cx / w);
    out.y = (height * 0.5f) * (1.0f - cy / w);
    return std::isfinite(out.x) && std::isfinite(out.y);
}

// Angulos de visao que apontam de `from` para `to`.
inline Angles CalcAngles(const Vec3& from, const Vec3& to) {
    const Vec3 d = to - from;
    const float hyp = std::sqrt(d.x * d.x + d.y * d.y);
    return {-std::atan2(d.z, hyp) * kRadToDeg, std::atan2(d.y, d.x) * kRadToDeg};
}
inline Vec3 AnglesToDir(const Angles& a) {
    const float p = a.pitch * kDegToRad, y = a.yaw * kDegToRad;
    return {std::cos(p) * std::cos(y), std::cos(p) * std::sin(y), -std::sin(p)};
}
// Distancia angular real (graus) entre duas direcoes - medida de FOV circular.
inline float AngularDistance(const Angles& a, const Angles& b) {
    // atan2(|a x b|, a.b): bem condicionado perto de 0 (acos perde ~0.03 graus em float).
    const Vec3 u = AnglesToDir(a), v = AnglesToDir(b);
    const Vec3 c{u.y * v.z - u.z * v.y, u.z * v.x - u.x * v.z, u.x * v.y - u.y * v.x};
    return std::atan2(Length(c), Dot(u, v)) * kRadToDeg;
}
inline Angles Delta(const Angles& from, const Angles& to) {
    return {to.pitch - from.pitch, NormalizeYaw(to.yaw - from.yaw)};
}
// smooth <= 1 => salta direto ao alvo; smooth = N => percorre 1/N do delta por chamada.
inline Angles SmoothTowards(const Angles& cur, const Angles& target, float smooth) {
    const Angles d = Delta(cur, target);
    const float s = smooth < 1.0f ? 1.0f : smooth;
    return Clamp({cur.pitch + d.pitch / s, cur.yaw + d.yaw / s});
}

}  // namespace cs2::math
