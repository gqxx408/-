#ifndef GAME_TYPES_H
#define GAME_TYPES_H

#include <cstdint>

struct Vec3 {
    float x, y, z;
    Vec3() : x(0), y(0), z(0) {}
    Vec3(float x, float y, float z) : x(x), y(y), z(z) {}
    Vec3 operator+(const Vec3& o) const { return Vec3(x+o.x, y+o.y, z+o.z); }
    Vec3 operator-(const Vec3& o) const { return Vec3(x-o.x, y-o.y, z-o.z); }
    Vec3 operator*(float s) const { return Vec3(x*s, y*s, z*s); }
};

struct Color {
    float r, g, b, a;
    Color() : r(1), g(1), b(1), a(1) {}
    Color(float r, float g, float b) : r(r), g(g), b(b), a(1.0f) {}
    Color(float r, float g, float b, float a) : r(r), g(g), b(b), a(a) {}
};

enum class Difficulty {
    BEGINNER = 0,
    MEDIUM = 1,
    HARD = 2,
    HELL = 3
};

enum class ResourceType {
    OIL = 0,
    IRON = 1,
    URANIUM = 2,
    RARE_EARTH = 3,
    GOLD = 4,
    COAL = 5
};

enum class FactoryType {
    NONE = 0,
    COMPANY = 1,
    IRON_FACTORY = 2,
    MILITARY_FACTORY = 3,
    AIRCRAFT_FACTORY = 4,
    BOMB_FACTORY = 5,
    BARRACKS = 6
};

enum class GamePhase {
    MENU = 0,
    PLAYING = 1,
    GAME_OVER = 2
};

#endif
