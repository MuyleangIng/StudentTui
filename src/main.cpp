#include "TuiApp.hpp"

#include <exception>
#include <iostream>

int main() {
    try {
        TuiApp app;
        return app.run();
    } catch (const std::exception& ex) {
        std::cerr << "StudentTUI failed: " << ex.what() << '\n';
        return 1;
    }
}

