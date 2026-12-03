#include "Game.h"
#include <utility>

Game::Game(int boardSize, GameMode gameMode, double komiValue)
    : board(boardSize), 
    currentTurn(StoneColor::BLACK), 
    mode(gameMode), 
    moveCount(0),
    consecutivePasses(0),
    komi(komiValue)
{
    resetGame();
}

Game::GameSnapshot Game::captureSnapshot() const
{
    return GameSnapshot{
        board,
        currentTurn,
        phase,
        moveCount,
        consecutivePasses,
        deadMask,
        finalScore
    };
}

void Game::restoreSnapshot(const GameSnapshot &snapshot)
{
    board = snapshot.board;
    currentTurn = snapshot.currentTurn;
    phase = snapshot.phase;
    moveCount = snapshot.moveCount;
    consecutivePasses = snapshot.consecutivePasses;
    deadMask = snapshot.deadMask;
    finalScore = snapshot.finalScore;
}

void Game::resetGame()
{
    board.initBoard();
    currentTurn = StoneColor::BLACK;
    phase = GamePhase::PLAYING;
    moveCount = 0;
    consecutivePasses = 0;

    const int size = board.getSize();
    deadMask.assign(size * size, 0);

    finalScore = Board::ScoreResult{};
    finalScore.komi = komi;

    undoStack.clear();
    redoStack.clear();
}

bool Game::makeMove(int row, int col)
{
    if(phase != GamePhase::PLAYING)
    {
        return false;
    }

    GameSnapshot before = captureSnapshot();
    if (!board.placeStone(row, col, currentTurn))
    {
        return false;
    }

    undoStack.push_back(std::move(before));
    redoStack.clear();

    ++moveCount;
    consecutivePasses = 0;
    switchTurn();
    return true;
}

bool Game::passTurn()
{
    if(phase != GamePhase::PLAYING)
    {
        return false;
    }

    undoStack.push_back(captureSnapshot());
    redoStack.clear();

    ++consecutivePasses;
    switchTurn();

    if(consecutivePasses >= 2)
    {
        phase = GamePhase::SCORING;
        const int size = board.getSize();
        deadMask.assign(size * size, 0);
    }
    return true;
}

bool Game::canUndo() const
{
    return phase != GamePhase::GAME_OVER && !undoStack.empty();
}

bool Game::canRedo() const
{
    return phase != GamePhase::GAME_OVER && !redoStack.empty();
}

bool Game::undo()
{
    if(!canUndo())
    {
        return false;
    }

    redoStack.push_back(captureSnapshot());

    GameSnapshot previous = std::move(undoStack.back());
    undoStack.pop_back();
    restoreSnapshot(previous);

    return true;
}

bool Game::redo()
{
    if (!canRedo())
    {
        return false;
    }

    undoStack.push_back(captureSnapshot());

    GameSnapshot next = std::move(redoStack.back());
    redoStack.pop_back();
    restoreSnapshot(next);

    return true;
}

bool Game::isAwaitingScoreConfirmation() const
{
    return phase == GamePhase::SCORING;
}

bool Game::isGameOver() const
{
    return phase == GamePhase::GAME_OVER;
}

GamePhase Game::getPhase() const
{
    return phase;
}

bool Game::toggleDeadStoneGroup(int row, int col)
{
    if(phase != GamePhase::SCORING)
    {
        return false;
    }

    if(!board.isValidPosition(row, col) || board.isEmpty(row, col))
    {
        return false;
    }

    std::vector<Board::Position> group;
    board.getGroupAndLiberties(row, col, group);
    if(group.empty())
    {
        return false;
    }

    const int size = board.getSize();
    const uint8_t newState = (deadMask[row * size + col] == 0) ? 1 : 0;

    for (const Board::Position &pos : group)
    {
        deadMask[pos.row * size + pos.col] = newState;
    }

    return true;
}

bool Game::isMarkedDead(int row, int col) const
{
    if(!board.isValidPosition(row, col))
    {
        return false;
    }

    const int size = board.getSize();
    const int index = row * size + col;
    if(index < 0 || index >= static_cast<int>(deadMask.size()))
    {
        return false;
    }
    return deadMask[index] != 0;
}

const std::vector<uint8_t> &Game::getDeadMask() const
{
    return deadMask;
}

bool Game::resumeFromScoring()
{
    if (phase != GamePhase::SCORING)
    {
        return false;
    }

    consecutivePasses = 0;
    const int size = board.getSize();
    deadMask.assign(size * size, 0);
    redoStack.clear();
    phase = GamePhase::PLAYING;
    return true;
}

bool Game::confirmScore()
{
    if (phase != GamePhase::SCORING)
    {
        return false;
    }

    finalScore = board.calculateChineseScore(komi, deadMask);
    redoStack.clear();
    phase = GamePhase::GAME_OVER;
    return true;
}

Board::ScoreResult Game::calculateCurrentScore() const
{
    if (phase == GamePhase::GAME_OVER)
    {
        return finalScore;
    }

    return board.calculateChineseScore(komi, deadMask);
}

const Board::ScoreResult &Game::getFinalScore() const
{
    return finalScore;
}

void Game::setKomi(double newKomi)
{
    komi = newKomi;
}

double Game::getKomi() const
{
    return komi;
}

void Game::switchTurn()
{
    if (currentTurn == StoneColor::BLACK)
    {
        currentTurn = StoneColor::WHITE;
    }
    else
    {
        currentTurn = StoneColor::BLACK;
    }
}

StoneColor Game::getCurrentTurn() const
{
    return currentTurn;
}

std::string Game::getCurrentTurnString() const
{
    return (currentTurn == StoneColor::BLACK) ? "Black's Turn (Player 1)" : "White's Turn (Player 2)";
}

const Board &Game::getBoard() const
{
    return board;
}

Board &Game::getBoard()
{
    return board;
}

int Game::getMoveCount() const
{
    return moveCount;
}

void Game::setGameMode(GameMode newMode)
{
    mode = newMode;
}

GameMode Game::getGameMode() const
{
    return mode;
}