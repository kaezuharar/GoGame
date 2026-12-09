#ifndef AI_H
#define AI_H

#include "Board.h"
#include <vector>

enum class AIDifficulty
{
    EASY = 0,
    MEDIUM = 1,
    HARD = 2
};

class AI
{
public:
    explicit AI(AIDifficulty level = AIDifficulty::EASY);

    void setDifficulty(AIDifficulty level);
    AIDifficulty getDifficulty() const;

    Board::Position chooseMove(const Board &board,
                               StoneColor aiColor,
                               bool opponentPassed = false,
                               double komi = Board::DEFAULT_KOMI) const;

private:
    AIDifficulty difficulty;

    static StoneColor oppositeColor(StoneColor color);
    static bool isSimpleEye(const Board &board, int row, int col, StoneColor color);

    Board::Position chooseEasyMove(const Board &board,
                                   StoneColor aiColor,
                                   bool opponentPassed,
                                   double komi) const;
};

#endif