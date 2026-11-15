// AI-assisted: see AI03 in the README.md shipped with this patch.
#ifndef BOARD_H
#define BOARD_H

#include <vector>

enum class StoneColor
{
    EMPTY = 0,
    BLACK = 1,
    WHITE = 2
};

class Board
{
public:
    struct Position
    {
        int row;
        int col;
    };

    static const int DEFAULT_SIZE = 19;

    explicit Board(int boardSize = DEFAULT_SIZE);
    void initBoard();
    int getSize() const;
    bool isValidPosition(int row, int col) const;
    bool isEmpty(int row, int col) const;
    StoneColor getStone(int row, int col) const;

    // Returns the number of unique liberties; fills group with connected stones.
    int getGroupAndLiberties(int row, int col, std::vector<Position> &group) const;
    int countLiberties(int row, int col) const;

    bool placeStone(int row, int col, StoneColor color);
    void printBoardConsole() const;

private:
    int size;
    std::vector<std::vector<StoneColor>> grid;
};

#endif
