#include "Board.h"
#include <iostream>
#include <queue>

namespace
{
    const int dr[4] = {-1, 1, 0, 0};
    const int dc[4] = {0, 0, -1, 1};
}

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
    std::vector<std::vector<StoneColor>> previousGrid = grid;
    grid[row][col] = color;

    StoneColor opponent = (color == StoneColor::BLACK) ? StoneColor::WHITE : StoneColor::BLACK;

    for(int direction = 0; direction < 4; direction++)
    {
        int r = row + dr[direction];
        int c = col + dc[direction];

        if(!isValidPosition(r, c))
        {
            continue;
        }

        if(grid[r][c] != opponent)
        {
            continue;
        }

        std::vector<Position> enemyGroup;
        bool hasLiberty = findGroup(r, c, enemyGroup);

        if(!hasLiberty)
        {
            for(int i = 0; i < static_cast<int>(enemyGroup.size()); i++)
            {
                int capturedRow = enemyGroup[i].row;
                int capturedCol = enemyGroup[i].col;
                grid[capturedRow][capturedCol] = StoneColor::EMPTY;
            }
        }
    }

    std::vector<Position> ownGroup;
    bool hasLiberty = findGroup(row, col, ownGroup);

    if(!hasLiberty)
    {
        grid = previousGrid;
        return false;
    }
    return true;
}

bool Board::findGroup(int row, int col, std::vector<Position> &group) const
{
    group.clear();
    std::vector<std::vector<bool>> visited(size, std::vector<bool>(size, false));

    std::queue<Position> pending;
    StoneColor groupColor = grid[row][col];
    bool hasLiberty = false;

    pending.push({row, col});
    visited[row][col] = true;
    
    while(!pending.empty())
    {
        Position current = pending.front();
        pending.pop();

        group.push_back(current);
        for(int direction = 0; direction < 4; direction++)
        {
            int r = current.row + dr[direction];
            int c = current.col + dc[direction];

            if(!isValidPosition(r, c))
            {
                continue;
            }

            if(grid[r][c] == StoneColor::EMPTY)
            {
                hasLiberty = true;
            }
            else if(grid[r][c] == groupColor && !visited[r][c])
            {
                visited[r][c] = true;
                pending.push({r, c});
            }
        }
    }

    return hasLiberty;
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