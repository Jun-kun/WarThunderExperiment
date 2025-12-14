// Math.cpp - Mathematical implementations
#include "../include/MathUtils.h"
#include <algorithm>

namespace MathUtils {
    
    Vec2 WorldToScreen(const Vec3& worldPos, const Matrix4x4& viewMatrix, int screenWidth, int screenHeight) {
        // Matrix multiplication: clip space position = world position × view matrix
        float clipX = worldPos.x * viewMatrix[0][0] + worldPos.y * viewMatrix[1][0] + 
                      worldPos.z * viewMatrix[2][0] + viewMatrix[3][0];
        float clipY = worldPos.x * viewMatrix[0][1] + worldPos.y * viewMatrix[1][1] + 
                      worldPos.z * viewMatrix[2][1] + viewMatrix[3][1];
        float clipZ = worldPos.x * viewMatrix[0][2] + worldPos.y * viewMatrix[1][2] + 
                      worldPos.z * viewMatrix[2][2] + viewMatrix[3][2];
        float clipW = worldPos.x * viewMatrix[0][3] + worldPos.y * viewMatrix[1][3] + 
                      worldPos.z * viewMatrix[2][3] + viewMatrix[3][3];
        
        // If the point is behind the camera, return invalid coordinates
        if (clipW < 0.1f) {
            return Vec2(-1, -1);
        }
        
        // Perspective division to get normalized device coordinates (NDC)
        float ndcX = clipX / clipW;
        float ndcY = clipY / clipW;
        
        // Convert NDC to screen coordinates
        float screenX = (screenWidth / 2.0f) * ndcX + (screenWidth / 2.0f);
        float screenY = (screenHeight / 2.0f) * -ndcY + (screenHeight / 2.0f);
        
        return Vec2(screenX, screenY);
    }
    
    float Distance3D(const Vec3& a, const Vec3& b) {
        float dx = a.x - b.x;
        float dy = a.y - b.y;
        float dz = a.z - b.z;
        return std::sqrt(dx * dx + dy * dy + dz * dz);
    }
    
    bool IsInFOV(const Vec3& worldPos, const Matrix4x4& viewMatrix, int screenWidth, int screenHeight) {
        Vec2 screenPos = WorldToScreen(worldPos, viewMatrix, screenWidth, screenHeight);
        
        // Check if the point is on screen
        return (screenPos.x >= 0 && screenPos.x < screenWidth &&
                screenPos.y >= 0 && screenPos.y < screenHeight);
    }
    
    float Lerp(float a, float b, float t) {
        return a + (b - a) * t;
    }
    
    float Clamp(float value, float min, float max) {
        if (value < min) return min;
        if (value > max) return max;
        return value;
    }
    
    float RadToDeg(float radians) {
        return radians * (180.0f / 3.14159265358979323846f);
    }
    
    float DegToRad(float degrees) {
        return degrees * (3.14159265358979323846f / 180.0f);
    }
    
    float AngleBetween(const Vec3& a, const Vec3& b) {
        float dot = a.x * b.x + a.y * b.y + a.z * b.z;
        float magA = std::sqrt(a.x * a.x + a.y * a.y + a.z * a.z);
        float magB = std::sqrt(b.x * b.x + b.y * b.y + b.z * b.z);
        
        // Avoid division by zero
        if (magA == 0 || magB == 0) return 0.0f;
        
        float cosAngle = dot / (magA * magB);
        cosAngle = Clamp(cosAngle, -1.0f, 1.0f);
        
        return std::acos(cosAngle);
    }
}