#include "AI.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <random>

namespace
{
    const int dr[4] = {-1, 1, 0, 0};
    const int dc[4] = {0, 0, -1, 1};
    const int diagR[4] = {-1, -1, 1, 1};
    const int diagC[4] = {-1, 1, -1, 1};

    struct ScoredMove
    {
        Board::Position pos;
        double score;
    };

    bool hasNeighborWithinRadius(const Board &board, int row, int col, int radius)
    {
        const int size = board.getSize();
        const int rMin = std::max(0, row - radius);
        const int rMax = std::min(size - 1, row + radius);
        const int cMin = std::max(0, col - radius);
        const int cMax = std::min(size - 1, col + radius);

        for (int r = rMin; r <= rMax; ++r)
        {
            for (int c = cMin; c <= cMax; ++c)
            {
                if (!board.isEmpty(r, c))
                {
                    return true;
                }
            }
        }
        return false;
    }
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

double AI::evaluateBoard(const Board &board, StoneColor aiColor, double komi)
{
    const Board::ScoreResult score = board.calculateChineseScore(komi);
    const double aiTotal = (aiColor == StoneColor::BLACK) ? score.blackTotal : score.whiteTotal;
    const double oppTotal = (aiColor == StoneColor::BLACK) ? score.whiteTotal : score.blackTotal;
    const double areaDiff = aiTotal - oppTotal;

    const int aiStones = (aiColor == StoneColor::BLACK) ? score.blackStones : score.whiteStones;
    const int oppStones = (aiColor == StoneColor::BLACK) ? score.whiteStones : score.blackStones;
    const double stoneDiff = static_cast<double>(aiStones - oppStones);

    const int size = board.getSize();
    std::vector<uint8_t> visited(static_cast<std::size_t>(size * size), 0);
    double tacticalBonus = 0.0;

    for (int r = 0; r < size; r++)
    {
        for (int c = 0; c < size; c++)
        {
            const std::size_t idx = static_cast<std::size_t>(r * size + c);
            if (visited[idx] || board.isEmpty(r, c))
            {
                continue;
            }

            const StoneColor stone = board.getStone(r, c);
            std::vector<Board::Position> group;

            const int liberties = board.getGroupAndLiberties(r, c, group);

            for (const Board::Position &p : group)
            {
                visited[static_cast<std::size_t>(p.row * size + p.col)] = 1;
            }

            const double groupWeight = 1.0 + 0.35 * static_cast<double>(group.size() - 1);
            double groupScore = 0.0;

            if (liberties == 1)
            {
                groupScore = -1.8 * groupWeight;
            }
            else if (liberties == 2)
            {
                groupScore = 0.2 * groupWeight;
            }
            else
            {
                groupScore = 0.25 * static_cast<double>(std::min(liberties, 6)) * groupWeight;
            }

            if (stone == aiColor)
            {
                tacticalBonus += groupScore;
            }
            else
            {
                tacticalBonus -= groupScore;
            }
        }
    }

    return areaDiff + stoneDiff * 2.5 + tacticalBonus;
}

double AI::quickMoveScore(const Board &board, int row, int col, StoneColor moveColor)
{
    const StoneColor enemy = oppositeColor(moveColor);
    const int size = board.getSize();
    double score = 0.0;

    for (int d = 0; d < 4; d++)
    {
        const int nr = row + dr[d];
        const int nc = col + dc[d];
        if (!board.isValidPosition(nr, nc))
        {
            continue;
        }

        const StoneColor neighbor = board.getStone(nr, nc);
        if (neighbor == enemy)
        {
            const int libs = board.countLiberties(nr, nc);
            if (libs == 1)
            {
                score += 250.0;
            }
            else if (libs == 2)
            {
                score += 55.0;
            }
            else
            {
                score += 12.0;
            }
        }
        else if (neighbor == moveColor)
        {
            const int libs = board.countLiberties(nr, nc);
            if (libs == 1)
            {
                score += 140.0;
            }
            else if (libs == 2)
            {
                score += 22.0;
            }
            else
            {
                score += 6.0;
            }
        }
    }

    const double center = static_cast<double>(size - 1) * 0.5;
    const double disToCenter = std::abs(row - center) + std::abs(col - center);
    score += std::max(0.0, static_cast<double>(size) - disToCenter) * 0.5;

    const int edgeDist = std::min({row, col, size - 1 - row, size - 1 - col});
    if (edgeDist == 2 || edgeDist == 3)
    {
        score += 4.0;
    }

    return score;
}

std::vector<Board::Position> AI::generateCandidates(const Board &board,
                                                    StoneColor moveColor,
                                                    int maxCandidates)
{
    const int size = board.getSize();
    bool hasAnyStone = false;

    for (int r = 0; r < size && !hasAnyStone; r++)
    {
        for (int c = 0; c < size; c++)
        {
            if (!board.isEmpty(r, c))
            {
                hasAnyStone = true;
                break;
            }
        }
    }

    if (!hasAnyStone)
    {
        const int mid = size / 2;
        const int star = (size >= 13) ? 3 : 2;
        const std::vector<Board::Position> opening = {
            {mid, mid},
            {star, star},
            {star, size - 1 - star},
            {size - 1 - star, star},
            {size - 1 - star, size - 1 - star}};

        std::vector<Board::Position> result;
        for (const Board::Position &p : opening)
        {
            if (board.isValidPosition(p.row, p.col) && board.isEmpty(p.row, p.col))
            {
                result.push_back(p);
                if (static_cast<int>(result.size()) >= maxCandidates)
                {
                    break;
                }
            }
        }
        return result;
    }

    std::vector<Board::Position> candidates;
    candidates.reserve(static_cast<std::size_t>(maxCandidates));

    auto collectLegalMoves = [&](std::vector<ScoredMove> &pool)
    {
        std::sort(pool.begin(), pool.end(),
                  [](const ScoredMove &a, const ScoredMove &b)
                  {
                      return a.score > b.score;
                  });

        for (const ScoredMove &item : pool)
        {
            Board testBoard = board;
            if (testBoard.placeStone(item.pos.row, item.pos.col, moveColor))
            {
                candidates.push_back(item.pos);
                if (static_cast<int>(candidates.size()) >= maxCandidates)
                {
                    break;
                }
            }
        }
    };

    std::vector<ScoredMove> nearScored;
    for (int r = 0; r < size; ++r)
    {
        for (int c = 0; c < size; ++c)
        {
            if (!board.isEmpty(r, c) || isSimpleEye(board, r, c, moveColor))
            {
                continue;
            }
            if (!hasNeighborWithinRadius(board, r, c, 2))
            {
                continue;
            }
            nearScored.push_back({{r, c}, quickMoveScore(board, r, c, moveColor)});
        }
    }
    collectLegalMoves(nearScored);

    if (candidates.empty())
    {
        std::vector<ScoredMove> farScored;
        for (int r = 0; r < size; ++r)
        {
            for (int c = 0; c < size; ++c)
            {
                if (!board.isEmpty(r, c) || isSimpleEye(board, r, c, moveColor))
                {
                    continue;
                }
                if (hasNeighborWithinRadius(board, r, c, 2))
                {
                    continue;
                }
                farScored.push_back({{r, c}, quickMoveScore(board, r, c, moveColor)});
            }
        }
        collectLegalMoves(farScored);
    }

    return candidates;
}

double AI::minimax(const Board &board,
                   int depth,
                   bool isMaximizing,
                   StoneColor aiColor,
                   double komi,
                   int maxCandidates) const
{
    if (depth <= 0)
    {
        return evaluateBoard(board, aiColor, komi);
    }

    const StoneColor currentColor = isMaximizing ? aiColor : oppositeColor(aiColor);
    const std::vector<Board::Position> candidates = generateCandidates(board, currentColor, maxCandidates);

    if (candidates.empty())
    {
        return evaluateBoard(board, aiColor, komi);
    }

    if (isMaximizing)
    {
        double bestScore = -std::numeric_limits<double>::infinity();

        for (const Board::Position &move : candidates)
        {
            Board nextBoard = board;
            if (!nextBoard.placeStone(move.row, move.col, currentColor))
            {
                continue;
            }
            const double score = minimax(nextBoard, depth - 1, false, aiColor, komi, maxCandidates);
            if (score > bestScore)
            {
                bestScore = score;
            }
        }
        return bestScore;
    }

    double bestScore = std::numeric_limits<double>::infinity();
    for (const Board::Position &move : candidates)
    {
        Board nextBoard = board;
        if (!nextBoard.placeStone(move.row, move.col, currentColor))
        {
            continue;
        }
        const double score = minimax(nextBoard, depth - 1, true, aiColor, komi, maxCandidates);
        if (score < bestScore)
        {
            bestScore = score;
        }
    }
    return bestScore;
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

    switch (difficulty)
    {
    case AIDifficulty::EASY:
        return chooseEasyMove(board, aiColor, opponentPassed, komi);
    case AIDifficulty::MEDIUM:
        return chooseMediumMove(board, aiColor, opponentPassed, komi);
    case AIDifficulty::HARD:
        return chooseHardMove(board, aiColor, opponentPassed, komi);
    }

    return chooseEasyMove(board, aiColor, opponentPassed, komi);
}

Board::Position AI::chooseEasyMove(const Board &board,
                                   StoneColor aiColor,
                                   bool opponentPassed,
                                   double komi) const
{
    if (opponentPassed)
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

Board::Position AI::chooseMediumMove(const Board &board,
                                     StoneColor aiColor,
                                     bool opponentPassed,
                                     double komi) const
{
    if (opponentPassed)
    {
        const Board::ScoreResult score = board.calculateChineseScore(komi);
        const double aiTotal = (aiColor == StoneColor::BLACK) ? score.blackTotal : score.whiteTotal;
        const double oppTotal = (aiColor == StoneColor::BLACK) ? score.whiteTotal : score.blackTotal;
        if (aiTotal > oppTotal)
        {
            return {-1, -1};
        }
    }

    const int maxCandidates = 10;
    const std::vector<Board::Position> candidates = generateCandidates(board, aiColor, maxCandidates);
    if (candidates.empty())
    {
        return {-1, -1};
    }

    double bestScore = -std::numeric_limits<double>::infinity();
    std::vector<ScoredMove> evaluated;
    evaluated.reserve(candidates.size());

    for (const Board::Position &move : candidates)
    {
        Board nextBoard = board;
        if (!nextBoard.placeStone(move.row, move.col, aiColor))
        {
            continue;
        }

        const double score = minimax(nextBoard, 1, false, aiColor, komi, maxCandidates);
        evaluated.push_back({move, score});
        if (score > bestScore)
        {
            bestScore = score;
        }
    }

    if (evaluated.empty())
    {
        return {-1, -1};
    }

    if (opponentPassed)
    {
        const double currentEval = evaluateBoard(board, aiColor, komi);
        if (bestScore <= currentEval + 0.5)
        {
            return {-1, -1};
        }
    }

    std::vector<Board::Position> topMoves;
    for (const ScoredMove &item : evaluated)
    {
        if (item.score >= bestScore - 0.35)
        {
            topMoves.push_back(item.pos);
        }
    }

    static std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution<std::size_t> dist(0, topMoves.size() - 1);
    return topMoves[dist(rng)];
}

double AI::minimaxAlphaBeta(const Board &board,
                            int depth,
                            double alpha,
                            double beta,
                            bool isMaximizing,
                            StoneColor aiColor,
                            double komi,
                            int maxCandidates,
                            std::chrono::steady_clock::time_point deadline,
                            bool &timedOut) const
{
    if (std::chrono::steady_clock::now() >= deadline)
    {
        timedOut = true;
        return evaluateBoard(board, aiColor, komi);
    }

    if (depth <= 0)
    {
        return evaluateBoard(board, aiColor, komi);
    }

    const StoneColor currentColor = isMaximizing ? aiColor : oppositeColor(aiColor);
    const std::vector<Board::Position> candidates = generateCandidates(board, currentColor, maxCandidates);

    if (candidates.empty())
    {
        return evaluateBoard(board, aiColor, komi);
    }

    if (isMaximizing)
    {
        double bestScore = -std::numeric_limits<double>::infinity();
        for (const Board::Position &move : candidates)
        {
            Board nextBoard = board;
            if (!nextBoard.placeStone(move.row, move.col, currentColor))
            {
                continue;
            }
            const double score = minimaxAlphaBeta(nextBoard, depth - 1, alpha, beta, false,
                                                  aiColor, komi, maxCandidates, deadline, timedOut);
            if (score > bestScore)
            {
                bestScore = score;
            }

            if (bestScore > alpha)
            {
                alpha = bestScore;
            }

            if (timedOut || beta <= alpha)
            {
                break;
            }
        }
        return bestScore;
    }

    double bestScore = std::numeric_limits<double>::infinity();
    for (const Board::Position &move : candidates)
    {
        Board nextBoard = board;
        if (!nextBoard.placeStone(move.row, move.col, currentColor))
        {
            continue;
        }
        const double score = minimaxAlphaBeta(nextBoard, depth - 1, alpha, beta, true,
                                              aiColor, komi, maxCandidates, deadline, timedOut);

        if (score < bestScore)
        {
            bestScore = score;
        }
        if (bestScore < beta)
        {
            beta = bestScore;
        }
        if (timedOut || beta <= alpha)
        {
            break;
        }
    }
    return bestScore;
}

Board::Position AI::chooseHardMove(const Board &board,
                                   StoneColor aiColor,
                                   bool opponentPassed,
                                   double komi) const
{
    if(opponentPassed)
    {
        const Board::ScoreResult score = board.calculateChineseScore(komi);
        const double aiTotal = (aiColor == StoneColor::BLACK) ? score.blackTotal : score.whiteTotal;
        const double oppTotal = (aiColor == StoneColor::BLACK) ? score.whiteTotal : score.blackTotal;
        if(aiTotal > oppTotal)
        {
            return {-1, -1};
        }
    }

    const int maxCandidates = 10;
    const std::vector<Board::Position> candidates = generateCandidates(board, aiColor, maxCandidates);
    if(candidates.empty())
    {
        return {-1, -1};
    }

    const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(1500);
    bool timedOut = false;
    bool hasEvaluated = false;

    Board::Position bestMove = candidates[0];

    double bestScore = -std::numeric_limits<double>::infinity();
    double alpha = -std::numeric_limits<double>::infinity();
    const double beta = std::numeric_limits<double>::infinity();

    for(const Board::Position &move : candidates)
    {
        Board nextBoard = board;
        if(!nextBoard.placeStone(move.row, move.col, aiColor))
        {
            continue;
        }

        const double score = minimaxAlphaBeta(nextBoard, 3, alpha, beta, false,
                                              aiColor, komi, maxCandidates, deadline, timedOut);

        if (!timedOut || !hasEvaluated)
        {
            if (score > bestScore)
            {
                bestScore = score;
                bestMove = move;
            }
            if (bestScore > alpha)
            {
                alpha = bestScore;
            }
            hasEvaluated = true;
        }

        if (timedOut)
        {
            break;
        }
    }

    if(opponentPassed)
    {
        const double currentEval = evaluateBoard(board, aiColor, komi);
        if(bestScore <= currentEval + 0.5)
        {
            return {-1, -1};
        }
    }

    return bestMove;
}