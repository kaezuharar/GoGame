#ifndef GAME_H
#define GAME_H

#include "Board.h"
#include "AI.h"
#include <cstdint>
#include <cstddef>
#include <string>
#include <vector>

enum class GameMode
{
    TWO_PLAYER = 0,
    PLAYER_VS_AI = 1
};

enum class GamePhase
{
    PLAYING = 0,
    SCORING = 1,
    GAME_OVER = 2
};

class Game
{
public:
    explicit Game(
        int boardSize = Board::DEFAULT_SIZE, 
        GameMode gameMode = GameMode::TWO_PLAYER, 
        double komiValue = Board::DEFAULT_KOMI
    );
    void resetGame();

    bool makeMove(int row, int col);
    bool passTurn();

    bool canUndo() const;
    bool canRedo() const;
    std::size_t getUndoStackSize() const;
    std::size_t getRedoStackSize() const;
    int getConsecutivePasses() const;
    bool undo();
    bool redo();

    bool isAwaitingScoreConfirmation() const;
    bool isGameOver() const;
    GamePhase getPhase() const;

    bool toggleDeadStoneGroup(int row, int col);
    bool isMarkedDead(int row, int col) const;
    const std::vector<uint8_t> &getDeadMask() const;
    bool resumeFromScoring();
    bool confirmScore();

    Board::ScoreResult calculateCurrentScore() const;
    const Board::ScoreResult &getFinalScore() const;

    void setKomi(double newKomi);
    double getKomi() const;

    void switchTurn();
    StoneColor getCurrentTurn() const;
    std::string getCurrentTurnString() const;

    const Board &getBoard() const;
    Board &getBoard();

    int getMoveCount() const;
    void setGameMode(GameMode newMode);
    GameMode getGameMode() const;

    bool saveToFile(const std::string &filePath) const;
    bool loadFromFile(const std::string &filePath);

    void setAIDifficulty(AIDifficulty newDifficulty);
    AIDifficulty getAIDifficulty() const;
    void setAIColor(StoneColor newAIColor);
    StoneColor getAIColor() const;
    bool isAITurn() const;
    bool makeAIMove();

private:
    struct GameSnapshot
    {
        Board board;
        StoneColor currentTurn;
        GamePhase phase;
        int moveCount;
        int consecutivePasses;
        std::vector<uint8_t> deadMask;
        Board::ScoreResult finalScore;
    };

    GameSnapshot captureSnapshot() const;
    void restoreSnapshot(const GameSnapshot &snapshot);

    Board board;
    StoneColor currentTurn;
    GameMode mode;
    GamePhase phase;
    int moveCount;
    int consecutivePasses = 0;
    double komi;
    std::vector<uint8_t> deadMask;
    Board::ScoreResult finalScore;

    std::vector<GameSnapshot> undoStack;
    std::vector<GameSnapshot> redoStack;

    AI ai;
    StoneColor aiColor = StoneColor::WHITE;
};

#endif