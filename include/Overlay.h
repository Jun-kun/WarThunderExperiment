// Overlay.h - Overlay drawing interface
#pragma once

#include <Windows.h>
#include <string>
#include "Structs.h"

class Overlay {
private:
    HWND hwndOverlay;
    HWND hwndTarget;
    HDC hdcBuffer;
    HBITMAP hBitmap;
    RECT clientRect;
    
    int width;
    int height;
    
    // Colors
    COLORREF colorEnemy;
    COLORREF colorFriendly;
    COLORREF colorText;
    COLORREF colorBackground;
    
    // Font
    HFONT hFont;
    
    // Performance tracking
    float fps;
    int frameCount;
    DWORD lastFpsTime;
    
public:
    Overlay();
    ~Overlay();
    
    bool Initialize();
    void Cleanup();
    
    // Drawing functions
    void BeginDraw();
    void EndDraw();
    
    // Drawing primitives
    void DrawVehicleBox(const Vec2& screenPos, int team);
    void DrawLine(const Vec2& start, const Vec2& end, COLORREF color, int thickness = 1);
    void DrawRectangle(int x, int y, int width, int height, COLORREF color, bool filled = false);
    void DrawText(int x, int y, const std::string& text, COLORREF color);
    void DrawCircle(int x, int y, int radius, COLORREF color, bool filled = false);
    
    // Info display
    void DrawInfo(int currentFps, int vehicleCount, DWORD processId);
    
    // Getters
    int GetWidth() const;
    int GetHeight() const;
    
private:
    bool CreateOverlayWindow();
    bool FindTargetWindow();
    void UpdateWindowPosition();
    
    // Helper functions
    COLORREF GetTeamColor(int team) const;
};