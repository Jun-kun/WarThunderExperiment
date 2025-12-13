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
}