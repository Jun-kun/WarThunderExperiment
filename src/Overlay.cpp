// Overlay.cpp - Overlay drawing implementation
#include "../include/Overlay.h"
#include <iostream>
#include <sstream>
#include <iomanip>
#include <cmath>

Overlay::Overlay() 
    : hwndOverlay(nullptr), hwndTarget(nullptr), hdcBuffer(nullptr), 
      hBitmap(nullptr), hFont(nullptr), width(0), height(0),
      fps(0.0f), frameCount(0), lastFpsTime(0) {
    
    // Initialize colors
    colorEnemy = RGB(255, 50, 50);      // Red
    colorFriendly = RGB(50, 150, 255);  // Blue
    colorText = RGB(255, 255, 255);     // White
    colorBackground = RGB(0, 0, 0);     // Black (transparent)
    
    memset(&clientRect, 0, sizeof(RECT));
}

Overlay::~Overlay() {
    Cleanup();
}

int Overlay::GetWidth() const {
    return width;
}

int Overlay::GetHeight() const {
    return height;
}

bool Overlay::Initialize() {
    Cleanup(); // Ensure clean state
    
    // Find the target window (War Thunder)
    if (!FindTargetWindow()) {
        return false;
    }
    
    // Create overlay window
    if (!CreateOverlayWindow()) {
        return false;
    }
    
    // Create font
    hFont = CreateFontA(
        18, 0, 0, 0, FW_NORMAL,
        FALSE, FALSE, FALSE,
        ANSI_CHARSET, OUT_DEFAULT_PRECIS,
        CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
        DEFAULT_PITCH | FF_DONTCARE,
        "Arial"
    );
    
    if (!hFont) {
        Cleanup();
        return false;
    }
    
    // Get window dimensions
    GetClientRect(hwndOverlay, &clientRect);
    width = clientRect.right - clientRect.left;
    height = clientRect.bottom - clientRect.top;
    
    // Create double buffer
    HDC hdcScreen = GetDC(hwndOverlay);
    hdcBuffer = CreateCompatibleDC(hdcScreen);
    hBitmap = CreateCompatibleBitmap(hdcScreen, width, height);
    SelectObject(hdcBuffer, hBitmap);
    ReleaseDC(hwndOverlay, hdcScreen);
    
    // Initialize FPS timer
    lastFpsTime = GetTickCount();
    
    return true;
}

void Overlay::Cleanup() {
    if (hFont) {
        DeleteObject(hFont);
        hFont = nullptr;
    }
    
    if (hBitmap) {
        DeleteObject(hBitmap);
        hBitmap = nullptr;
    }
    
    if (hdcBuffer) {
        DeleteDC(hdcBuffer);
        hdcBuffer = nullptr;
    }
    
    if (hwndOverlay && IsWindow(hwndOverlay)) {
        DestroyWindow(hwndOverlay);
    }
    
    hwndOverlay = nullptr;
    hwndTarget = nullptr;
    width = height = 0;
}

bool Overlay::FindTargetWindow() {
    hwndTarget = FindWindowA(nullptr, "War Thunder");
    if (!hwndTarget) {
        // Try alternative window names
        hwndTarget = FindWindowA(nullptr, "aces");
        if (!hwndTarget) {
            return false;
        }
    }
    
    return true;
}

bool Overlay::CreateOverlayWindow() {
    // Get target window position and size
    RECT targetRect;
    GetWindowRect(hwndTarget, &targetRect);
    
    // Register window class
    WNDCLASSEXA wc = {};
    wc.cbSize = sizeof(WNDCLASSEXA);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = DefWindowProcA;
    wc.hInstance = GetModuleHandle(nullptr);
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)CreateSolidBrush(colorBackground);
    wc.lpszClassName = "WarThunderESPOverlay";
    
    if (!RegisterClassExA(&wc)) {
        return false;
    }
    
    // Create overlay window
    hwndOverlay = CreateWindowExA(
        WS_EX_TOPMOST | WS_EX_TRANSPARENT | WS_EX_LAYERED | WS_EX_TOOLWINDOW,
        "WarThunderESPOverlay",
        "War Thunder ESP Overlay",
        WS_POPUP,
        targetRect.left,
        targetRect.top,
        targetRect.right - targetRect.left,
        targetRect.bottom - targetRect.top,
        nullptr,
        nullptr,
        GetModuleHandle(nullptr),
        nullptr
    );
    
    if (!hwndOverlay) {
        return false;
    }
    
    // Set window transparency
    SetLayeredWindowAttributes(hwndOverlay, colorBackground, 0, LWA_COLORKEY);
    
    // Show window
    ShowWindow(hwndOverlay, SW_SHOW);
    UpdateWindow(hwndOverlay);
    
    return true;
}

void Overlay::UpdateWindowPosition() {
    if (!hwndTarget || !IsWindow(hwndTarget)) {
        if (!FindTargetWindow()) {
            return;
        }
    }
    
    RECT targetRect;
    GetWindowRect(hwndTarget, &targetRect);
    
    // Update overlay position and size
    SetWindowPos(
        hwndOverlay,
        HWND_TOPMOST,
        targetRect.left,
        targetRect.top,
        targetRect.right - targetRect.left,
        targetRect.bottom - targetRect.top,
        SWP_SHOWWINDOW
    );
    
    // Update dimensions
    GetClientRect(hwndOverlay, &clientRect);
    width = clientRect.right - clientRect.left;
    height = clientRect.bottom - clientRect.top;
}

void Overlay::BeginDraw() {
    // Update window position to follow game window
    UpdateWindowPosition();
    
    // Clear buffer
    HBRUSH hBrush = CreateSolidBrush(colorBackground);
    FillRect(hdcBuffer, &clientRect, hBrush);
    DeleteObject(hBrush);
    
    // Select font
    SelectObject(hdcBuffer, hFont);
    SetBkMode(hdcBuffer, TRANSPARENT);
}

void Overlay::EndDraw() {
    // Copy buffer to screen
    HDC hdcScreen = GetDC(hwndOverlay);
    BitBlt(hdcScreen, 0, 0, width, height, hdcBuffer, 0, 0, SRCCOPY);
    ReleaseDC(hwndOverlay, hdcScreen);
    
    // Update FPS
    frameCount++;
    DWORD currentTime = GetTickCount();
    DWORD elapsed = currentTime - lastFpsTime;
    
    if (elapsed >= 1000) {
        fps = (frameCount * 1000.0f) / elapsed;
        frameCount = 0;
        lastFpsTime = currentTime;
    }
}

void Overlay::DrawVehicleBox(const Vec2& screenPos, int team) {
    if (team != 1 && team != 2) return;
    
    COLORREF color = GetTeamColor(team);
    
    // Draw bounding box
    int boxWidth = 40;
    int boxHeight = 60;
    
    // Draw outline
    DrawRectangle(
        (int)screenPos.x - boxWidth/2,
        (int)screenPos.y - boxHeight/2,
        boxWidth,
        boxHeight,
        color,
        false
    );
    
    // Draw team indicator
    std::string teamText = (team == 1) ? "E" : "F";
    DrawText((int)screenPos.x - 5, (int)screenPos.y + boxHeight/2 + 5, teamText, color);
}

void Overlay::DrawLine(const Vec2& start, const Vec2& end, COLORREF color, int thickness) {
    HPEN hPen = CreatePen(PS_SOLID, thickness, color);
    HPEN hOldPen = (HPEN)SelectObject(hdcBuffer, hPen);
    
    MoveToEx(hdcBuffer, (int)start.x, (int)start.y, nullptr);
    LineTo(hdcBuffer, (int)end.x, (int)end.y);
    
    SelectObject(hdcBuffer, hOldPen);
    DeleteObject(hPen);
}

void Overlay::DrawRectangle(int x, int y, int width, int height, COLORREF color, bool filled) {
    HBRUSH hBrush = nullptr;
    HPEN hPen = CreatePen(PS_SOLID, 2, color);
    HPEN hOldPen = (HPEN)SelectObject(hdcBuffer, hPen);
    
    if (filled) {
        hBrush = CreateSolidBrush(color);
        HBRUSH hOldBrush = (HBRUSH)SelectObject(hdcBuffer, hBrush);
        
        Rectangle(hdcBuffer, x, y, x + width, y + height);
        
        SelectObject(hdcBuffer, hOldBrush);
        DeleteObject(hBrush);
    } else {
        // Draw four lines for outline
        DrawLine(Vec2(x, y), Vec2(x + width, y), color, 2);
        DrawLine(Vec2(x + width, y), Vec2(x + width, y + height), color, 2);
        DrawLine(Vec2(x + width, y + height), Vec2(x, y + height), color, 2);
        DrawLine(Vec2(x, y + height), Vec2(x, y), color, 2);
    }
    
    SelectObject(hdcBuffer, hOldPen);
    DeleteObject(hPen);
}

void Overlay::DrawText(int x, int y, const std::string& text, COLORREF color) {
    SetTextColor(hdcBuffer, color);
    TextOutA(hdcBuffer, x, y, text.c_str(), (int)text.length());
}

void Overlay::DrawCircle(int x, int y, int radius, COLORREF color, bool filled) {
    HBRUSH hBrush = nullptr;
    HPEN hPen = CreatePen(PS_SOLID, 2, color);
    HPEN hOldPen = (HPEN)SelectObject(hdcBuffer, hPen);
    
    if (filled) {
        hBrush = CreateSolidBrush(color);
        HBRUSH hOldBrush = (HBRUSH)SelectObject(hdcBuffer, hBrush);
        
        Ellipse(hdcBuffer, x - radius, y - radius, x + radius, y + radius);
        
        SelectObject(hdcBuffer, hOldBrush);
        DeleteObject(hBrush);
    } else {
        Arc(hdcBuffer, x - radius, y - radius, x + radius, y + radius,
            x - radius, y, x - radius, y);
    }
    
    SelectObject(hdcBuffer, hOldPen);
    DeleteObject(hPen);
}

void Overlay::DrawInfo(int currentFps, int vehicleCount, DWORD processId) {
    // Draw info box at top-left corner
    int infoX = 10;
    int infoY = 10;
    
    // Background for info box
    DrawRectangle(infoX - 5, infoY - 5, 250, 100, RGB(30, 30, 30), true);
    
    // Draw info text
    SetTextColor(hdcBuffer, colorText);
    
    std::ostringstream info;
    info << "War Thunder ESP (Educational)" << std::endl;
    info << "FPS: " << currentFps << std::endl;
    info << "Vehicles: " << vehicleCount << std::endl;
    info << "PID: " << processId << std::endl;
    info << "E = Enemy | F = Friendly";
    
    std::string infoStr = info.str();
    std::string line;
    std::istringstream stream(infoStr);
    int lineHeight = 20;
    
    while (std::getline(stream, line)) {
        DrawText(infoX, infoY, line, colorText);
        infoY += lineHeight;
    }
    
    // Draw legend
    int legendY = height - 80;
    DrawRectangle(10, legendY - 5, 150, 70, RGB(30, 30, 30), true);
    
    DrawText(15, legendY, "Legend:", RGB(255, 255, 255));
    DrawRectangle(15, legendY + 20, 10, 10, colorEnemy, true);
    DrawText(30, legendY + 20, "Enemy", colorText);
    DrawRectangle(15, legendY + 40, 10, 10, colorFriendly, true);
    DrawText(30, legendY + 40, "Friendly", colorText);
}

COLORREF Overlay::GetTeamColor(int team) const {
    switch (team) {
        case 1: return colorEnemy;      // Red team
        case 2: return colorFriendly;   // Blue team
        default: return RGB(128, 128, 128); // Gray for unknown
    }
}