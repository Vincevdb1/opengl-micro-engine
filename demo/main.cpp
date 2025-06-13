#include <exception>
#include <iostream>

#include "rollercoaster_demo.h"

int main() {
    try {
        demo::RollercoasterDemo app;
        return app.run();
    } catch (const std::exception &e) {
        std::cerr << e.what() << std::endl;
        return 1;
    }
}
