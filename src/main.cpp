#include "../include/Game.h"
#include "../include/UI.h"

int main()
{
    Game game(19, GameMode::TWO_PLAYER);

    UI ui(1000, 760);
    ui.run(game);

    return 0;
}