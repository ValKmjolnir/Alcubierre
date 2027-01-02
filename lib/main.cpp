#include "game.hpp"
#include "utils/game_config.hpp"
#include "utils/log.hpp"

int main() {
    init_logging();
    game_config::singleton().load();
    game{}.run();
    return 0;
}
