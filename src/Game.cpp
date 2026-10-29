#include "Game.h"
using namespace std;

Game::Game(int boardSize, GameMode gameMode)
    : board(boardSize), currentTurn(StoneColor::BLACK), mode(gameMode), moveCount(0)
{
    resetGame();
}

void Game::resetGame()
{
    board.initBoard();
    currentTurn = StoneColor::BLACK;
    moveCount = 0;
}

bool Game::makeMove(int row, int col)
{
    if (!board.placeStone(row, col, currentTurn))
    {
        return false;
    }

    ++moveCount;
    switchTurn();
    return true;
}

void Game::switchTurn()
{
    if (currentTurn == StoneColor::BLACK)
    {
        currentTurn = StoneColor::WHITE;
    }
    else
    {
        currentTurn = StoneColor::BLACK;
    }
}

StoneColor Game::getCurrentTurn() const
{
    return currentTurn;
}

string Game::getCurrentTurnString() const
{
    return (currentTurn == StoneColor::BLACK) ? "Black's Turn (Player 2)" : "White's Turn (Player 1)";
}

const Board &Game::getBoard() const
{
    return board;
}

Board &Game::getBoard()
{
    return board;
}

int Game::getMoveCount() const
{
    return moveCount;
}

void Game::setGameMode(GameMode newMode)
{
    mode = newMode;
}

GameMode Game::getGameMode() const
{
    return mode;
}