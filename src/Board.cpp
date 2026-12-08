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

    auto idx = [&](int r, int c) -> int
    {
        return r * size + c;
    };

    std::vector<uint8_t> visited(size * size, 0);
    std::vector<uint8_t> countedLiberties(size * size, 0);

    std::queue<Position> pending;

    StoneColor groupColor = grid[row][col];
    int libertyCount = 0;

    pending.push({row, col});
    visited[idx(row, col)] = true;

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
                if (!countedLiberties[idx(r, c)])
                {
                    countedLiberties[idx(r, c)] = true;
                    ++libertyCount;
                }
            }
            else if (grid[r][c] == groupColor && !visited[idx(r, c)])
            {
                visited[idx(r, c)] = true;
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

Board::ScoreResult Board::calculateChineseScore(
    double komi, 
    const std::vector<uint8_t> &deadMask) const
{
    ScoreResult result;
    result.komi = komi;

    bool hasValidMask = (static_cast<int>(deadMask.size()) == size * size);
    
    auto idx = [&](int r, int c) -> int
    {
        return r * size + c;
    };

    auto getEffectiveStone = [&](int r, int c) -> StoneColor
    {
        if(hasValidMask && deadMask[idx(r, c)] != 0){
            return StoneColor::EMPTY;
        }
        return grid[r][c];
    };

    std::vector<uint8_t> visited(size * size, 0);

    for(int r = 0; r < size; r++){
        for(int c = 0; c < size; c++){
            StoneColor cell = getEffectiveStone(r, c);

            if(cell == StoneColor::BLACK){
                result.blackStones++;
                continue;
            }

            if(cell == StoneColor::WHITE){
                result.whiteStones++;
                continue;
            }

            if(visited[idx(r, c)] != 0) continue;

            std::queue<Position> pending;
            pending.push({r, c});
            visited[idx(r, c)] = 1;

            int regionSize = 0;
            bool touchesBlack = false;
            bool touchesWhite = false;

            while(!pending.empty())
            {
                Position current = pending.front();
                pending.pop();
                ++regionSize;
                for(int direction = 0; direction < 4; direction++)
                {
                    int nr = current.row + dr[direction];
                    int nc = current.col + dc[direction];

                    if(!isValidPosition(nr, nc)) continue;

                    StoneColor neighbor = getEffectiveStone(nr, nc);
                    if(neighbor == StoneColor::BLACK)
                    {
                        touchesBlack = true;
                    }
                    else if(neighbor == StoneColor::WHITE)
                    {
                        touchesWhite = true;
                    }
                    else if (visited[idx(nr, nc)] == 0)
                    {
                        visited[idx(nr, nc)] = 1;
                        pending.push({nr, nc});
                    }
                }
            }
            if(touchesBlack && !touchesWhite)
            {
                result.blackTerritory += regionSize;
            }
            else if (touchesWhite && !touchesBlack)
            {
                result.whiteTerritory += regionSize;
            }
            else
            {
                result.neutralPoints += regionSize;
            }
        }
    }

    result.blackTotal = static_cast<double>(result.blackStones + result.blackTerritory);
    result.whiteTotal = static_cast<double>(result.whiteStones + result.whiteTerritory) + komi;

    if (result.blackTotal > result.whiteTotal)
    {
        result.winner = StoneColor::BLACK;
    }
    else if (result.whiteTotal > result.blackTotal)
    {
        result.winner = StoneColor::WHITE;
    }
    else
    {
        result.winner = StoneColor::EMPTY;
    }

    return result;
}

const std::unordered_set<std::string> &Board::getBoardHistory() const
{
    return boardHistory;
}

bool Board::loadState(int boardSize, const std::string &serializedBoard, const std::vector<std::string> &history)
{
    if(boardSize <= 0 || boardSize > DEFAULT_SIZE)
    {
        return false;
    }

    const std::size_t expectedLen = static_cast<std::size_t>(boardSize * boardSize);
    if (serializedBoard.size() != expectedLen || history.empty())
    {
        return false;
    }

    std::vector<std::vector<StoneColor>> tempGrid(
        boardSize, std::vector<StoneColor>(boardSize, StoneColor::EMPTY));
    
    for(int r = 0; r < boardSize; r++)
    {
        for(int c = 0; c < boardSize; c++)
        {
            char ch = serializedBoard[static_cast<std::size_t>(r * boardSize + c)];
            if(ch == 'B')
            {
                tempGrid[r][c] = StoneColor::BLACK;
            }
            else if (ch == 'W')
            {
                tempGrid[r][c] = StoneColor::WHITE;
            }
            else if (ch == '.')
            {
                tempGrid[r][c] = StoneColor::EMPTY;
            }
            else
            {
                return false;
            }
        }
    }

    std::unordered_set<std::string> tempHistory;
    tempHistory.reserve(history.size());
    for(const std::string &entry : history)
    {
        if(entry.size() != expectedLen)
        {
            return false;
        }

        for(char ch : entry)
        {
            if(ch != '.' && ch != 'B' && ch != 'W')
            {
                return false;
            }
        }
        tempHistory.insert(entry);
    }
    if (tempHistory.find(serializedBoard) == tempHistory.end())
    {
        return false;
    }

    size = boardSize;
    grid = std::move(tempGrid);
    boardHistory = std::move(tempHistory);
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