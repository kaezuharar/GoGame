#ifndef BOARD_H
#define BOARD_H

#include <cstdint>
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

    struct ScoreResult
    {
        int blackStones = 0;
        int whiteStones = 0;
        int blackTerritory = 0;
        int whiteTerritory = 0;
        int neutralPoints = 0;
        double komi = DEFAULT_KOMI;
        double blackTotal = 0.0;
        double whiteTotal = 0.0;
        StoneColor winner = StoneColor::EMPTY;
    };

    static const int DEFAULT_SIZE = 19;
    static constexpr double DEFAULT_KOMI = 7.5;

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
    const std::unordered_set<std::string> &getBoardHistory() const;
    bool loadState(int boardSize, const std::string &serializedBoard, const std::vector<std::string> &history);

    ScoreResult calculateChineseScore(
        double komi = DEFAULT_KOMI,
        const std::vector<uint8_t> &deadMask = {}) const;

    void printBoardConsole() const;

private:
    int size;
    std::vector<std::vector<StoneColor>> grid;
    
    std::unordered_set<std::string> boardHistory;
};

#endif