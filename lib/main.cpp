#include "game.hpp"
#include "utils/log.hpp"

int main() {
    init_logging();
    game{}.run();
    return 0;
}
