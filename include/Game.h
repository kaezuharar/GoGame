#ifndef GAME_H
#define GAME_H

#include "Board.h"
#include <string>
using namespace std;

enum class GameMode
{
    TWO_PLAYER = 0,
    PLAYER_VS_AI = 1
};

class Game
{
public:
    explicit Game(int boardSize = Board::DEFAULT_SIZE, GameMode gameMode = GameMode::TWO_PLAYER);
    void resetGame();
    bool makeMove(int row, int col);
    void switchTurn();
    StoneColor getCurrentTurn() const;
    string getCurrentTurnString() const;
    const Board &getBoard() const;
    Board &getBoard();
    int getMoveCount() const;
    void setGameMode(GameMode newMode);
    GameMode getGameMode() const;

private:
    Board board;
    StoneColor currentTurn;
    GameMode mode;
    int moveCount;
};

#endif