#include "Game.h"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <utility>

Game::Game(int boardSize, GameMode gameMode, double komiValue)
    : board(boardSize),
      currentTurn(StoneColor::BLACK),
      mode(gameMode),
      phase(GamePhase::PLAYING),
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
        finalScore};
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
    if (phase != GamePhase::PLAYING)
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
    if (phase != GamePhase::PLAYING)
    {
        return false;
    }

    undoStack.push_back(captureSnapshot());
    redoStack.clear();

    ++consecutivePasses;
    switchTurn();

    if (consecutivePasses >= 2)
    {
        phase = GamePhase::SCORING;
        const int size = board.getSize();
        deadMask.assign(size * size, 0);
    }
    return true;
}

bool Game::canUndo() const
{
    if (phase == GamePhase::GAME_OVER || undoStack.empty())
    {
        return false;
    }

    if (mode == GameMode::PLAYER_VS_AI &&
        undoStack.size() == 1 &&
        undoStack.back().currentTurn == aiColor)
    {
        return false;
    }

    return true;
}

bool Game::canRedo() const
{
    return phase != GamePhase::GAME_OVER && !redoStack.empty();
}

std::size_t Game::getUndoStackSize() const
{
    return undoStack.size();
}

std::size_t Game::getRedoStackSize() const
{
    return redoStack.size();
}

bool Game::undo()
{
    if (!canUndo())
    {
        return false;
    }

    do
    {
        redoStack.push_back(captureSnapshot());

        GameSnapshot previous = std::move(undoStack.back());
        undoStack.pop_back();
        restoreSnapshot(previous);
    } while (isAITurn() && canUndo());

    return true;
}

bool Game::redo()
{
    if (!canRedo())
    {
        return false;
    }

    do
    {
        undoStack.push_back(captureSnapshot());

        GameSnapshot next = std::move(redoStack.back());
        redoStack.pop_back();
        restoreSnapshot(next);
    } while (isAITurn() && canRedo());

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
    if (phase != GamePhase::SCORING)
    {
        return false;
    }

    if (!board.isValidPosition(row, col) || board.isEmpty(row, col))
    {
        return false;
    }

    std::vector<Board::Position> group;
    board.getGroupAndLiberties(row, col, group);
    if (group.empty())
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
    if (!board.isValidPosition(row, col))
    {
        return false;
    }

    const int size = board.getSize();
    const int index = row * size + col;
    if (index < 0 || index >= static_cast<int>(deadMask.size()))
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
    if (mode == GameMode::PLAYER_VS_AI)
    {
        if (currentTurn == aiColor)
        {
            return (currentTurn == StoneColor::BLACK) ? "Black's Turn (AI)" : "White's Turn (AI)";
        }
        return (currentTurn == StoneColor::BLACK) ? "Black's Turn (Player)" : "White's Turn (Player)";
    }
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

int Game::getConsecutivePasses() const
{
    return consecutivePasses;
}

void Game::setGameMode(GameMode newMode)
{
    mode = newMode;
}

GameMode Game::getGameMode() const
{
    return mode;
}

bool Game::saveToFile(const std::string &filePath) const
{
    if (filePath.empty())
    {
        return false;
    }

    const std::filesystem::path targetPath(filePath);
    if (targetPath.has_parent_path())
    {
        std::error_code ec;
        std::filesystem::create_directories(targetPath.parent_path(), ec);
        if (ec)
        {
            return false;
        }
    }

    std::ofstream out(filePath, std::ios::trunc);
    if (!out.is_open())
    {
        return false;
    }

    const int size = board.getSize();
    std::string deadMaskStr;
    deadMaskStr.reserve(static_cast<std::size_t>(size * size));

    for (int i = 0; i < size * size; i++)
    {
        const bool isDead = (i < static_cast<int>(deadMask.size()) && deadMask[i] != 0);
        deadMaskStr.push_back(isDead ? '1' : '0');
    }

    const auto &rawHistory = board.getBoardHistory();
    std::vector<std::string> sortedHistory(rawHistory.begin(), rawHistory.end());
    std::sort(sortedHistory.begin(), sortedHistory.end());

    out << "GO_SAVE_V3\n";
    out << "SIZE " << size << "\n";
    out << "MODE " << static_cast<int>(mode) << "\n";
    out << "AI_DIFFICULTY " << static_cast<int>(ai.getDifficulty()) << "\n";
    out << "AI_COLOR " << static_cast<int>(aiColor) << "\n";
    out << "PHASE " << static_cast<int>(phase) << "\n";
    out << "TURN " << static_cast<int>(currentTurn) << "\n";
    out << "MOVE_COUNT " << moveCount << "\n";
    out << "CONSECUTIVE_PASSES " << consecutivePasses << "\n";
    out << "KOMI " << std::fixed << std::setprecision(1) << komi << "\n";
    out << "BOARD " << board.serialize() << "\n";
    out << "DEAD_MASK " << deadMaskStr << "\n";
    out << "HISTORY_COUNT " << sortedHistory.size() << "\n";

    for (const std::string &state : sortedHistory)
    {
        out << state << "\n";
    }

    return out.good();
}

bool Game::loadFromFile(const std::string &filePath)
{
    std::ifstream in(filePath);
    if (!in.is_open())
    {
        return false;
    }

    std::string header;
    if (!(in >> header) ||
        (header != "GO_SAVE_V1" && header != "GO_SAVE_V2" && header != "GO_SAVE_V3"))
    {
        return false;
    }

    const bool hasAIDifficulty = (header == "GO_SAVE_V2" || header == "GO_SAVE_V3");
    const bool hasAIColor = (header == "GO_SAVE_V3");

    auto readTagged = [&](const std::string &expectedTag, auto &outValue) -> bool
    {
        std::string tag;
        return static_cast<bool>(in >> tag >> outValue) && tag == expectedTag;
    };

    int tempSize = 0;
    int modeInt = -1;
    int difficultyInt = static_cast<int>(AIDifficulty::EASY);
    int aiColorInt = static_cast<int>(StoneColor::WHITE);
    int phaseInt = -1;
    int turnInt = -1;
    int tempMoveCount = -1;
    int tempPasses = -1;
    double tempKomi = 0.0;
    std::string serializedBoard;
    std::string deadMaskStr;
    int historyCount = 0;

    if (!readTagged("SIZE", tempSize) ||
        !readTagged("MODE", modeInt) ||
        (hasAIDifficulty && !readTagged("AI_DIFFICULTY", difficultyInt)) ||
        (hasAIColor && !readTagged("AI_COLOR", aiColorInt)) ||
        !readTagged("PHASE", phaseInt) ||
        !readTagged("TURN", turnInt) ||
        !readTagged("MOVE_COUNT", tempMoveCount) ||
        !readTagged("CONSECUTIVE_PASSES", tempPasses) ||
        !readTagged("KOMI", tempKomi) ||
        !readTagged("BOARD", serializedBoard) ||
        !readTagged("DEAD_MASK", deadMaskStr) ||
        !readTagged("HISTORY_COUNT", historyCount))
    {
        return false;
    }

    if ((modeInt != static_cast<int>(GameMode::TWO_PLAYER) &&
         modeInt != static_cast<int>(GameMode::PLAYER_VS_AI)) ||
        (difficultyInt < static_cast<int>(AIDifficulty::EASY) ||
         difficultyInt > static_cast<int>(AIDifficulty::HARD)) ||
        (aiColorInt != static_cast<int>(StoneColor::BLACK) &&
         aiColorInt != static_cast<int>(StoneColor::WHITE)) ||
        (phaseInt < static_cast<int>(GamePhase::PLAYING) ||
         phaseInt > static_cast<int>(GamePhase::GAME_OVER)) ||
        (turnInt != static_cast<int>(StoneColor::BLACK) &&
         turnInt != static_cast<int>(StoneColor::WHITE)) ||
        tempMoveCount < 0 ||
        tempPasses < 0 || tempPasses > 2 ||
        !std::isfinite(tempKomi) ||
        historyCount <= 0)
    {
        return false;
    }
    std::vector<std::string> tempHistory;
    tempHistory.reserve(static_cast<std::size_t>(historyCount));
    for (int i = 0; i < historyCount; ++i)
    {
        std::string entry;
        if (!(in >> entry))
        {
            return false;
        }
        tempHistory.push_back(std::move(entry));
    }

    std::string trailing;
    if (in >> trailing)
    {
        return false;
    }

    Board tempBoard(tempSize);
    if (!tempBoard.loadState(tempSize, serializedBoard, tempHistory))
    {
        return false;
    }

    const std::size_t cellCount = static_cast<std::size_t>(tempSize * tempSize);
    if (deadMaskStr.size() != cellCount)
    {
        return false;
    }

    std::vector<uint8_t> tempDeadMask(cellCount, 0);
    for (std::size_t i = 0; i < cellCount; ++i)
    {
        if (deadMaskStr[i] == '1')
        {
            tempDeadMask[i] = 1;
        }
        else if (deadMaskStr[i] == '0')
        {
            tempDeadMask[i] = 0;
        }
        else
        {
            return false;
        }
    }

    const GamePhase tempPhase = static_cast<GamePhase>(phaseInt);
    Board::ScoreResult tempFinalScore{};
    if (tempPhase == GamePhase::GAME_OVER)
    {
        tempFinalScore = tempBoard.calculateChineseScore(tempKomi, tempDeadMask);
    }
    else
    {
        tempFinalScore.komi = tempKomi;
    }

    // chi cap nhat Game khi toan bo du lieu hop le
    board = std::move(tempBoard);
    mode = static_cast<GameMode>(modeInt);
    ai.setDifficulty(static_cast<AIDifficulty>(difficultyInt));
    aiColor = static_cast<StoneColor>(aiColorInt);
    phase = tempPhase;
    currentTurn = static_cast<StoneColor>(turnInt);
    moveCount = tempMoveCount;
    consecutivePasses = tempPasses;
    komi = tempKomi;
    deadMask = std::move(tempDeadMask);
    finalScore = tempFinalScore;
    undoStack.clear();
    redoStack.clear();

    return true;
}

void Game::setAIDifficulty(AIDifficulty newDifficulty)
{
    ai.setDifficulty(newDifficulty);
}

AIDifficulty Game::getAIDifficulty() const
{
    return ai.getDifficulty();
}

void Game::setAIColor(StoneColor newAIColor)
{
    if (newAIColor == StoneColor::BLACK || newAIColor == StoneColor::WHITE)
    {
        aiColor = newAIColor;
    }
}

StoneColor Game::getAIColor() const
{
    return aiColor;
}

bool Game::isAITurn() const
{
    return mode == GameMode::PLAYER_VS_AI &&
           phase == GamePhase::PLAYING &&
           currentTurn == aiColor;
}

bool Game::makeAIMove()
{
    if (!isAITurn())
    {
        return false;
    }
    const Board::Position move = ai.chooseMove(board, aiColor, consecutivePasses > 0, komi);

    if (move.row < 0 || move.col < 0)
    {
        return passTurn();
    }

    if (!makeMove(move.row, move.col))
    {
        return passTurn();
    }
    return true;
}