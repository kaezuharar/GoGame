#include "Game.h"
#include "UI.h"

int main()
{
    Game game(19, GameMode::TWO_PLAYER);

    UI ui(game);
    ui.run();

    return 0;
}