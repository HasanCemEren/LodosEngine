#include "engine/core/lodosEngine.h"
#include <cstdlib>

int main() {
    LodosEngine engine;
    if(!engine.init()) {
        return EXIT_FAILURE;
    }
    bool runresult = engine.run();
    engine.cleanup();
    return runresult ? EXIT_SUCCESS : EXIT_FAILURE;
}