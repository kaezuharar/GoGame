#ifndef BOARD_H
#define BOARD_H

#include <vector>
using namespace std;

enum class StoneColor
{
    EMPTY = 0,
    BLACK = 1,
    WHITE = 2
};

class Board
{
public:
    static const int DEFAULT_SIZE = 19;

    explicit Board(int boardSize = DEFAULT_SIZE);
    void initBoard();
    int getSize() const;
    bool isValidPosition(int row, int col) const;
    bool isEmpty(int row, int col) const;
    StoneColor getStone(int row, int col) const;
    bool placeStone(int row, int col, StoneColor color);
    void printBoardConsole() const;

private:
    int size;
    vector<vector<StoneColor>> grid;
};

#endif