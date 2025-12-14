// MathUtils.h - Mathematical utilities for 3D to 2D projection
#pragma once

#include "Structs.h"
#include <cmath>

namespace MathUtils {
    // Convert 3D world coordinates to 2D screen coordinates
    Vec2 WorldToScreen(const Vec3& worldPos, const Matrix4x4& viewMatrix, int screenWidth, int screenHeight);
    
    // Calculate distance between two 3D points
    float Distance3D(const Vec3& a, const Vec3& b);
    
    // Check if a point is within the field of view
    bool IsInFOV(const Vec3& worldPos, const Matrix4x4& viewMatrix, int screenWidth, int screenHeight);
    
    // Linear interpolation
    float Lerp(float a, float b, float t);
    
    // Clamp a value between min and max
    float Clamp(float value, float min, float max);
    
    // Convert radians to degrees
    float RadToDeg(float radians);
    
    // Convert degrees to radians
    float DegToRad(float degrees);
    
    // Calculate angle between two vectors
    float AngleBetween(const Vec3& a, const Vec3& b);
}