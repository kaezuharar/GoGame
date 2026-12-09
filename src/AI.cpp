#include "AI.h"
#include <random>

namespace
{
    const int dr[4] = {-1, 1, 0, 0};
    const int dc[4] = {0, 0, -1, 1};
    const int diagR[4] = {-1, -1, 1, 1};
    const int diagC[4] = {-1, 1, -1, 1};
}

AI::AI(AIDifficulty level) : difficulty(level) {}

void AI::setDifficulty(AIDifficulty level)
{
    difficulty = level;
}

AIDifficulty AI::getDifficulty() const
{
    return difficulty;
}

StoneColor AI::oppositeColor(StoneColor color)
{
    return (color == StoneColor::BLACK) ? StoneColor::WHITE : StoneColor::BLACK;
}

bool AI::isSimpleEye(const Board &board, int row, int col, StoneColor color)
{
    if (!board.isEmpty(row, col))
    {
        return false;
    }

    for (int d = 0; d < 4; d++)
    {
        int nr = row + dr[d];
        int nc = col + dc[d];

        if (!board.isValidPosition(nr, nc))
        {
            continue;
        }
        if (board.getStone(nr, nc) != color)
        {
            return false;
        }
    }

    const StoneColor enemy = oppositeColor(color);
    int totalDiags = 0;
    int enemyDiags = 0;

    for (int d = 0; d < 4; d++)
    {
        int nr = row + diagR[d];
        int nc = col + diagC[d];
        if (!board.isValidPosition(nr, nc))
        {
            continue;
        }
        ++totalDiags;
        if (board.getStone(nr, nc) == enemy)
        {
            ++enemyDiags;
        }
    }

    if (totalDiags < 4)
    {
        return enemyDiags == 0;
    }
    return enemyDiags <= 1;
}

Board::Position AI::chooseMove(const Board &board,
                               StoneColor aiColor,
                               bool opponentPassed,
                               double komi) const
{
    if (aiColor != StoneColor::BLACK && aiColor != StoneColor::WHITE)
    {
        return {-1, -1};
    }

    return chooseEasyMove(board, aiColor, opponentPassed, komi);
}

Board::Position AI::chooseEasyMove(const Board &board,
                               StoneColor aiColor,
                               bool opponentPassed,
                               double komi) const
{
    if(opponentPassed)
    {
        const Board::ScoreResult score = board.calculateChineseScore(komi);
        const double aiTotal = (aiColor == StoneColor::BLACK) ? score.blackTotal : score.whiteTotal;
        const double oppTotal = (aiColor == StoneColor::BLACK) ? score.whiteTotal : score.blackTotal;
        if (aiTotal > oppTotal)
        {
            return {-1, -1};
        }
    }
    
    const int size = board.getSize();
    std::vector<Board::Position> legalMoves;

    for (int r = 0; r < size; ++r)
    {
        for (int c = 0; c < size; ++c)
        {
            if (!board.isEmpty(r, c) || isSimpleEye(board, r, c, aiColor))
            {
                continue;
            }
            Board testBoard = board;
            if (testBoard.placeStone(r, c, aiColor))
            {
                legalMoves.push_back({r, c});
            }
        }
    }

    if (legalMoves.empty())
    {
        return {-1, -1};
    }

    static std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution<std::size_t> dist(0, legalMoves.size() - 1);
    return legalMoves[dist(rng)];
}
