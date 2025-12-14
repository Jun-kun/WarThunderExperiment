// Offsets.h - War Thunder memory offsets
// !!! IMPORTANT: These offsets change with every game update !!!
// You must find them yourself using Cheat Engine or get them from community sources

#pragma once

#include <vector>
#include <cstdint>

namespace Offsets {
    // Base offsets (relative to aces.exe base address)
    // These are EXAMPLE offsets - you MUST find the real ones for your game version!
    
    // Example: aces.exe + 0x12345678
    constexpr uintptr_t GameBase = 0x0;
    
    // Entity list pointer chain
    // Example: [[aces.exe + 0xABCDEF00] + 0x10] + 0x20 = entity list
    const std::vector<uintptr_t> EntityList = {
        0x12345678,  // First offset from base
        0x10,        // Second offset
        0x20         // Third offset (final address)
    };
    
    // Local player pointer chain
    const std::vector<uintptr_t> LocalPlayer = {
        0x87654321,
        0x30,
        0x0
    };
    
    // View matrix pointer chain
    const std::vector<uintptr_t> ViewMatrix = {
        0xABCDEF00,
        0x40,
        0x0
    };
    
    // ============================================
    // OFFSETS WITHIN ENTITY STRUCTURES
    // These are offsets from an entity's base address
    // ============================================
    
    // Position vector (Vec3)
    constexpr uintptr_t VecOrigin = 0x1A4;  // Example: entity + 0x1A4 = position
    
    // Team number (int)
    constexpr uintptr_t TeamNum = 0xF4;     // Example: entity + 0xF4 = team (1=Red, 2=Blue)
    
    // Vehicle state (int) - indicates if destroyed
    constexpr uintptr_t VehicleState = 0x200;  // 0 = destroyed, 1 = active
    
    // Vehicle type (int) - 1=Tank, 2=Plane, 3=Ship, 4=Helicopter
    constexpr uintptr_t VehicleType = 0x210;
    
    // Health (float) - normalized 0.0-1.0 (not traditional HP)
    constexpr uintptr_t Health = 0x220;
    
    // Engine health (float) - 0.0=destroyed, 1.0=full
    constexpr uintptr_t EngineHealth = 0x230;
    
    // ============================================
    // OFFSETS WITHIN ENTITY LIST
    // ============================================
    
    // Offset to start of entity list from entity list pointer
    constexpr uintptr_t EntityListStart = 0x10;
    
    // Size of each entity in the list
    constexpr uintptr_t EntitySize = 0x78;
    
    // Offset to entity count from entity list pointer
    constexpr uintptr_t EntityCount = 0x8;
    
    // ============================================
    // DEBUGGING AND TESTING
    // ============================================
    
    // Print all offsets (for debugging)
    static void PrintOffsets() {
        printf("=== War Thunder Offsets ===\n");
        printf("Game Base: 0x%X\n", GameBase);
        printf("VecOrigin: 0x%X\n", VecOrigin);
        printf("TeamNum: 0x%X\n", TeamNum);
        printf("VehicleState: 0x%X\n", VehicleState);
        printf("VehicleType: 0x%X\n", VehicleType);
        printf("Health: 0x%X\n", Health);
        printf("EngineHealth: 0x%X\n", EngineHealth);
        printf("EntityListStart: 0x%X\n", EntityListStart);
        printf("EntitySize: 0x%X\n", EntitySize);
        printf("EntityCount: 0x%X\n", EntityCount);
        printf("===========================\n");
    }
    
    // Validate that offsets are set (not all zeros)
    static bool AreOffsetsValid() {
        return !EntityList.empty() && 
               !LocalPlayer.empty() && 
               !ViewMatrix.empty() &&
               VecOrigin != 0 &&
               TeamNum != 0;
    }
}