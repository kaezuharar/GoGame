#ifndef BOARD_H
#define BOARD_H

#include <string>
#include <vector>
#include <unordered_set>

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

    // EMPTY: chi kiem tra toa do.
    // BLACK/WHITE: kiem tra them o trong va Ko.
    bool isValidPosition(int row, int col,
                         StoneColor color = StoneColor::EMPTY) const;

    bool isEmpty(int row, int col) const;
    StoneColor getStone(int row, int col) const;

    int getGroupAndLiberties(int row, int col,
                            std::vector<Position> &group) const;

    int countLiberties(int row, int col) const;

    bool placeStone(int row, int col, StoneColor color);

    std::string serialize() const;
    void printBoardConsole() const;

private:
    int size;
    std::vector<std::vector<StoneColor>> grid;
    
    std::unordered_set<std::string> boardHistory;
};

#endif