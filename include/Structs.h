// Structs.h - Common structures used throughout the project
#pragma once

#include <cstdint>

// 3D Vector structure
struct Vec3 {
    float x, y, z;
    
    Vec3() : x(0), y(0), z(0) {}
    Vec3(float x, float y, float z) : x(x), y(y), z(z) {}
    
    float Distance(const Vec3& other) const;
    bool IsZero() const;
};

// 2D Vector structure
struct Vec2 {
    float x, y;
    
    Vec2() : x(0), y(0) {}
    Vec2(float x, float y) : x(x), y(y) {}
};

// 4x4 Matrix structure
struct Matrix4x4 {
    float matrix[4][4];
    
    float* operator[](int index);
    const float* operator[](int index) const;
};

// Local player structure
struct LocalPlayer {
    Vec3 position;
    int team;
    uintptr_t entityAddress;
    bool valid;
    
    LocalPlayer();
};

// Vehicle entity structure
struct VehicleEntity {
    Vec3 position;
    int team;
    bool isDestroyed;
    bool valid;
    uintptr_t entityAddress;
    int vehicleType;
    float distance;
    
    VehicleEntity();
};

// Implementations (could be in a separate .cpp file)
inline float Vec3::Distance(const Vec3& other) const {
    float dx = x - other.x;
    float dy = y - other.y;
    float dz = z - other.z;
    return sqrtf(dx*dx + dy*dy + dz*dz);
}

inline bool Vec3::IsZero() const {
    return (x == 0 && y == 0 && z == 0);
}

inline float* Matrix4x4::operator[](int index) {
    return matrix[index];
}

inline const float* Matrix4x4::operator[](int index) const {
    return matrix[index];
}

inline LocalPlayer::LocalPlayer() : team(0), entityAddress(0), valid(false) {}

inline VehicleEntity::VehicleEntity() : team(0), isDestroyed(true), valid(false), 
                                        entityAddress(0), vehicleType(0), distance(0.0f) {}