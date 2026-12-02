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

    boardHistory.clear();
    boardHistory.insert(serialize());
}

int Board::getSize() const
{
    return size;
}

std::string Board::serialize() const
{
    std::string state;
    state.reserve(size * size);
    for(int r = 0; r < size; r++)
    {
        for(int c = 0; c < size; c++)
        {
            if(grid[r][c] == StoneColor::BLACK)
            {
                state.push_back('B');
            }
            else if(grid[r][c] == StoneColor::WHITE){
                state.push_back('W');
            }
            else{
                state.push_back('.');
            }
        }
    }
    return state;
}

bool Board::isValidPosition(int row, int col, StoneColor color) const
{
    if (row < 0 || row >= size || col < 0 || col >= size)
    {
        return false;
    }

    // khong truyen mau quan, chi kiem tra toa do
    if (color == StoneColor::EMPTY)
    {
        return true;
    }

    if (color != StoneColor::BLACK && color != StoneColor::WHITE)
    {
        return false;
    }

    if (grid[row][col] != StoneColor::EMPTY)
    {
        return false;
    }
    return true;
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
    // kiem tra mau quan, toa do, o trong
    if (color == StoneColor::EMPTY || !isValidPosition(row, col, color))
    {
        return false;
    }
    // sao luu de co the hoan tac neu vi pham tu sat hoac superKO
    std::vector<std::vector<StoneColor>> previousGrid = grid;
    grid[row][col] = color;

    StoneColor opponent = (color == StoneColor::BLACK)
                              ? StoneColor::WHITE
                              : StoneColor::BLACK;

    std::vector<Position> capturedStones;

    // tim va bat cac nhom doi phuong het khi
    for (int direction = 0; direction < 4; ++direction)
    {
        int r = row + dr[direction];
        int c = col + dc[direction];

        if (!isValidPosition(r, c) || grid[r][c] != opponent)
        {
            continue;
        }

        std::vector<Position> enemyGroup;
        int enemyLiberties = getGroupAndLiberties(r, c, enemyGroup);

        if (enemyLiberties == 0)
        {
            for (int i = 0; i < static_cast<int>(enemyGroup.size()); ++i)
            {
                Position captured = enemyGroup[i];

                grid[captured.row][captured.col] = StoneColor::EMPTY;
                capturedStones.push_back(captured);
            }
        }
    }

    // bat quan doi phuong truoc, sau do moi kiem tra tu sat.
    std::vector<Position> ownGroup;
    int ownLiberties = getGroupAndLiberties(row, col, ownGroup);
    if (ownLiberties == 0)
    {
        grid = previousGrid;
        return false;
    }

    //kiem tra superKO

    std::string nextState = serialize();
    if(boardHistory.find(nextState) != boardHistory.end())
    {
        grid = previousGrid;
        return false;
    }
    boardHistory.insert(nextState);
    return true;
}

int Board::getGroupAndLiberties(int row, int col,
                                std::vector<Position> &group) const
{
    group.clear();

    if (!isValidPosition(row, col) || isEmpty(row, col))
    {
        return 0;
    }

    std::vector<std::vector<bool>> visited(
        size, std::vector<bool>(size, false));

    std::vector<std::vector<bool>> countedLiberties(
        size, std::vector<bool>(size, false));

    std::queue<Position> pending;

    StoneColor groupColor = grid[row][col];
    int libertyCount = 0;

    pending.push({row, col});
    visited[row][col] = true;

    while (!pending.empty())
    {
        Position current = pending.front();
        pending.pop();

        group.push_back(current);

        for (int direction = 0; direction < 4; ++direction)
        {
            int r = current.row + dr[direction];
            int c = current.col + dc[direction];

            if (!isValidPosition(r, c))
            {
                continue;
            }

            if (grid[r][c] == StoneColor::EMPTY)
            {
                if (!countedLiberties[r][c])
                {
                    countedLiberties[r][c] = true;
                    ++libertyCount;
                }
            }
            else if (grid[r][c] == groupColor && !visited[r][c])
            {
                visited[r][c] = true;
                pending.push({r, c});
            }
        }
    }

    return libertyCount;
}

int Board::countLiberties(int row, int col) const
{
    std::vector<Position> group;
    return getGroupAndLiberties(row, col, group);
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
            {
                symbol = 'B';
            }
            else if (grid[r][c] == StoneColor::WHITE)
            {
                symbol = 'W';
            }
            std::cout << " " << symbol << " ";
        }
        std::cout << "\n";
    }
}