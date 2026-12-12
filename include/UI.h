#ifndef UI_H
#define UI_H

#include "Game.h"

#ifdef ENABLE_SFML_AUDIO
#include <SFML/Audio.hpp>
#endif
#include <SFML/Graphics.hpp>

#include <filesystem>
#include <string>
#include <vector>

enum class ScreenState {
    MAIN_MENU = 0,
    IN_GAME = 1
};

enum class ButtonKind {
    MENU_OPTION = 0,
    MENU_START = 1,
    MENU_SECONDARY = 2,
    GAME_CONTROL = 3
};

enum class GameEventType {
    NONE = 0,
    STONE_PLACED = 1,
    STONE_CAPTURED = 2,
    PASSED = 3,
    GAME_OVER = 4
};

struct BoardTheme {
    std::string name;
    sf::Color boardFill;
    sf::Color gridLine;
    sf::Color coordText;
};

struct UIButton {
    std::string id;
    std::string label;
    sf::FloatRect bounds;
    bool selected = false;
    bool enabled = true;
    ButtonKind kind = ButtonKind::GAME_CONTROL;
};

struct CaptureEffect {
    int row = 0;
    int col = 0;
    float elapsed = 0.f;
};

class UI {
public:
    explicit UI(Game& gameRef);

    void run();

private:
    struct WoodPalette {
        static inline const sf::Color DarkRecessBg{43, 30, 15};
        static inline const sf::Color KayaBoard{210, 155, 85};
        static inline const sf::Color BoardInk{35, 20, 8};
        static inline const sf::Color GoldAccent{230, 185, 90};

        static inline const sf::Color MenuBg{65, 45, 23};
        static inline const sf::Color MenuSectionTitle{225, 180, 85};

        static inline const sf::Color MenuOptBg{42, 28, 14, 238};
        static inline const sf::Color MenuOptText{222, 208, 192};
        static inline const sf::Color MenuOptActiveBg{122, 80, 36};

        static inline const sf::Color StartBtnBg{178, 112, 40};
        static inline const sf::Color StartBtnHoverBg{140, 84, 26};
        static inline const sf::Color MenuSecBtnBg{140, 90, 38};
        static inline const sf::Color MenuSecHoverBg{108, 68, 26};

        static inline const sf::Color SidePanelBg{86, 61, 33};
        static inline const sf::Color SidePanelDivider{120, 90, 50};
        static inline const sf::Color InfoCardBg{70, 49, 26};

        static inline const sf::Color GameBtnBg{75, 52, 26};
        static inline const sf::Color GameBtnText{220, 210, 195};
        static inline const sf::Color GameBtnHoverBg{105, 70, 32};
        static inline const sf::Color GameBtnDisabledBg{50, 40, 32};
        static inline const sf::Color GameBtnDisabledText{100, 90, 80};
    };

    struct UITrackSnapshot {
        int blackCaptures = 0;
        int whiteCaptures = 0;
        int lastMoveRow = -1;
        int lastMoveCol = -1;
        int consecutivePasses = 0;
        std::vector<std::string> moveHistory;
    };

    Game& game;
    sf::RenderWindow window;
    ScreenState currentScreen;

    bool isFullscreen;
    unsigned int windowedWidth;
    unsigned int windowedHeight;
    float viewWidth;
    float viewHeight;

    float panelX;
    float panelWidth;
    float boardOriginX;
    float boardOriginY;
    float cellSize;
    sf::FloatRect statusBoxBounds;

    int selectedBoardSize;
    GameMode selectedMode;
    AIDifficulty selectedDifficulty;
    StoneColor selectedPlayerColor;

    std::vector<BoardTheme> themes;
    int currentThemeIndex;

    sf::Vector2f mouseWorldPos;
    int hoverRow;
    int hoverCol;
    mutable int cachedHoverRow;
    mutable int cachedHoverCol;
    mutable int cachedHoverMoveCount;
    mutable StoneColor cachedHoverTurn;
    mutable bool cachedHoverValid;

    sf::Clock frameClock;
    float lastPlaceAnimTimer;
    std::vector<CaptureEffect> captureEffects;
    bool waitingForAI;
    sf::Clock aiDelayClock;
    bool wasGameOver;
    bool showVictoryBanner;

    int uiBlackCaptures;
    int uiWhiteCaptures;
    int uiLastMoveRow;
    int uiLastMoveCol;
    int uiConsecutivePasses;
    std::vector<std::string> uiMoveHistory;
    std::vector<UITrackSnapshot> uiUndoStack;
    std::vector<UITrackSnapshot> uiRedoStack;
    std::string statusMessage;
    bool statusIsWarning;

    std::vector<UIButton> menuButtons;
    std::vector<UIButton> gameButtons;
    std::vector<UIButton> bannerButtons;

    std::filesystem::path projectRoot;
    std::filesystem::path saveFilePath;
    std::filesystem::path uiSaveMetaPath;

    sf::Font font;
    bool fontLoaded;

    sf::RenderTexture menuBgTex;
    sf::RenderTexture menuBlurTempTex;
    sf::Shader menuBlurShader;
    bool blurShaderReady;
    bool menuBgDirty;

    bool soundEnabled;
    int soundThemeIndex;
    float masterVolume;

#ifdef ENABLE_SFML_AUDIO
    sf::SoundBuffer placeBuffer;
    sf::SoundBuffer captureBuffer;
    sf::SoundBuffer passBuffer;
    sf::SoundBuffer gameOverBuffer;
    bool hasPlaceSound;
    bool hasCaptureSound;
    bool hasPassSound;
    bool hasGameOverSound;

    sf::Sound placeSound;
    sf::Sound captureSound;
    sf::Sound passSound;
    sf::Sound gameOverSound;
#endif

    void detectProjectRoot();
    void initDefaultWindowSize();
    void createOrRecreateWindow();
    void initMenuBlurShader();
    void initThemes();
    void loadFontWithFallback();
    void loadSoundsSafely();
    void playEventSound(GameEventType ev);

    UITrackSnapshot captureUISnapshot() const;
    void restoreUISnapshot(const UITrackSnapshot& snap);
    void resetUITracking();
    void saveUIMetadata() const;
    void loadUIMetadata();
    void invalidateHoverCache();
    void setStatusMessage(const std::string& msg, bool isWarning = false);
    bool isStarPoint(int boardSize, int row, int col) const;
    bool canPlacePreview(int row, int col) const;
    void countMarkedDeadStones(int& outBlackDead, int& outWhiteDead) const;
    std::vector<std::vector<StoneColor>> computeTerritoryMap() const;
    std::string formatBoardCoord(int row, int col) const;
    void recalculateLayout(float newWidth, float newHeight);
    void buildMenuButtons();
    void buildGameButtons();
    void buildVictoryBannerButtons();

    void processEvents();
    void updateLiveMouseHover();
    void handleMouseMoved(int pixelX, int pixelY);
    void handleMousePressed(int pixelX, int pixelY);
    void handleMenuClick(const std::string& btnId);
    void handleInGameClick(const std::string& btnId);
    void handleBannerClick(const std::string& btnId);
    void handleKeyPressed(sf::Keyboard::Key key);
    void toggleFullscreen();

    bool worldPosToBoardCoord(float wx, float wy, int& outRow, int& outCol) const;

    void render();
    void renderMenuBoardBackground(sf::RenderTarget& target);
    void renderMainMenu();
    void renderInGame();
    void renderBoard();
    void renderSidePanel();
    void renderVictoryBanner();

    void drawStoneToTarget(
        sf::RenderTarget& target,
        float centerX,
        float centerY,
        float radius,
        StoneColor color,
        sf::Uint8 alpha = 255);
    void drawStone(
        float centerX,
        float centerY,
        float radius,
        StoneColor color,
        sf::Uint8 alpha = 255);
    void drawButton(const UIButton& btn);
    void drawCenteredText(
        const std::string& str,
        unsigned int charSize,
        const sf::FloatRect& box,
        const sf::Color& color,
        bool bold = false);
    std::vector<std::string> wrapTextToWidth(
        const std::string& text,
        unsigned int charSize,
        float maxWidth) const;

    std::string getSoundThemeName() const;
};

#endif // UI_H
