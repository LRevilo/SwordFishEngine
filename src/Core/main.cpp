#include "Application.h"
#include "Log.h"
#include <iostream>
#include <exception>

int main() {
    Log::Init();

    Application App;
    try {  App.Run(); }
    catch (const std::exception& e) {
        std::cerr << "CRITICAL ERROR: " << e.what() << std::endl; 
        return EXIT_FAILURE;
    }
    spdlog::shutdown();
    return EXIT_SUCCESS;
}