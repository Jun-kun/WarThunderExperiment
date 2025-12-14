// Memory.cpp - Memory reading implementation
#include "../include/Memory.h"
#include "../include/Offsets.h"
#include <iostream>
#include <TlHelp32.h>
#include <Psapi.h>
#include <algorithm>
#include <cmath>

MemoryReader::MemoryReader() 
    : hProcess(nullptr), processId(0), gameBaseAddress(0), 
      readCount(0), lastVehicleCount(0) {}

MemoryReader::~MemoryReader() {
    Detach();
}

bool MemoryReader::Attach(const char* processName) {
    Detach(); // Clean up any existing attachment
    
    // Create process snapshot
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE) {
        std::cerr << "Failed to create process snapshot" << std::endl;
        return false;
    }
    
    PROCESSENTRY32W processEntry;
    processEntry.dwSize = sizeof(PROCESSENTRY32W);
    
    // Find the process by name
    if (Process32FirstW(snapshot, &processEntry)) {
        do {
            // Convert wide char to narrow char for comparison
            char narrowName[256];
            WideCharToMultiByte(CP_UTF8, 0, processEntry.szExeFile, -1, 
                               narrowName, sizeof(narrowName), nullptr, nullptr);
            
            if (_stricmp(narrowName, processName) == 0) {
                processId = processEntry.th32ProcessID;
                
                // Open process with read permissions
                hProcess = OpenProcess(PROCESS_VM_READ | PROCESS_QUERY_INFORMATION, 
                                      FALSE, processId);
                
                if (hProcess) {
                    // Get base address
                    gameBaseAddress = GetModuleBase(processName);
                    
                    CloseHandle(snapshot);
                    return true;
                }
            }
        } while (Process32NextW(snapshot, &processEntry));
    }
    
    CloseHandle(snapshot);
    return false;
}

void MemoryReader::Detach() {
    if (hProcess) {
        CloseHandle(hProcess);
        hProcess = nullptr;
    }
    processId = 0;
    gameBaseAddress = 0;
    readCount = 0;
    lastVehicleCount = 0;
}

DWORD MemoryReader::GetProcessId() const {
    return processId;
}

int MemoryReader::GetReadCount() const {
    return readCount;
}

int MemoryReader::GetLastVehicleCount() const {
    return lastVehicleCount;
}

uintptr_t MemoryReader::GetModuleBase(const char* moduleName) {
    if (!hProcess) return 0;
    
    HMODULE hModules[1024];
    DWORD cbNeeded;
    
    if (EnumProcessModules(hProcess, hModules, sizeof(hModules), &cbNeeded)) {
        int moduleCount = cbNeeded / sizeof(HMODULE);
        
        for (int i = 0; i < moduleCount; i++) {
            char moduleNameBuffer[MAX_PATH];
            
            if (GetModuleFileNameExA(hProcess, hModules[i], 
                                     moduleNameBuffer, sizeof(moduleNameBuffer))) {
                // Extract just the filename
                char* fileName = strrchr(moduleNameBuffer, '\\');
                if (fileName) fileName++;
                else fileName = moduleNameBuffer;
                
                if (_stricmp(fileName, moduleName) == 0) {
                    return (uintptr_t)hModules[i];
                }
            }
        }
    }
    
    return 0;
}

bool MemoryReader::ReadMemory(uintptr_t address, void* buffer, size_t size) const {
    if (!hProcess || address == 0) return false;
    
    SIZE_T bytesRead;
    if (ReadProcessMemory(hProcess, (LPCVOID)address, buffer, size, &bytesRead)) {
        readCount++;
        return bytesRead == size;
    }
    
    return false;
}

uintptr_t MemoryReader::GetPointer(uintptr_t base, const std::vector<uintptr_t>& offsets) const {
    uintptr_t address = base;
    
    for (size_t i = 0; i < offsets.size(); i++) {
        if (i == offsets.size() - 1) {
            address += offsets[i];
        } else {
            if (!ReadMemory(address + offsets[i], &address, sizeof(address))) {
                return 0;
            }
        }
    }
    
    return address;
}

LocalPlayer MemoryReader::GetLocalPlayer() const {
    LocalPlayer player;
    
    if (!hProcess || gameBaseAddress == 0) return player;
    
    try {
        // Read local player pointer chain
        uintptr_t localPlayerPtr = GetPointer(gameBaseAddress, Offsets::LocalPlayer);
        if (localPlayerPtr == 0) return player;
        
        // Read local player data
        player.entityAddress = localPlayerPtr;
        
        // Read position
        if (!Read(localPlayerPtr + Offsets::VecOrigin, player.position)) {
            return player;
        }
        
        // Read team
        if (!Read(localPlayerPtr + Offsets::TeamNum, player.team)) {
            return player;
        }
        
        player.valid = !player.position.IsZero() && (player.team == 1 || player.team == 2);
        
    } catch (...) {
        player.valid = false;
    }
    
    return player;
}

std::vector<VehicleEntity> MemoryReader::GetVehicles(int maxEntities) {
    std::vector<VehicleEntity> vehicles;
    
    if (!hProcess || gameBaseAddress == 0) return vehicles;
    
    try {
        // Get local player for distance calculation
        LocalPlayer localPlayer = GetLocalPlayer();
        
        // Read entity list
        uintptr_t entityListPtr = GetPointer(gameBaseAddress, Offsets::EntityList);
        if (entityListPtr == 0) return vehicles;
        
        // Read number of entities
        int entityCount = 0;
        if (!Read(entityListPtr + Offsets::EntityCount, entityCount)) {
            return vehicles;
        }
        
        // Limit to reasonable number
        entityCount = std::min(entityCount, maxEntities);
        
        // Read each entity
        for (int i = 0; i < entityCount; i++) {
            VehicleEntity vehicle;
            
            // Calculate entity pointer
            uintptr_t entityPtr = 0;
            uintptr_t entityListEntry = entityListPtr + Offsets::EntityListStart + (i * Offsets::EntitySize);
            
            if (!Read(entityListEntry, entityPtr) || entityPtr == 0) {
                continue;
            }
            
            vehicle.entityAddress = entityPtr;
            
            // Read position
            if (!Read(entityPtr + Offsets::VecOrigin, vehicle.position)) {
                continue;
            }
            
            // Skip invalid positions
            if (vehicle.position.IsZero()) continue;
            
            // Read team
            if (!Read(entityPtr + Offsets::TeamNum, vehicle.team)) {
                continue;
            }
            
            // Filter invalid teams
            if (vehicle.team != 1 && vehicle.team != 2) continue;
            
            // Read destroyed state
            int vehicleState = 0;
            if (Read(entityPtr + Offsets::VehicleState, vehicleState)) {
                vehicle.isDestroyed = (vehicleState == 0 || vehicleState == 0xFFFFFFFF);
            }
            
            // Read vehicle type (if available)
            if (Offsets::VehicleType != 0) {
                Read(entityPtr + Offsets::VehicleType, vehicle.vehicleType);
            }
            
            // Calculate distance from local player
            if (localPlayer.valid) {
                vehicle.distance = vehicle.position.Distance(localPlayer.position);
                
                // Filter vehicles too far away (optional optimization)
                if (vehicle.distance > 5000.0f) continue;
            }
            
            vehicle.valid = true;
            vehicles.push_back(vehicle);
        }
        
        lastVehicleCount = vehicles.size();
        
    } catch (const std::exception& e) {
        std::cerr << "Error in GetVehicles: " << e.what() << std::endl;
    } catch (...) {
        std::cerr << "Unknown error in GetVehicles" << std::endl;
    }
    
    return vehicles;
}

Matrix4x4 MemoryReader::GetViewMatrix() const {
    Matrix4x4 matrix;
    
    if (!hProcess || gameBaseAddress == 0) {
        // Return identity matrix as fallback
        for (int i = 0; i < 4; i++) {
            for (int j = 0; j < 4; j++) {
                matrix[i][j] = (i == j) ? 1.0f : 0.0f;
            }
        }
        return matrix;
    }
    
    try {
        // Read view matrix pointer chain
        uintptr_t viewMatrixPtr = GetPointer(gameBaseAddress, Offsets::ViewMatrix);
        if (viewMatrixPtr == 0) return matrix;
        
        // Read the actual matrix
        if (!ReadMemory(viewMatrixPtr, &matrix, sizeof(Matrix4x4))) {
            // Return identity matrix on failure
            for (int i = 0; i < 4; i++) {
                for (int j = 0; j < 4; j++) {
                    matrix[i][j] = (i == j) ? 1.0f : 0.0f;
                }
            }
        }
        
    } catch (...) {
        // Return identity matrix on error
        for (int i = 0; i < 4; i++) {
            for (int j = 0; j < 4; j++) {
                matrix[i][j] = (i == j) ? 1.0f : 0.0f;
            }
        }
    }
    
    return matrix;
}

bool MemoryReader::TestOffsets() const {
    if (!hProcess || gameBaseAddress == 0) return false;
    
    std::cout << "Testing offsets..." << std::endl;
    
    // Test local player
    LocalPlayer player = GetLocalPlayer();
    std::cout << "Local player: " << (player.valid ? "Valid" : "Invalid") 
              << ", Team: " << player.team << std::endl;
    
    // Test view matrix
    Matrix4x4 matrix = GetViewMatrix();
    std::cout << "View matrix: " << matrix[0][0] << ", " << matrix[1][1] 
              << ", " << matrix[2][2] << ", " << matrix[3][3] << std::endl;
    
    // Test entity list
    uintptr_t entityListPtr = GetPointer(gameBaseAddress, Offsets::EntityList);
    std::cout << "Entity list pointer: 0x" << std::hex << entityListPtr << std::dec << std::endl;
    
    return player.valid && entityListPtr != 0;
}