// Memory.h - Memory reading interface
#pragma once

#include <Windows.h>
#include <vector>
#include <cstdint>
#include "Structs.h"

class MemoryReader {
private:
    HANDLE hProcess;
    DWORD processId;
    uintptr_t gameBaseAddress;
    
    // Statistics
    mutable int readCount;
    int lastVehicleCount;
    
    // Helper functions
    bool ReadMemory(uintptr_t address, void* buffer, size_t size) const;
    uintptr_t GetPointer(uintptr_t base, const std::vector<uintptr_t>& offsets) const;
    
public:
    MemoryReader();
    ~MemoryReader();
    
    // Main functionality
    bool Attach(const char* processName);
    void Detach();
    
    // Getters
    DWORD GetProcessId() const;
    uintptr_t GetModuleBase(const char* moduleName);
    int GetReadCount() const;
    int GetLastVehicleCount() const;
    
    // Game data reading
    LocalPlayer GetLocalPlayer() const;
    std::vector<VehicleEntity> GetVehicles(int maxEntities = 128);
    Matrix4x4 GetViewMatrix() const;
    
    // Offset verification
    bool TestOffsets() const;
    
private:
    // Memory reading with error handling
    template<typename T>
    bool Read(uintptr_t address, T& value) const {
        return ReadMemory(address, &value, sizeof(T));
    }
};