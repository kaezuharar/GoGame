#ifndef AI_H
#define AI_H

#include "Board.h"
#include <chrono>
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

    static double evaluateBoard(const Board &board, StoneColor aiColor, double komi);
    static double quickMoveScore(const Board &board, int row, int col, StoneColor moveColor);
    static std::vector<Board::Position> generateCandidates(const Board &board,
                                                           StoneColor moveColor,
                                                           int maxCandidates);

    double minimax(const Board &board,
                   int depth,
                   bool isMaximizing,
                   StoneColor aiColor,
                   double komi,
                   int maxCandidates) const;

    double minimaxAlphaBeta(const Board &board,
                            int depth,
                            double alpha,
                            double beta,
                            bool isMaximizing,
                            StoneColor aiColor,
                            double komi,
                            int maxCandidates,
                            std::chrono::steady_clock::time_point deadline,
                            bool &timedOut) const;

    Board::Position chooseEasyMove(const Board &board,
                                   StoneColor aiColor,
                                   bool opponentPassed,
                                   double komi) const;

    Board::Position chooseMediumMove(const Board &board,
                                     StoneColor aiColor,
                                     bool opponentPassed,
                                     double komi) const;

    Board::Position chooseHardMove(const Board &board,
                                   StoneColor aiColor,
                                   bool opponentPassed,
                                   double komi) const;
};

#endif