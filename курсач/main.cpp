#define NOMINMAX
#include "CostSystemApp.hpp"
#include <clocale>
#include <exception>
#include <iostream>

#if defined(_WIN32)
#include <windows.h>
#endif

int main() {
#if defined(_WIN32)
    SetConsoleCP(1251);
    SetConsoleOutputCP(1251);
#endif
    std::setlocale(LC_ALL, "Russian");

    try {
        cost_calc::CostSystemApp app("data");
        app.run();
    }
    catch (const std::exception& ex) {
        std::cerr << "\n[FATAL] " << ex.what() << "\n";
        std::cin.get();
        return 1;
    }
    catch (...) {
        std::cerr << "\n[FATAL] Unknown exception\n";
        std::cin.get();
        return 1;
    }
    return 0;
}