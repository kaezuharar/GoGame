#include "Board.h"
#include <iostream>

Board::Board(int boardSize) : size(boardSize)
{
    if (size <= 0)
    {
        size = DEFAULT_SIZE;
    }
    initBoard();
}

void Board::initBoard()
{
    grid.assign(size, std::vector<StoneColor>(size, StoneColor::EMPTY));
}

int Board::getSize() const
{
    return size;
}

bool Board::isValidPosition(int row, int col) const
{
    return (row >= 0 && row < size && col >= 0 && col < size);
}

bool Board::isEmpty(int row, int col) const
{
    if (!isValidPosition(row, col))
    {
        return false;
    }
    return grid[row][col] == StoneColor::EMPTY;
}

StoneColor Board::getStone(int row, int col) const
{
    if (!isValidPosition(row, col))
    {
        return StoneColor::EMPTY;
    }
    return grid[row][col];
}

bool Board::placeStone(int row, int col, StoneColor color)
{
    if (color == StoneColor::EMPTY || !isEmpty(row, col))
    {
        return false;
    }
    grid[row][col] = color;
    return true;
}

void Board::printBoardConsole() const
{
    std::cout << "   ";
    for (int c = 0; c < size; ++c)
    {
        std::cout << (c < 10 ? " " : "") << c << " ";
    }
    std::cout << "\n";

    for (int r = 0; r < size; ++r)
    {
        std::cout << (r < 10 ? " " : "") << r << " ";
        for (int c = 0; c < size; ++c)
        {
            char symbol = '.';
            if (grid[r][c] == StoneColor::BLACK)
                symbol = 'B';
            else if (grid[r][c] == StoneColor::WHITE)
                symbol = 'W';
            std::cout << " " << symbol << " ";
        }
        std::cout << "\n";
    }
}