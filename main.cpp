// main.cpp - Entry point
#include <iostream>
#include <thread>
#include <chrono>
#include <string>
#include <vector>
#include <Windows.h>

#include "../include/Memory.h"
#include "../include/Overlay.h"
#include "../include/MathUtils.h"
#include "../include/Offsets.h"

bool running = true;

// Console handler for Ctrl+C
BOOL WINAPI ConsoleHandler(DWORD signal) {
    if (signal == CTRL_C_EVENT) {
        running = false;
        return TRUE;
    }
    return FALSE;
}

int main() {
    std::cout << "=== War Thunder External ESP (Educational) ===" << std::endl;
    std::cout << "Developed for learning purposes only" << std::endl;
    std::cout << "==============================================" << std::endl << std::endl;
    
    // Setup console handler
    SetConsoleCtrlHandler(ConsoleHandler, TRUE);
    
    // Initialize memory reader
    MemoryReader memory;
    
    std::cout << "[1/4] Looking for War Thunder process (aces.exe)..." << std::endl;
    
    // Try to attach to the game process
    if (!memory.Attach("aces.exe")) {
        std::cout << "ERROR: Could not find or attach to War Thunder process!" << std::endl;
        std::cout << "Make sure War Thunder is running and you have administrator privileges." << std::endl;
        std::cout << "Press Enter to exit...";
        std::cin.get();
        return 1;
    }
    
    std::cout << "✓ Attached to War Thunder process (PID: " << memory.GetProcessId() << ")" << std::endl;
    
    // Initialize overlay
    Overlay overlay;
    
    std::cout << "[2/4] Creating overlay window..." << std::endl;
    
    if (!overlay.Initialize()) {
        std::cout << "ERROR: Failed to create overlay window!" << std::endl;
        std::cout << "Press Enter to exit...";
        std::cin.get();
        return 1;
    }
    
    std::cout << "✓ Overlay window created successfully" << std::endl;
    
    std::cout << "[3/4] Reading game memory structures..." << std::endl;
    
    // Verify we can read from the game
    uintptr_t gameBase = memory.GetModuleBase("aces.exe");
    if (gameBase == 0) {
        std::cout << "WARNING: Could not get game base address!" << std::endl;
    } else {
        std::cout << "✓ Game base address: 0x" << std::hex << gameBase << std::dec << std::endl;
    }
    
    std::cout << "[4/4] ESP system ready!" << std::endl;
    std::cout << std::endl;
    std::cout << "Controls:" << std::endl;
    std::cout << "  • Press Ctrl+C to exit" << std::endl;
    std::cout << "  • Overlay is transparent - switch to War Thunder window" << std::endl;
    std::cout << "  • Red boxes = Enemy vehicles" << std::endl;
    std::cout << "  • Blue boxes = Friendly vehicles" << std::endl;
    std::cout << std::endl;
    std::cout << "Starting ESP loop..." << std::endl;
    
    // Performance tracking
    int frameCount = 0;
    auto lastFpsTime = std::chrono::steady_clock::now();
    
    // Main ESP loop
    while (running) {
        auto frameStart = std::chrono::steady_clock::now();
        
        // Clear the overlay
        overlay.BeginDraw();
        
        try {
            // Get game data
            auto vehicles = memory.GetVehicles();
            auto viewMatrix = memory.GetViewMatrix();
            auto localPlayer = memory.GetLocalPlayer();
            
            // Draw each vehicle
            for (const auto& vehicle : vehicles) {
                if (vehicle.valid && !vehicle.isDestroyed) {
                    // Convert 3D world position to 2D screen position
                    Vec2 screenPos = MathUtils::WorldToScreen(
                        vehicle.position, 
                        viewMatrix,
                        overlay.GetWidth(),
                        overlay.GetHeight()
                    );
                    
                    // Check if position is on screen
                    if (screenPos.x >= 0 && screenPos.x < overlay.GetWidth() &&
                        screenPos.y >= 0 && screenPos.y < overlay.GetHeight()) {
                        
                        // Draw based on team
                        if (vehicle.team != localPlayer.team) {
                            // Enemy - red
                            overlay.DrawVehicleBox(screenPos, 1);
                        } else if (vehicle.team == localPlayer.team && vehicle.entityAddress != localPlayer.entityAddress) {
                            // Friendly (not self) - blue
                            overlay.DrawVehicleBox(screenPos, 2);
                        }
                    }
                }
            }
            
            // Draw information overlay
            overlay.DrawInfo(
                frameCount,
                vehicles.size(),
                memory.GetProcessId()
            );
            
        } catch (const std::exception& e) {
            std::cout << "ERROR in main loop: " << e.what() << std::endl;
        }
        
        // Finish drawing
        overlay.EndDraw();
        
        // Calculate FPS
        frameCount++;
        auto now = std::chrono::steady_clock::now();
        auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(now - lastFpsTime);
        
        if (elapsed.count() >= 1) {
            std::cout << "\rFPS: " << frameCount << " | Vehicles: " << memory.GetLastVehicleCount() 
                      << " | Memory reads: " << memory.GetReadCount() << "          ";
            std::cout.flush();
            
            frameCount = 0;
            lastFpsTime = now;
        }
        
        // Frame rate limiting (approx 60 FPS)
        auto frameEnd = std::chrono::steady_clock::now();
        auto frameTime = std::chrono::duration_cast<std::chrono::milliseconds>(frameEnd - frameStart);
        
        if (frameTime.count() < 16) {
            std::this_thread::sleep_for(std::chrono::milliseconds(16 - frameTime.count()));
        }
    }
    
    std::cout << std::endl << std::endl;
    std::cout << "ESP stopped. Cleaning up..." << std::endl;
    
    // Cleanup
    overlay.Cleanup();
    
    std::cout << "Goodbye!" << std::endl;
    return 0;
}