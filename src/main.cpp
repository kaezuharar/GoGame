#include "../include/Game.h"
#include "../include/UI.h"

int main()
{
    Game game(19, GameMode::TWO_PLAYER);

    UI ui(game);
    ui.run();

    return 0;
}