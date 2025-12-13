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

//Console handler for Ctrl+C
BOOL WINAPI ConsoleHandler(DWORD signal) {
    if (signal == CTRL_C_EVENT) {
        running = false;
        return TRUE;
    }
    return FALSE;
}

int main() {
    std ::cout << "Starting application..." << std::endl;

    //Setup console handler
    SetConsoleCtrlHandler(ConsolHandler, TRUE);

    //Initialize memory reader
    MemoryReader memory;

    std::cout << "[1/4] Looking for War Thunder process (aces.exe)..." << std::endl;

    //Try to attach to War Thunder process
    if (!memory.AttachProcess("aces.exe")) {
        std::cout << "Failed to find or attach to War Thunder process." << std::endl;
        std::cout << "Make sure War Thunder is running and you have administrator priveledges." <<std::endl;
        std::cout << "Press Enter to exit.";
        std::cin.get();
        return 1;
    }

    std::cout << "Attached to War Thunder process (PID: " << memory.GetProcessId() << ")" << std::end;l;

    // Initialize overlay
    Overlay overlay;
    std::cout << "[2/4] Creating overlay window..." << std::endl;

    if (!overlay.Initialize()) {
        std::cout << "ERRORL Failed to create overlay window." << std::endl;
        std::cout << "Press Enter to exit.";
        std::cin.get();
        return 1;
    }

    std::cout << "Overlay window created successfully." << std::endl;

    std::cout << "[3/4] Reading game memory structures..." << std::endl;

    // Verify we can read from the game
    uintptr_t gameBase = memory.GetModuleBase("aces.exe");
    if (gameBase == 0) {
        std::cout << "Failed to read game base address" << std::endl;
    } else {
        std::cout << "Game base address: 0x" << std::hex << gameBase << std::dec << std::endl;
    }

    std::cout << "[4/4] ESP system ready. Enjoy!" << std::endl;
    std::cout << std::endl;
    std ::cout << "Controls:" << std::endl;
    std::cout << " Ctrl+C to exit" << std::endl;
    std::cout << "Overlay is transparent - switch to War Thunder window" << std::endl;
    std::cout << "Red boxes = Enemies" << std::endl;
    std::cout << "Blue boxes = Friendly" << std::endl;
    std::cout << std:endl;
    std::cout << "Starting ESP loop..." << std::endl;

    //Performance tracking
    int frameCount = 0;
    auto lastFpsTime = std::chrono::steady_clock::now();

    //Main ESP loop
    while (running) {
        auto frameStart = std::chrono::steady_clock::now();

        // Clear the overlay
        overlay.BeginDraw();

        try {
            auto vehicles = memory.GetVehicles();
            auto viewMatrix = memory.GetViewMatrix();
            auto localPlayer = memory.GetLocalPlayer();

            // Draw each vehicle 
            for (const auto& vehicle : vehicles) {
                if (vehicle.valid && !vehicle.isDestroued) {
                    // Convert 3D world position to 2D screen position
                    Vec2 screenPos = MathUtils::WorldToScreen(
                        vehicle.position,
                        viewMatrix,
                        overlay.GetWidth(),
                        overlay.GetHeight()
                    );

                    //Check if position is on screen
                    if (screenPos.x >= 0 && screenPos.x < overlay.GetWidth() && screenPos.y >= 0 && screenPos.y < overlay.GetHeight()) {
                        //Draw based on team
                        if (vehicle.team != localPlayer.team) {
                            // Enemy -red
                            overlay.DrawVehicleBox(screenPos, 1);
                        } else if (vehicle.team == localPlayer.team && vehicle.entityAddress != localPlayer.entityAddress) {
                            // Friendly - blue
                            overlay.DrawVehicleBox(screenPos, 2);
                        }
                        }
                    }
                }

                //Draw information overlay
            }
        }
    }
}