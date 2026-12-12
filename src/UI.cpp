#include "UI.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <queue>
#include <sstream>
#include <utility>

UI::UI(Game& gameRef)
    : game(gameRef),
      currentScreen(ScreenState::MAIN_MENU),
      isFullscreen(false),
      windowedWidth(1160),
      windowedHeight(800),
      viewWidth(1160.f),
      viewHeight(800.f),
      panelX(820.f),
      panelWidth(340.f),
      boardOriginX(80.f),
      boardOriginY(80.f),
      cellSize(34.f),
      statusBoxBounds(0.f, 0.f, 0.f, 0.f),
      selectedBoardSize(9),
      selectedMode(GameMode::TWO_PLAYER),
      selectedDifficulty(AIDifficulty::MEDIUM),
      selectedPlayerColor(StoneColor::BLACK),
      currentThemeIndex(0),
      mouseWorldPos(-1000.f, -1000.f),
      hoverRow(-1),
      hoverCol(-1),
      cachedHoverRow(-2),
      cachedHoverCol(-2),
      cachedHoverMoveCount(-1),
      cachedHoverTurn(StoneColor::EMPTY),
      cachedHoverValid(false),
      lastPlaceAnimTimer(1.f),
      waitingForAI(false),
      wasGameOver(false),
      showVictoryBanner(false),
      uiBlackCaptures(0),
      uiWhiteCaptures(0),
      uiLastMoveRow(-1),
      uiLastMoveCol(-1),
      uiConsecutivePasses(0),
      statusMessage(gameRef.getCurrentTurnString()),
      statusIsWarning(false),
      fontLoaded(false),
      blurShaderReady(false),
      menuBgDirty(true),
      soundEnabled(true),
      soundThemeIndex(0),
      masterVolume(80.f)
#ifdef ENABLE_SFML_AUDIO
      ,
      hasPlaceSound(false),
      hasCaptureSound(false),
      hasPassSound(false),
      hasGameOverSound(false)
#endif
{
    initDefaultWindowSize();
    detectProjectRoot();
    initThemes();
    loadFontWithFallback();
    loadSoundsSafely();
    createOrRecreateWindow();
}

void UI::initDefaultWindowSize() {
    sf::VideoMode desktop = sf::VideoMode::getDesktopMode();
    unsigned int deskW = (desktop.width > 0) ? desktop.width : 1920;
    unsigned int deskH = (desktop.height > 0) ? desktop.height : 1080;

    windowedHeight = static_cast<unsigned int>(static_cast<float>(deskH) * 0.82f);
    windowedWidth = static_cast<unsigned int>(static_cast<float>(windowedHeight) * 1.45f);

    unsigned int maxAllowedW = static_cast<unsigned int>(static_cast<float>(deskW) * 0.90f);
    if (windowedWidth > maxAllowedW) {
        windowedWidth = maxAllowedW;
        windowedHeight = static_cast<unsigned int>(static_cast<float>(windowedWidth) / 1.45f);
    }

    windowedWidth = std::max(1024u, windowedWidth);
    windowedHeight = std::max(700u, windowedHeight);
    viewWidth = static_cast<float>(windowedWidth);
    viewHeight = static_cast<float>(windowedHeight);
}

void UI::detectProjectRoot() {
    std::error_code ec;
    std::filesystem::path cwd = std::filesystem::current_path(ec);
    if (!ec) {
        if (std::filesystem::exists(cwd / "assets", ec) ||
            std::filesystem::exists(cwd / "src", ec) ||
            std::filesystem::exists(cwd / "include", ec)) {
            projectRoot = cwd;
        } else if (cwd.has_parent_path() &&
                   (std::filesystem::exists(cwd.parent_path() / "assets", ec) ||
                    std::filesystem::exists(cwd.parent_path() / "src", ec))) {
            projectRoot = cwd.parent_path();
        } else {
            projectRoot = cwd;
        }
    } else {
        projectRoot = ".";
    }

    std::filesystem::create_directories(projectRoot / "saves", ec);
    saveFilePath = projectRoot / "saves" / "savegame.txt";
    uiSaveMetaPath = projectRoot / "saves" / "savegame_ui.txt";
}

void UI::createOrRecreateWindow() {
    sf::ContextSettings settings;
    settings.antialiasingLevel = 8;

    if (isFullscreen) {
        sf::VideoMode desktop = sf::VideoMode::getDesktopMode();
        window.create(desktop, "Go Game", sf::Style::Fullscreen, settings);
    } else {
        sf::VideoMode mode(windowedWidth, windowedHeight);
        window.create(mode, "Go Game", sf::Style::Default, settings);
    }

    window.setFramerateLimit(60);

    sf::Vector2u actualSize = window.getSize();
    float w = static_cast<float>(actualSize.x);
    float h = static_cast<float>(actualSize.y);
    recalculateLayout(w, h);
    window.setView(sf::View(sf::FloatRect(0.f, 0.f, viewWidth, viewHeight)));
    initMenuBlurShader();
    menuBgDirty = true;
}

void UI::initMenuBlurShader() {
    blurShaderReady = false;
    if (!sf::Shader::isAvailable()) {
        return;
    }

    const char* gaussianFragSrc =
        "uniform sampler2D texture;\n"
        "uniform vec2 direction;\n"
        "uniform float radius;\n"
        "\n"
        "void main() {\n"
        "    vec2 uv = gl_TexCoord[0].xy;\n"
        "    vec2 stepVec = direction * radius;\n"
        "    vec4 sum = texture2D(texture, uv) * 0.137023;\n"
        "    sum += texture2D(texture, clamp(uv + stepVec * 1.0, vec2(0.001), vec2(0.999))) * 0.129618;\n"
        "    sum += texture2D(texture, clamp(uv - stepVec * 1.0, vec2(0.001), vec2(0.999))) * 0.129618;\n"
        "    sum += texture2D(texture, clamp(uv + stepVec * 2.0, vec2(0.001), vec2(0.999))) * 0.109719;\n"
        "    sum += texture2D(texture, clamp(uv - stepVec * 2.0, vec2(0.001), vec2(0.999))) * 0.109719;\n"
        "    sum += texture2D(texture, clamp(uv + stepVec * 3.0, vec2(0.001), vec2(0.999))) * 0.083109;\n"
        "    sum += texture2D(texture, clamp(uv - stepVec * 3.0, vec2(0.001), vec2(0.999))) * 0.083109;\n"
        "    sum += texture2D(texture, clamp(uv + stepVec * 4.0, vec2(0.001), vec2(0.999))) * 0.056332;\n"
        "    sum += texture2D(texture, clamp(uv - stepVec * 4.0, vec2(0.001), vec2(0.999))) * 0.056332;\n"
        "    sum += texture2D(texture, clamp(uv + stepVec * 5.0, vec2(0.001), vec2(0.999))) * 0.034167;\n"
        "    sum += texture2D(texture, clamp(uv - stepVec * 5.0, vec2(0.001), vec2(0.999))) * 0.034167;\n"
        "    sum += texture2D(texture, clamp(uv + stepVec * 6.0, vec2(0.001), vec2(0.999))) * 0.018544;\n"
        "    sum += texture2D(texture, clamp(uv - stepVec * 6.0, vec2(0.001), vec2(0.999))) * 0.018544;\n"
        "    gl_FragColor = gl_Color * sum;\n"
        "}\n";

    blurShaderReady = menuBlurShader.loadFromMemory(gaussianFragSrc, sf::Shader::Fragment);
}

void UI::initThemes() {
    themes.clear();

    themes.push_back(BoardTheme{
        "Classic Kaya",
        WoodPalette::KayaBoard,
        sf::Color::Black,
        WoodPalette::BoardInk
    });

    themes.push_back(BoardTheme{
        "Warm Hinoki",
        sf::Color(228, 184, 118),
        sf::Color::Black,
        WoodPalette::BoardInk
    });

    themes.push_back(BoardTheme{
        "Aged Walnut",
        sf::Color(180, 126, 68),
        sf::Color::Black,
        WoodPalette::BoardInk
    });
}

void UI::loadFontWithFallback() {
    std::vector<std::filesystem::path> candidates = {
        projectRoot / "assets" / "arial.ttf",
        projectRoot / "assets" / "fonts" / "arial.ttf",
        std::filesystem::path("/System/Library/Fonts/Supplemental/Arial.ttf"),
        std::filesystem::path("/System/Library/Fonts/Helvetica.ttc"),
        std::filesystem::path("/Library/Fonts/Arial.ttf"),
        std::filesystem::path("C:/Windows/Fonts/arial.ttf"),
        std::filesystem::path("C:/Windows/Fonts/segoeui.ttf"),
        std::filesystem::path("C:/Windows/Fonts/calibri.ttf"),
        std::filesystem::path("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"),
        std::filesystem::path("/usr/share/fonts/TTF/DejaVuSans.ttf")
    };

    std::error_code ec;
    std::filesystem::path fontDir = projectRoot / "assets" / "fonts";
    if (std::filesystem::exists(fontDir, ec) && std::filesystem::is_directory(fontDir, ec)) {
        for (const auto& entry : std::filesystem::directory_iterator(fontDir, ec)) {
            if (entry.is_regular_file(ec)) {
                std::string ext = entry.path().extension().string();
                if (ext == ".ttf" || ext == ".ttc" || ext == ".otf" ||
                    ext == ".TTF" || ext == ".TTC" || ext == ".OTF") {
                    candidates.insert(candidates.begin() + 2, entry.path());
                }
            }
        }
    }

    fontLoaded = false;
    for (const auto& pathItem : candidates) {
        if (std::filesystem::exists(pathItem, ec)) {
            if (font.loadFromFile(pathItem.string())) {
                fontLoaded = true;
                break;
            }
        }
    }

    if (!fontLoaded) {
        std::cerr << "[Warning] Could not load any font from assets/ or OS font directories.\n"
                  << "          Place a .ttf font at assets/fonts/arial.ttf for text labels.\n";
    }
}

void UI::loadSoundsSafely() {
#ifdef ENABLE_SFML_AUDIO
    std::error_code ec;
    std::filesystem::path soundDir = projectRoot / "assets" / "sounds";

    auto tryLoad = [&](const std::string& fileName, sf::SoundBuffer& buf, sf::Sound& snd) -> bool {
        std::filesystem::path p = soundDir / fileName;
        if (!std::filesystem::exists(p, ec)) {
            return false;
        }
        if (!buf.loadFromFile(p.string())) {
            return false;
        }
        snd.setBuffer(buf);
        snd.setVolume(masterVolume);
        return true;
    };

    hasPlaceSound = tryLoad("place.wav", placeBuffer, placeSound);
    hasCaptureSound = tryLoad("capture.wav", captureBuffer, captureSound);
    hasPassSound = tryLoad("pass.wav", passBuffer, passSound);
    hasGameOverSound = tryLoad("gameover.wav", gameOverBuffer, gameOverSound);
#endif
}

void UI::playEventSound(GameEventType ev) {
#ifdef ENABLE_SFML_AUDIO
    if (!soundEnabled || masterVolume <= 0.1f) {
        return;
    }

    float pitch = (soundThemeIndex == 0) ? 1.0f : 1.24f;

    auto playSafe = [&](bool available, sf::Sound& snd) {
        if (available) {
            snd.setVolume(masterVolume);
            snd.setPitch(pitch);
            snd.play();
        }
    };

    switch (ev) {
        case GameEventType::STONE_PLACED:
            playSafe(hasPlaceSound, placeSound);
            break;
        case GameEventType::STONE_CAPTURED:
            playSafe(hasCaptureSound, captureSound);
            break;
        case GameEventType::PASSED:
            playSafe(hasPassSound, passSound);
            break;
        case GameEventType::GAME_OVER:
            playSafe(hasGameOverSound, gameOverSound);
            break;
        default:
            break;
    }
#else
    (void)ev;
#endif
}

UI::UITrackSnapshot UI::captureUISnapshot() const {
    return UITrackSnapshot{
        uiBlackCaptures,
        uiWhiteCaptures,
        uiLastMoveRow,
        uiLastMoveCol,
        uiConsecutivePasses,
        uiMoveHistory
    };
}

void UI::restoreUISnapshot(const UITrackSnapshot& snap) {
    uiBlackCaptures = snap.blackCaptures;
    uiWhiteCaptures = snap.whiteCaptures;
    uiLastMoveRow = snap.lastMoveRow;
    uiLastMoveCol = snap.lastMoveCol;
    uiConsecutivePasses = snap.consecutivePasses;
    uiMoveHistory = snap.moveHistory;
    invalidateHoverCache();
}

void UI::resetUITracking() {
    uiBlackCaptures = 0;
    uiWhiteCaptures = 0;
    uiLastMoveRow = -1;
    uiLastMoveCol = -1;
    uiConsecutivePasses = 0;
    uiMoveHistory.clear();
    uiUndoStack.clear();
    uiRedoStack.clear();
    captureEffects.clear();
    invalidateHoverCache();
}

void UI::saveUIMetadata() const {
    std::error_code ec;
    if (uiSaveMetaPath.has_parent_path()) {
        std::filesystem::create_directories(uiSaveMetaPath.parent_path(), ec);
    }

    std::ofstream out(uiSaveMetaPath, std::ios::trunc);
    if (!out.is_open()) {
        return;
    }

    out << "GO_UI_META_V1\n";
    out << "MOVE_COUNT " << game.getMoveCount() << "\n";
    out << "BOARD " << game.getBoard().serialize() << "\n";
    out << "BLACK_CAPTURES " << uiBlackCaptures << "\n";
    out << "WHITE_CAPTURES " << uiWhiteCaptures << "\n";
    out << "LAST_MOVE " << uiLastMoveRow << " " << uiLastMoveCol << "\n";
    out << "HISTORY_COUNT " << uiMoveHistory.size() << "\n";
    for (const std::string& item : uiMoveHistory) {
        out << item << "\n";
    }
}

void UI::loadUIMetadata() {
    std::ifstream in(uiSaveMetaPath);
    if (!in.is_open()) {
        return;
    }

    std::string header;
    if (!(in >> header) || header != "GO_UI_META_V1") {
        return;
    }

    std::string tag;
    int savedMoveCount = -1;
    std::string savedBoard;
    int blackCap = 0;
    int whiteCap = 0;
    int lastR = -1;
    int lastC = -1;
    std::size_t historyCount = 0;

    if (!(in >> tag >> savedMoveCount) || tag != "MOVE_COUNT") return;
    if (!(in >> tag >> savedBoard) || tag != "BOARD") return;
    if (!(in >> tag >> blackCap) || tag != "BLACK_CAPTURES") return;
    if (!(in >> tag >> whiteCap) || tag != "WHITE_CAPTURES") return;
    if (!(in >> tag >> lastR >> lastC) || tag != "LAST_MOVE") return;
    if (!(in >> tag >> historyCount) || tag != "HISTORY_COUNT") return;

    if (savedMoveCount != game.getMoveCount() ||
        savedBoard != game.getBoard().serialize() ||
        blackCap < 0 || whiteCap < 0 || historyCount > 10000) {
        return;
    }

    std::string dummy;
    std::getline(in, dummy);

    std::vector<std::string> loadedHistory;
    loadedHistory.reserve(historyCount);
    for (std::size_t i = 0; i < historyCount; ++i) {
        std::string line;
        if (!std::getline(in, line)) {
            return;
        }
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        loadedHistory.push_back(std::move(line));
    }

    uiBlackCaptures = blackCap;
    uiWhiteCaptures = whiteCap;
    if (game.getBoard().isValidPosition(lastR, lastC) && !game.getBoard().isEmpty(lastR, lastC)) {
        uiLastMoveRow = lastR;
        uiLastMoveCol = lastC;
    } else {
        uiLastMoveRow = -1;
        uiLastMoveCol = -1;
    }
    uiMoveHistory = std::move(loadedHistory);
}

void UI::invalidateHoverCache() {
    cachedHoverRow = -2;
    cachedHoverCol = -2;
    cachedHoverMoveCount = -1;
    cachedHoverTurn = StoneColor::EMPTY;
    cachedHoverValid = false;
}

void UI::setStatusMessage(const std::string& msg, bool isWarning) {
    statusMessage = msg;
    statusIsWarning = isWarning;
}

bool UI::isStarPoint(int boardSize, int row, int col) const {
    if (boardSize == 19) {
        return (row == 3 || row == 9 || row == 15) &&
               (col == 3 || col == 9 || col == 15);
    }
    if (boardSize == 13) {
        return ((row == 3 || row == 9) && (col == 3 || col == 9)) ||
               (row == 6 && col == 6);
    }
    if (boardSize == 9) {
        return ((row == 2 || row == 6) && (col == 2 || col == 6)) ||
               (row == 4 && col == 4);
    }
    if (boardSize >= 5 && (boardSize % 2 == 1)) {
        int mid = boardSize / 2;
        return row == mid && col == mid;
    }
    return false;
}

bool UI::canPlacePreview(int row, int col) const {
    if (game.getPhase() != GamePhase::PLAYING) {
        return false;
    }

    const Board& board = game.getBoard();
    StoneColor turn = game.getCurrentTurn();
    if (!board.isValidPosition(row, col, turn)) {
        return false;
    }

    int moveCnt = game.getMoveCount();
    if (row == cachedHoverRow &&
        col == cachedHoverCol &&
        moveCnt == cachedHoverMoveCount &&
        turn == cachedHoverTurn) {
        return cachedHoverValid;
    }

    Board previewBoard = board;
    cachedHoverValid = previewBoard.placeStone(row, col, turn);
    cachedHoverRow = row;
    cachedHoverCol = col;
    cachedHoverMoveCount = moveCnt;
    cachedHoverTurn = turn;
    return cachedHoverValid;
}

void UI::countMarkedDeadStones(int& outBlackDead, int& outWhiteDead) const {
    outBlackDead = 0;
    outWhiteDead = 0;
    const Board& board = game.getBoard();
    int n = board.getSize();
    for (int r = 0; r < n; ++r) {
        for (int c = 0; c < n; ++c) {
            if (game.isMarkedDead(r, c)) {
                StoneColor st = board.getStone(r, c);
                if (st == StoneColor::BLACK) {
                    ++outBlackDead;
                } else if (st == StoneColor::WHITE) {
                    ++outWhiteDead;
                }
            }
        }
    }
}

std::vector<std::vector<StoneColor>> UI::computeTerritoryMap() const {
    const Board& board = game.getBoard();
    int n = board.getSize();
    std::vector<std::vector<StoneColor>> territory(
        n, std::vector<StoneColor>(n, StoneColor::EMPTY));

    if (n <= 0) {
        return territory;
    }

    auto getEffectiveStone = [&](int r, int c) -> StoneColor {
        if (game.isMarkedDead(r, c)) {
            return StoneColor::EMPTY;
        }
        return board.getStone(r, c);
    };

    std::vector<uint8_t> visited(n * n, 0);
    const int dr[4] = {-1, 1, 0, 0};
    const int dc[4] = {0, 0, -1, 1};

    for (int r = 0; r < n; ++r) {
        for (int c = 0; c < n; ++c) {
            if (getEffectiveStone(r, c) != StoneColor::EMPTY || visited[r * n + c] != 0) {
                continue;
            }

            std::queue<Board::Position> pending;
            std::vector<Board::Position> region;
            pending.push({r, c});
            visited[r * n + c] = 1;

            bool touchesBlack = false;
            bool touchesWhite = false;

            while (!pending.empty()) {
                Board::Position cur = pending.front();
                pending.pop();
                region.push_back(cur);

                for (int dir = 0; dir < 4; ++dir) {
                    int nr = cur.row + dr[dir];
                    int nc = cur.col + dc[dir];
                    if (!board.isValidPosition(nr, nc)) {
                        continue;
                    }
                    StoneColor neighbor = getEffectiveStone(nr, nc);
                    if (neighbor == StoneColor::BLACK) {
                        touchesBlack = true;
                    } else if (neighbor == StoneColor::WHITE) {
                        touchesWhite = true;
                    } else if (visited[nr * n + nc] == 0) {
                        visited[nr * n + nc] = 1;
                        pending.push({nr, nc});
                    }
                }
            }

            StoneColor owner = StoneColor::EMPTY;
            if (touchesBlack && !touchesWhite) {
                owner = StoneColor::BLACK;
            } else if (touchesWhite && !touchesBlack) {
                owner = StoneColor::WHITE;
            }

            if (owner != StoneColor::EMPTY) {
                for (const Board::Position& pos : region) {
                    territory[pos.row][pos.col] = owner;
                }
            }
        }
    }

    return territory;
}

std::string UI::formatBoardCoord(int row, int col) const {
    const std::string colLetters = "ABCDEFGHJKLMNOPQRST";
    int n = game.getBoard().getSize();
    char colChar = (col >= 0 && col < static_cast<int>(colLetters.size()))
                       ? colLetters[static_cast<std::size_t>(col)]
                       : '?';
    return std::string(1, colChar) + std::to_string(n - row);
}

void UI::recalculateLayout(float newWidth, float newHeight) {
    viewWidth = std::max(640.f, newWidth);
    viewHeight = std::max(520.f, newHeight);

    panelWidth = std::clamp(std::round(viewWidth * 0.29f), 275.f, 480.f);
    if (viewWidth < 800.f) {
        panelWidth = std::max(235.f, std::round(viewWidth * 0.33f));
    }
    panelX = std::round(viewWidth - panelWidth);

    float availW = panelX;
    float availH = viewHeight;
    float maxBoardSpan = std::max(200.f, std::min(availW, availH) * 0.92f);

    int n = game.getBoard().getSize();
    if (n < 2) {
        n = Board::DEFAULT_SIZE;
    }

    float rawCell = maxBoardSpan / (static_cast<float>(n - 1) + 2.6f);
    cellSize = (rawCell >= 14.f) ? std::floor(rawCell) : rawCell;

    float gridSpan = static_cast<float>(n - 1) * cellSize;
    boardOriginX = std::round((availW - gridSpan) * 0.5f);
    boardOriginY = std::round((availH - gridSpan) * 0.5f);

    menuBgDirty = true;

    buildMenuButtons();
    buildGameButtons();
    buildVictoryBannerButtons();
}

void UI::buildMenuButtons() {
    menuButtons.clear();

    float cardW = std::clamp(viewWidth * 0.56f, 480.f, 1100.f);
    float cardH = std::clamp(viewHeight * 0.84f, 500.f, 1050.f);
    float cardX = std::round((viewWidth - cardW) * 0.5f);
    float cardY = std::round((viewHeight - cardH) * 0.5f);

    float sidePad = std::round(cardW * 0.05f);
    float innerW = cardW - 2.f * sidePad;
    float startX = cardX + sidePad;

    float btnH = std::clamp(cardH * 0.070f, 36.f, 72.f);
    float gap = std::clamp(cardH * 0.020f, 12.f, 22.f);

    float col3W = std::floor((innerW - 2.f * gap) / 3.f);
    float col2W = std::floor((innerW - gap) / 2.f);

    float ySize = std::round(cardY + cardH * 0.23f);
    menuButtons.push_back({"SIZE_9", "9 x 9", {startX, ySize, col3W, btnH}, selectedBoardSize == 9, true, ButtonKind::MENU_OPTION});
    menuButtons.push_back({"SIZE_13", "13 x 13", {startX + col3W + gap, ySize, col3W, btnH}, selectedBoardSize == 13, true, ButtonKind::MENU_OPTION});
    menuButtons.push_back({"SIZE_19", "19 x 19", {startX + 2.f * (col3W + gap), ySize, col3W, btnH}, selectedBoardSize == 19, true, ButtonKind::MENU_OPTION});

    float yMode = std::round(cardY + cardH * 0.385f);
    bool isPvP = (selectedMode == GameMode::TWO_PLAYER);
    bool isPvAIBlack = (selectedMode == GameMode::PLAYER_VS_AI && selectedPlayerColor == StoneColor::BLACK);
    bool isPvAIWhite = (selectedMode == GameMode::PLAYER_VS_AI && selectedPlayerColor == StoneColor::WHITE);
    menuButtons.push_back({"MODE_PVP", "2 Players", {startX, yMode, col3W, btnH}, isPvP, true, ButtonKind::MENU_OPTION});
    menuButtons.push_back({"MODE_PVAI_BLACK", "vs AI (Black)", {startX + col3W + gap, yMode, col3W, btnH}, isPvAIBlack, true, ButtonKind::MENU_OPTION});
    menuButtons.push_back({"MODE_PVAI_WHITE", "vs AI (White)", {startX + 2.f * (col3W + gap), yMode, col3W, btnH}, isPvAIWhite, true, ButtonKind::MENU_OPTION});

    float yDiff = std::round(cardY + cardH * 0.54f);
    bool aiActive = (selectedMode == GameMode::PLAYER_VS_AI);
    menuButtons.push_back({"DIFF_EASY", "Easy", {startX, yDiff, col3W, btnH}, aiActive && selectedDifficulty == AIDifficulty::EASY, true, ButtonKind::MENU_OPTION});
    menuButtons.push_back({"DIFF_MED", "Medium", {startX + col3W + gap, yDiff, col3W, btnH}, aiActive && selectedDifficulty == AIDifficulty::MEDIUM, true, ButtonKind::MENU_OPTION});
    menuButtons.push_back({"DIFF_HARD", "Hard", {startX + 2.f * (col3W + gap), yDiff, col3W, btnH}, aiActive && selectedDifficulty == AIDifficulty::HARD, true, ButtonKind::MENU_OPTION});

    float yCustom = std::round(cardY + cardH * 0.695f);
    float smallH = std::clamp(cardH * 0.065f, 34.f, 66.f);
    std::string soundLbl = std::string("Sound: ") + (soundEnabled ? "ON" : "OFF");
    menuButtons.push_back({"CYCLE_THEME", "Board: " + themes[currentThemeIndex].name, {startX, yCustom, col2W, smallH}, false, true, ButtonKind::MENU_OPTION});
    menuButtons.push_back({"TOGGLE_SOUND", soundLbl, {startX + col2W + gap, yCustom, col2W, smallH}, soundEnabled, true, ButtonKind::MENU_OPTION});

    float yAction = std::round(cardY + cardH * 0.84f);
    float actionH = std::clamp(cardH * 0.085f, 42.f, 82.f);
    float startBtnW = std::floor(innerW * 0.42f);
    float restW = std::floor((innerW - startBtnW - 2.f * gap) * 0.5f);

    menuButtons.push_back({"START_GAME", "Start Game", {startX, yAction, startBtnW, actionH}, false, true, ButtonKind::MENU_START});
    menuButtons.push_back({"LOAD_GAME", "Load Game", {startX + startBtnW + gap, yAction, restW, actionH}, false, true, ButtonKind::MENU_SECONDARY});
    menuButtons.push_back({"EXIT_GAME", "Exit", {startX + startBtnW + gap + restW + gap, yAction, restW, actionH}, false, true, ButtonKind::MENU_SECONDARY});
}

void UI::buildGameButtons() {
    gameButtons.clear();
    float uiScale = std::clamp(viewHeight / 800.f, 0.85f, 1.65f);
    float pad = std::round(16.f * uiScale);
    float innerW = panelWidth - 2.f * pad;
    float x0 = panelX + pad;
    float gapX = std::round(10.f * uiScale);
    float gapY = std::round(8.f * uiScale);
    float colW = std::floor((innerW - gapX) * 0.5f);

    float btnH = std::clamp(viewHeight * 0.048f, 30.f, 62.f);
    float smallH = std::clamp(viewHeight * 0.042f, 28.f, 54.f);
    float bottomFooterReserve = std::round(34.f * uiScale);

    float totalButtonsHeight = 4.f * btnH + smallH + 4.f * gapY + bottomFooterReserve;
    float startY = std::max(viewHeight * 0.54f, std::round(viewHeight - totalButtonsHeight));

    bool canAct = !waitingForAI;
    bool inScoring = game.isAwaitingScoreConfirmation();
    std::string passOrConfirmLbl = inScoring ? "Confirm" : "Pass";

    gameButtons.push_back({"PASS", passOrConfirmLbl, {x0, startY, colW, btnH}, inScoring, canAct && !game.isGameOver(), ButtonKind::GAME_CONTROL});
    gameButtons.push_back({"UNDO", "Undo", {x0 + colW + gapX, startY, colW, btnH}, false, canAct && game.canUndo(), ButtonKind::GAME_CONTROL});

    float r2Y = startY + (btnH + gapY);
    gameButtons.push_back({"REDO", "Redo", {x0, r2Y, colW, btnH}, false, canAct && game.canRedo(), ButtonKind::GAME_CONTROL});
    gameButtons.push_back({"RESET", "Reset", {x0 + colW + gapX, r2Y, colW, btnH}, false, true, ButtonKind::GAME_CONTROL});

    float r3Y = startY + 2.f * (btnH + gapY);
    gameButtons.push_back({"SAVE", "Save", {x0, r3Y, colW, btnH}, false, canAct, ButtonKind::GAME_CONTROL});
    gameButtons.push_back({"LOAD", "Load", {x0 + colW + gapX, r3Y, colW, btnH}, false, canAct, ButtonKind::GAME_CONTROL});

    float r4Y = startY + 3.f * (btnH + gapY);
    gameButtons.push_back({"THEME", "Theme", {x0, r4Y, colW, btnH}, false, true, ButtonKind::GAME_CONTROL});
    gameButtons.push_back({"MENU", "Menu", {x0 + colW + gapX, r4Y, colW, btnH}, false, true, ButtonKind::GAME_CONTROL});

    float r5Y = startY + 4.f * (btnH + gapY);
    std::string sndText = soundEnabled ? ("SFX: " + getSoundThemeName()) : "SFX: OFF";
    int volPct = static_cast<int>(std::round(masterVolume));
    gameButtons.push_back({"SOUND_TOGGLE", sndText, {x0, r5Y, colW, smallH}, soundEnabled, true, ButtonKind::GAME_CONTROL});
    gameButtons.push_back({"VOL_CYCLE", "Vol: " + std::to_string(volPct) + "%", {x0 + colW + gapX, r5Y, colW, smallH}, false, true, ButtonKind::GAME_CONTROL});
}

void UI::buildVictoryBannerButtons() {
    bannerButtons.clear();

    float bannerW = std::clamp(viewWidth * 0.48f, 430.f, 840.f);
    float bannerH = std::clamp(viewHeight * 0.46f, 300.f, 560.f);
    float bannerX = std::round((viewWidth - bannerW) * 0.5f);
    float bannerY = std::round((viewHeight - bannerH) * 0.5f);

    float pad = std::round(bannerW * 0.05f);
    float innerW = bannerW - 2.f * pad;
    float gap = std::clamp(bannerW * 0.022f, 12.f, 20.f);
    float btnH = std::clamp(bannerH * 0.125f, 40.f, 66.f);
    float btnY = std::round(bannerY + bannerH - pad - btnH);
    float btnW = std::floor((innerW - 2.f * gap) / 3.f);

    bannerButtons.push_back({"BANNER_INSPECT", "Inspect Board", {bannerX + pad, btnY, btnW, btnH}, false, true, ButtonKind::GAME_CONTROL});
    bannerButtons.push_back({"BANNER_RESET", "Play Again", {bannerX + pad + btnW + gap, btnY, btnW, btnH}, false, true, ButtonKind::MENU_START});
    bannerButtons.push_back({"BANNER_MENU", "Main Menu", {bannerX + pad + 2.f * (btnW + gap), btnY, btnW, btnH}, false, true, ButtonKind::GAME_CONTROL});
}

void UI::run() {
    frameClock.restart();

    while (window.isOpen()) {
        float dt = frameClock.restart().asSeconds();
        lastPlaceAnimTimer = std::min(1.f, lastPlaceAnimTimer + dt * 7.5f);

        for (auto& fx : captureEffects) {
            fx.elapsed += dt;
        }
        captureEffects.erase(
            std::remove_if(captureEffects.begin(), captureEffects.end(),
                           [](const CaptureEffect& fx) { return fx.elapsed > 0.45f; }),
            captureEffects.end());

        processEvents();

        if (currentScreen == ScreenState::IN_GAME && game.isAITurn()) {
            if (!waitingForAI) {
                waitingForAI = true;
                aiDelayClock.restart();
                buildGameButtons();
            } else if (aiDelayClock.getElapsedTime().asMilliseconds() >= 130) {
                const Board& boardRef = game.getBoard();
                int n = boardRef.getSize();
                StoneColor mover = game.getCurrentTurn();
                StoneColor opponent = (mover == StoneColor::BLACK) ? StoneColor::WHITE : StoneColor::BLACK;
                int prevMoveCount = game.getMoveCount();

                std::vector<StoneColor> prevStones(n * n, StoneColor::EMPTY);
                for (int rr = 0; rr < n; ++rr) {
                    for (int cc = 0; cc < n; ++cc) {
                        prevStones[rr * n + cc] = boardRef.getStone(rr, cc);
                    }
                }

                UITrackSnapshot beforeUI = captureUISnapshot();
                bool aiActed = game.makeAIMove();
                waitingForAI = false;

                if (aiActed) {
                    uiUndoStack.push_back(std::move(beforeUI));
                    uiRedoStack.clear();

                    const Board& afterBoard = game.getBoard();
                    if (game.getMoveCount() > prevMoveCount) {
                        int placedR = -1;
                        int placedC = -1;
                        int capturedNow = 0;
                        for (int rr = 0; rr < n; ++rr) {
                            for (int cc = 0; cc < n; ++cc) {
                                StoneColor afterSt = afterBoard.getStone(rr, cc);
                                if (prevStones[rr * n + cc] == StoneColor::EMPTY && afterSt == mover) {
                                    placedR = rr;
                                    placedC = cc;
                                } else if (prevStones[rr * n + cc] == opponent && afterSt == StoneColor::EMPTY) {
                                    captureEffects.push_back({rr, cc, 0.f});
                                    ++capturedNow;
                                }
                            }
                        }

                        if (mover == StoneColor::BLACK) {
                            uiBlackCaptures += capturedNow;
                        } else {
                            uiWhiteCaptures += capturedNow;
                        }

                        uiLastMoveRow = placedR;
                        uiLastMoveCol = placedC;
                        uiConsecutivePasses = 0;
                        lastPlaceAnimTimer = 0.f;
                        invalidateHoverCache();

                        std::string aiLabel = (mover == StoneColor::BLACK) ? "AI (Black) " : "AI (White) ";
                        std::string moveEntry = "#" + std::to_string(game.getMoveCount()) + " " + aiLabel +
                                                ((placedR >= 0 && placedC >= 0) ? formatBoardCoord(placedR, placedC) : "");
                        if (capturedNow > 0) {
                            moveEntry += " (+" + std::to_string(capturedNow) + ")";
                        }
                        uiMoveHistory.push_back(moveEntry);

                        if (capturedNow > 0) {
                            setStatusMessage("AI captured " + std::to_string(capturedNow) +
                                             " stone(s)! " + game.getCurrentTurnString(), false);
                            playEventSound(GameEventType::STONE_CAPTURED);
                        } else {
                            setStatusMessage(game.getCurrentTurnString(), false);
                            playEventSound(GameEventType::STONE_PLACED);
                        }
                    } else {
                        ++uiConsecutivePasses;
                        uiLastMoveRow = -1;
                        uiLastMoveCol = -1;
                        invalidateHoverCache();
                        uiMoveHistory.push_back("Pass (AI)");
                        playEventSound(GameEventType::PASSED);

                        if (game.isAwaitingScoreConfirmation()) {
                            setStatusMessage("Both players passed (2/2). Click stones to mark Dead/Alive, then click Confirm.", false);
                        } else {
                            setStatusMessage("AI passed (" + std::to_string(uiConsecutivePasses) +
                                             "/2). " + game.getCurrentTurnString(), false);
                        }
                    }
                }
                buildGameButtons();
            }
        } else {
            waitingForAI = false;
        }

        bool nowOver = (currentScreen == ScreenState::IN_GAME) && game.isGameOver();
        if (nowOver && !wasGameOver) {
            showVictoryBanner = true;
            buildVictoryBannerButtons();
        } else if (!nowOver) {
            showVictoryBanner = false;
        }
        wasGameOver = nowOver;

        render();
    }
}

void UI::processEvents() {
    sf::Event event{};
    while (window.pollEvent(event)) {
        if (event.type == sf::Event::Closed) {
            window.close();
        } else if (event.type == sf::Event::Resized) {
            float newW = static_cast<float>(event.size.width);
            float newH = static_cast<float>(event.size.height);
            if (!isFullscreen) {
                windowedWidth = event.size.width;
                windowedHeight = event.size.height;
            }
            recalculateLayout(newW, newH);
            window.setView(sf::View(sf::FloatRect(0.f, 0.f, viewWidth, viewHeight)));
        } else if (event.type == sf::Event::KeyPressed) {
            handleKeyPressed(event.key.code);
        } else if (event.type == sf::Event::MouseMoved) {
            handleMouseMoved(event.mouseMove.x, event.mouseMove.y);
        } else if (event.type == sf::Event::MouseButtonPressed) {
            if (event.mouseButton.button == sf::Mouse::Left) {
                handleMousePressed(event.mouseButton.x, event.mouseButton.y);
            }
        }
    }
}

void UI::updateLiveMouseHover() {
    if (!window.hasFocus()) {
        return;
    }
    sf::Vector2i pixelPos = sf::Mouse::getPosition(window);
    sf::Vector2u winSz = window.getSize();
    if (pixelPos.x >= 0 && pixelPos.y >= 0 &&
        pixelPos.x <= static_cast<int>(winSz.x) &&
        pixelPos.y <= static_cast<int>(winSz.y)) {
        mouseWorldPos = window.mapPixelToCoords(pixelPos);
    }
}

void UI::toggleFullscreen() {
    isFullscreen = !isFullscreen;
    createOrRecreateWindow();
}

void UI::handleKeyPressed(sf::Keyboard::Key key) {
    if (key == sf::Keyboard::F11) {
        toggleFullscreen();
        return;
    }

    if (currentScreen == ScreenState::IN_GAME && !waitingForAI) {
        if (key == sf::Keyboard::Escape) {
            if (game.isGameOver() && showVictoryBanner) {
                showVictoryBanner = false;
            } else {
                handleInGameClick("MENU");
            }
            return;
        }
        if (key == sf::Keyboard::Enter && game.isAwaitingScoreConfirmation()) {
            handleInGameClick("PASS");
            return;
        }
        if (key == sf::Keyboard::Space && game.isAwaitingScoreConfirmation()) {
            if (game.resumeFromScoring()) {
                uiConsecutivePasses = 0;
                uiRedoStack.clear();
                invalidateHoverCache();
                setStatusMessage("Resumed playing from scoring. " + game.getCurrentTurnString(), false);
                buildGameButtons();
            }
            return;
        }
        if (key == sf::Keyboard::P && !game.isGameOver()) {
            handleInGameClick("PASS");
        } else if (key == sf::Keyboard::Z) {
            handleInGameClick("UNDO");
        } else if (key == sf::Keyboard::Y) {
            handleInGameClick("REDO");
        } else if (key == sf::Keyboard::R) {
            handleInGameClick("RESET");
        } else if (key == sf::Keyboard::T) {
            handleInGameClick("THEME");
        }
    }
}

void UI::handleMouseMoved(int pixelX, int pixelY) {
    mouseWorldPos = window.mapPixelToCoords(sf::Vector2i(pixelX, pixelY));
    if (currentScreen == ScreenState::IN_GAME && !showVictoryBanner) {
        int r = -1;
        int c = -1;
        if (worldPosToBoardCoord(mouseWorldPos.x, mouseWorldPos.y, r, c)) {
            hoverRow = r;
            hoverCol = c;
        } else {
            hoverRow = -1;
            hoverCol = -1;
        }
    } else {
        hoverRow = -1;
        hoverCol = -1;
    }
}

void UI::handleMousePressed(int pixelX, int pixelY) {
    mouseWorldPos = window.mapPixelToCoords(sf::Vector2i(pixelX, pixelY));

    if (currentScreen == ScreenState::MAIN_MENU) {
        for (const auto& btn : menuButtons) {
            if (btn.enabled && btn.bounds.contains(mouseWorldPos)) {
                handleMenuClick(btn.id);
                return;
            }
        }
        return;
    }

    if (game.isGameOver() && showVictoryBanner) {
        for (const auto& bBtn : bannerButtons) {
            if (bBtn.enabled && bBtn.bounds.contains(mouseWorldPos)) {
                handleBannerClick(bBtn.id);
                return;
            }
        }
        for (const auto& btn : gameButtons) {
            if (btn.enabled && btn.bounds.contains(mouseWorldPos)) {
                handleInGameClick(btn.id);
                return;
            }
        }
        return;
    }

    for (const auto& btn : gameButtons) {
        if (btn.enabled && btn.bounds.contains(mouseWorldPos)) {
            handleInGameClick(btn.id);
            return;
        }
    }

    if (game.isGameOver()) {
        if (statusBoxBounds.contains(mouseWorldPos)) {
            showVictoryBanner = true;
            return;
        }
        int r = -1;
        int c = -1;
        if (worldPosToBoardCoord(mouseWorldPos.x, mouseWorldPos.y, r, c)) {
            setStatusMessage("Final score confirmed. Click Status Box for Banner or Reset to play again.", false);
        }
        return;
    }

    if (game.isAwaitingScoreConfirmation()) {
        int r = -1;
        int c = -1;
        if (worldPosToBoardCoord(mouseWorldPos.x, mouseWorldPos.y, r, c)) {
            if (game.toggleDeadStoneGroup(r, c)) {
                playEventSound(GameEventType::STONE_PLACED);
                setStatusMessage("Toggled Dead/Alive stone group. Click Confirm to finalize score.", false);
                buildGameButtons();
            }
        }
        return;
    }

    if (!waitingForAI && !game.isAITurn() && game.getPhase() == GamePhase::PLAYING) {
        int r = -1;
        int c = -1;
        if (worldPosToBoardCoord(mouseWorldPos.x, mouseWorldPos.y, r, c)) {
            const Board& boardRef = game.getBoard();
            int n = boardRef.getSize();
            StoneColor mover = game.getCurrentTurn();
            StoneColor opponent = (mover == StoneColor::BLACK) ? StoneColor::WHITE : StoneColor::BLACK;

            std::vector<StoneColor> prevStones(n * n, StoneColor::EMPTY);
            for (int rr = 0; rr < n; ++rr) {
                for (int cc = 0; cc < n; ++cc) {
                    prevStones[rr * n + cc] = boardRef.getStone(rr, cc);
                }
            }

            UITrackSnapshot beforeUI = captureUISnapshot();

            if (game.makeMove(r, c)) {
                uiUndoStack.push_back(std::move(beforeUI));
                uiRedoStack.clear();

                int capturedNow = 0;
                const Board& afterBoard = game.getBoard();
                for (int rr = 0; rr < n; ++rr) {
                    for (int cc = 0; cc < n; ++cc) {
                        if (prevStones[rr * n + cc] == opponent &&
                            afterBoard.getStone(rr, cc) == StoneColor::EMPTY) {
                            captureEffects.push_back({rr, cc, 0.f});
                            ++capturedNow;
                        }
                    }
                }

                if (mover == StoneColor::BLACK) {
                    uiBlackCaptures += capturedNow;
                } else {
                    uiWhiteCaptures += capturedNow;
                }

                uiLastMoveRow = r;
                uiLastMoveCol = c;
                uiConsecutivePasses = 0;
                lastPlaceAnimTimer = 0.f;
                invalidateHoverCache();

                std::string moveEntry = "#" + std::to_string(game.getMoveCount()) + " " +
                                        ((mover == StoneColor::BLACK) ? "Black " : "White ") +
                                        formatBoardCoord(r, c);
                if (capturedNow > 0) {
                    moveEntry += " (+" + std::to_string(capturedNow) + ")";
                }
                uiMoveHistory.push_back(moveEntry);

                if (capturedNow > 0) {
                    setStatusMessage("Captured " + std::to_string(capturedNow) +
                                     " stone(s)! " + game.getCurrentTurnString(), false);
                    playEventSound(GameEventType::STONE_CAPTURED);
                } else {
                    setStatusMessage(game.getCurrentTurnString(), false);
                    playEventSound(GameEventType::STONE_PLACED);
                }
            } else {
                if (!game.getBoard().isEmpty(r, c)) {
                    setStatusMessage("Invalid move: Intersection is already occupied.", true);
                } else {
                    setStatusMessage("Invalid move: Violates Suicide or SuperKo rule.", true);
                }
            }
            buildGameButtons();
        }
    }
}

void UI::handleBannerClick(const std::string& btnId) {
    if (btnId == "BANNER_INSPECT") {
        showVictoryBanner = false;
    } else if (btnId == "BANNER_RESET") {
        showVictoryBanner = false;
        handleInGameClick("RESET");
    } else if (btnId == "BANNER_MENU") {
        showVictoryBanner = false;
        handleInGameClick("MENU");
    }
}

void UI::handleMenuClick(const std::string& btnId) {
    if (btnId == "SIZE_9") {
        selectedBoardSize = 9;
        statusIsWarning = false;
    } else if (btnId == "SIZE_13") {
        selectedBoardSize = 13;
        statusIsWarning = false;
    } else if (btnId == "SIZE_19") {
        selectedBoardSize = 19;
        statusIsWarning = false;
    } else if (btnId == "MODE_PVP") {
        selectedMode = GameMode::TWO_PLAYER;
        statusIsWarning = false;
    } else if (btnId == "MODE_PVAI_BLACK") {
        selectedMode = GameMode::PLAYER_VS_AI;
        selectedPlayerColor = StoneColor::BLACK;
        statusIsWarning = false;
    } else if (btnId == "MODE_PVAI_WHITE") {
        selectedMode = GameMode::PLAYER_VS_AI;
        selectedPlayerColor = StoneColor::WHITE;
        statusIsWarning = false;
    } else if (btnId == "DIFF_EASY") {
        selectedMode = GameMode::PLAYER_VS_AI;
        selectedDifficulty = AIDifficulty::EASY;
        statusIsWarning = false;
    } else if (btnId == "DIFF_MED") {
        selectedMode = GameMode::PLAYER_VS_AI;
        selectedDifficulty = AIDifficulty::MEDIUM;
        statusIsWarning = false;
    } else if (btnId == "DIFF_HARD") {
        selectedMode = GameMode::PLAYER_VS_AI;
        selectedDifficulty = AIDifficulty::HARD;
        statusIsWarning = false;
    } else if (btnId == "CYCLE_THEME") {
        currentThemeIndex = (currentThemeIndex + 1) % static_cast<int>(themes.size());
        menuBgDirty = true;
        statusIsWarning = false;
    } else if (btnId == "TOGGLE_SOUND") {
        soundEnabled = !soundEnabled;
        statusIsWarning = false;
    } else if (btnId == "START_GAME") {
        game = Game(selectedBoardSize, selectedMode, Board::DEFAULT_KOMI);
        game.setAIDifficulty(selectedDifficulty);
        StoneColor aiCol = (selectedPlayerColor == StoneColor::BLACK) ? StoneColor::WHITE : StoneColor::BLACK;
        game.setAIColor(aiCol);
        resetUITracking();
        setStatusMessage(game.getCurrentTurnString(), false);
        wasGameOver = false;
        showVictoryBanner = false;
        currentScreen = ScreenState::IN_GAME;
        recalculateLayout(viewWidth, viewHeight);
        return;
    } else if (btnId == "LOAD_GAME") {
        if (game.loadFromFile(saveFilePath.string())) {
            selectedBoardSize = game.getBoard().getSize();
            selectedMode = game.getGameMode();
            selectedDifficulty = game.getAIDifficulty();
            selectedPlayerColor = (game.getAIColor() == StoneColor::BLACK) ? StoneColor::WHITE : StoneColor::BLACK;
            resetUITracking();
            loadUIMetadata();
            uiConsecutivePasses = game.getConsecutivePasses();
            wasGameOver = game.isGameOver();
            showVictoryBanner = game.isGameOver();
            setStatusMessage("Loaded saved game. " + game.getCurrentTurnString(), false);
            currentScreen = ScreenState::IN_GAME;
            recalculateLayout(viewWidth, viewHeight);
        } else {
            setStatusMessage("Could not load save file: saves/savegame.txt", true);
        }
        return;
    } else if (btnId == "EXIT_GAME") {
        window.close();
        return;
    }

    buildMenuButtons();
}

void UI::handleInGameClick(const std::string& btnId) {
    if (btnId == "PASS") {
        if (game.isAwaitingScoreConfirmation()) {
            if (game.confirmScore()) {
                uiRedoStack.clear();
                playEventSound(GameEventType::GAME_OVER);
                showVictoryBanner = true;
                wasGameOver = true;
                buildVictoryBannerButtons();
            }
        } else {
            StoneColor passer = game.getCurrentTurn();
            UITrackSnapshot beforeUI = captureUISnapshot();
            if (game.passTurn()) {
                uiUndoStack.push_back(std::move(beforeUI));
                uiRedoStack.clear();
                ++uiConsecutivePasses;
                uiLastMoveRow = -1;
                uiLastMoveCol = -1;
                invalidateHoverCache();

                std::string passWho = (passer == StoneColor::BLACK) ? "Black" : "White";
                uiMoveHistory.push_back("Pass (" + passWho + ")");
                playEventSound(GameEventType::PASSED);

                if (game.isAwaitingScoreConfirmation()) {
                    setStatusMessage("Both players passed (2/2). Click stones to mark Dead/Alive, then click Confirm.", false);
                } else {
                    setStatusMessage(passWho + " passed (" + std::to_string(uiConsecutivePasses) +
                                     "/2). " + game.getCurrentTurnString(), false);
                }
            }
        }
    } else if (btnId == "UNDO") {
        waitingForAI = false;
        std::size_t prevUndoSize = game.getUndoStackSize();
        if (game.undo()) {
            std::size_t newUndoSize = game.getUndoStackSize();
            std::size_t steps = (prevUndoSize > newUndoSize) ? (prevUndoSize - newUndoSize) : 1;
            for (std::size_t i = 0; i < steps; ++i) {
                uiRedoStack.push_back(captureUISnapshot());
                if (!uiUndoStack.empty()) {
                    restoreUISnapshot(uiUndoStack.back());
                    uiUndoStack.pop_back();
                }
            }
            uiConsecutivePasses = game.getConsecutivePasses();
            captureEffects.clear();
            setStatusMessage("Undid last action. " + game.getCurrentTurnString(), false);
        }
        showVictoryBanner = game.isGameOver();
        wasGameOver = game.isGameOver();
    } else if (btnId == "REDO") {
        waitingForAI = false;
        std::size_t prevRedoSize = game.getRedoStackSize();
        if (game.redo()) {
            std::size_t newRedoSize = game.getRedoStackSize();
            std::size_t steps = (prevRedoSize > newRedoSize) ? (prevRedoSize - newRedoSize) : 1;
            for (std::size_t i = 0; i < steps; ++i) {
                uiUndoStack.push_back(captureUISnapshot());
                if (!uiRedoStack.empty()) {
                    restoreUISnapshot(uiRedoStack.back());
                    uiRedoStack.pop_back();
                }
            }
            uiConsecutivePasses = game.getConsecutivePasses();
            playEventSound(GameEventType::STONE_PLACED);
            if (game.isAwaitingScoreConfirmation()) {
                setStatusMessage("Both players passed (2/2). Click stones to mark Dead/Alive, then click Confirm.", false);
            } else {
                setStatusMessage("Redid action. " + game.getCurrentTurnString(), false);
            }
        }
        showVictoryBanner = game.isGameOver();
        wasGameOver = game.isGameOver();
    } else if (btnId == "RESET") {
        waitingForAI = false;
        showVictoryBanner = false;
        wasGameOver = false;
        game.resetGame();
        resetUITracking();
        setStatusMessage("Board reset. " + game.getCurrentTurnString(), false);
    } else if (btnId == "SAVE") {
        if (game.saveToFile(saveFilePath.string())) {
            saveUIMetadata();
            setStatusMessage("Game saved to saves/savegame.txt", false);
        } else {
            setStatusMessage("Failed to save game.", true);
        }
    } else if (btnId == "LOAD") {
        waitingForAI = false;
        if (game.loadFromFile(saveFilePath.string())) {
            selectedBoardSize = game.getBoard().getSize();
            selectedMode = game.getGameMode();
            selectedDifficulty = game.getAIDifficulty();
            selectedPlayerColor = (game.getAIColor() == StoneColor::BLACK) ? StoneColor::WHITE : StoneColor::BLACK;
            resetUITracking();
            loadUIMetadata();
            uiConsecutivePasses = game.getConsecutivePasses();
            showVictoryBanner = game.isGameOver();
            wasGameOver = game.isGameOver();
            recalculateLayout(viewWidth, viewHeight);
            setStatusMessage("Game loaded. " + game.getCurrentTurnString(), false);
        } else {
            setStatusMessage("Could not load save file: saves/savegame.txt", true);
        }
    } else if (btnId == "THEME") {
        currentThemeIndex = (currentThemeIndex + 1) % static_cast<int>(themes.size());
        menuBgDirty = true;
        setStatusMessage("Board theme changed to: " + themes[currentThemeIndex].name, false);
    } else if (btnId == "SOUND_TOGGLE") {
        if (soundEnabled && soundThemeIndex == 0) {
            soundThemeIndex = 1;
            setStatusMessage("Sound theme: " + getSoundThemeName(), false);
        } else if (soundEnabled && soundThemeIndex == 1) {
            soundEnabled = false;
            setStatusMessage("Sound effects muted.", false);
        } else {
            soundEnabled = true;
            soundThemeIndex = 0;
            setStatusMessage("Sound effects enabled (" + getSoundThemeName() + ").", false);
        }
    } else if (btnId == "VOL_CYCLE") {
        masterVolume += 25.f;
        if (masterVolume > 100.f) {
            masterVolume = 25.f;
        }
        soundEnabled = true;
        setStatusMessage("Sound volume: " + std::to_string(static_cast<int>(masterVolume)) + "%", false);
    } else if (btnId == "MENU") {
        waitingForAI = false;
        showVictoryBanner = false;
        statusIsWarning = false;
        currentScreen = ScreenState::MAIN_MENU;
        buildMenuButtons();
        return;
    }

    buildGameButtons();
}

bool UI::worldPosToBoardCoord(float wx, float wy, int& outRow, int& outCol) const {
    int n = game.getBoard().getSize();
    if (cellSize <= 1.f) {
        return false;
    }

    float relX = (wx - boardOriginX) / cellSize;
    float relY = (wy - boardOriginY) / cellSize;

    int col = static_cast<int>(std::round(relX));
    int row = static_cast<int>(std::round(relY));

    if (row < 0 || row >= n || col < 0 || col >= n) {
        return false;
    }

    float exactX = boardOriginX + static_cast<float>(col) * cellSize;
    float exactY = boardOriginY + static_cast<float>(row) * cellSize;
    float distSq = (wx - exactX) * (wx - exactX) + (wy - exactY) * (wy - exactY);
    float maxRadius = cellSize * 0.47f;

    if (distSq <= maxRadius * maxRadius) {
        outRow = row;
        outCol = col;
        return true;
    }
    return false;
}

void UI::render() {
    updateLiveMouseHover();
    window.clear(themes[currentThemeIndex].boardFill);
    if (currentScreen == ScreenState::MAIN_MENU) {
        renderMainMenu();
    } else {
        renderInGame();
    }
    window.display();
}

void UI::renderMenuBoardBackground(sf::RenderTarget& target) {
    const BoardTheme& theme = themes[currentThemeIndex];

    sf::RectangleShape woodBg(sf::Vector2f(viewWidth, viewHeight));
    woodBg.setPosition(0.f, 0.f);
    woodBg.setFillColor(theme.boardFill);
    target.draw(woodBg);

    float menuCellSize = std::floor(std::clamp(viewHeight / 14.f, 38.f, 96.f));
    float centerX = std::round(viewWidth * 0.5f);
    float centerY = std::round(viewHeight * 0.5f);

    int halfCols = static_cast<int>(std::ceil((viewWidth * 0.5f) / menuCellSize)) + 1;
    int halfRows = static_cast<int>(std::ceil((viewHeight * 0.5f) / menuCellSize)) + 1;

    float lineThick = (menuCellSize >= 24.f) ? 2.0f : 1.0f;
    float halfThick = (lineThick >= 2.0f) ? (lineThick * 0.5f) : 0.f;

    for (int dc = -halfCols; dc <= halfCols; ++dc) {
        float x = std::round(centerX + static_cast<float>(dc) * menuCellSize);
        if (x < -lineThick || x > viewWidth + lineThick) continue;

        sf::RectangleShape vLine(sf::Vector2f(lineThick, viewHeight));
        vLine.setOrigin(halfThick, 0.f);
        vLine.setPosition(x, 0.f);
        vLine.setFillColor(sf::Color::Black);
        target.draw(vLine);
    }

    for (int dr = -halfRows; dr <= halfRows; ++dr) {
        float y = std::round(centerY + static_cast<float>(dr) * menuCellSize);
        if (y < -lineThick || y > viewHeight + lineThick) continue;

        sf::RectangleShape hLine(sf::Vector2f(viewWidth, lineThick));
        hLine.setOrigin(0.f, halfThick);
        hLine.setPosition(0.f, y);
        hLine.setFillColor(sf::Color::Black);
        target.draw(hLine);
    }

    float hoshiR = std::max(2.8f, std::round(menuCellSize * 0.115f));
    for (int dr = -halfRows; dr <= halfRows; ++dr) {
        if (dr % 6 != 0) continue;
        for (int dc = -halfCols; dc <= halfCols; ++dc) {
            if (dc % 6 != 0) continue;
            float sx = std::round(centerX + static_cast<float>(dc) * menuCellSize);
            float sy = std::round(centerY + static_cast<float>(dr) * menuCellSize);
            if (sx >= 0.f && sx <= viewWidth && sy >= 0.f && sy <= viewHeight) {
                sf::CircleShape star(hoshiR, 20);
                star.setOrigin(hoshiR, hoshiR);
                star.setPosition(sx, sy);
                star.setFillColor(sf::Color::Black);
                target.draw(star);
            }
        }
    }

    struct DecoStone {
        int dc;
        int dr;
        StoneColor color;
    };
    int edgeC = std::max(5, halfCols - 2);
    int edgeR = std::max(4, halfRows - 2);

    const DecoStone decoStones[] = {
        {-edgeC, -edgeR, StoneColor::BLACK},
        {-edgeC + 1, -edgeR + 2, StoneColor::BLACK},
        {-edgeC + 2, -edgeR, StoneColor::WHITE},
        {-edgeC + 3, -edgeR + 1, StoneColor::WHITE},
        {-edgeC + 1, -edgeR, StoneColor::BLACK},
        {-edgeC, edgeR - 1, StoneColor::WHITE},
        {-edgeC + 1, edgeR, StoneColor::WHITE},
        {-edgeC + 2, edgeR - 1, StoneColor::BLACK},
        {-edgeC + 1, edgeR - 2, StoneColor::BLACK},
        {-edgeC + 2, edgeR - 3, StoneColor::BLACK},
        {edgeC, -edgeR + 1, StoneColor::WHITE},
        {edgeC - 1, -edgeR, StoneColor::WHITE},
        {edgeC - 2, -edgeR + 1, StoneColor::BLACK},
        {edgeC - 1, -edgeR + 2, StoneColor::WHITE},
        {edgeC - 2, -edgeR + 3, StoneColor::BLACK},
        {edgeC, edgeR, StoneColor::BLACK},
        {edgeC - 1, edgeR - 1, StoneColor::BLACK},
        {edgeC - 2, edgeR, StoneColor::WHITE},
        {edgeC - 3, edgeR - 1, StoneColor::WHITE},
        {edgeC - 1, edgeR - 3, StoneColor::BLACK}
    };

    float stoneR = menuCellSize * 0.455f;
    for (const auto& st : decoStones) {
        float sx = std::round(centerX + static_cast<float>(st.dc) * menuCellSize);
        float sy = std::round(centerY + static_cast<float>(st.dr) * menuCellSize);
        if (sx >= -stoneR && sx <= viewWidth + stoneR && sy >= -stoneR && sy <= viewHeight + stoneR) {
            drawStoneToTarget(target, sx, sy, stoneR, st.color, 255);
        }
    }
}

void UI::renderMainMenu() {
    float cardW = std::clamp(viewWidth * 0.56f, 480.f, 1100.f);
    float cardH = std::clamp(viewHeight * 0.84f, 500.f, 1050.f);
    float cardX = std::round((viewWidth - cardW) * 0.5f);
    float cardY = std::round((viewHeight - cardH) * 0.5f);
    float sidePad = std::round(cardW * 0.05f);

    unsigned int texW = static_cast<unsigned int>(std::max(1.f, std::round(viewWidth)));
    unsigned int texH = static_cast<unsigned int>(std::max(1.f, std::round(viewHeight)));

    bool texReady = (menuBgTex.getSize().x == texW && menuBgTex.getSize().y == texH);
    if (!texReady) {
        texReady = menuBgTex.create(texW, texH);
        if (texReady) {
            menuBgTex.setSmooth(true);
        }
        if (blurShaderReady) {
            if (menuBlurTempTex.create(texW, texH)) {
                menuBlurTempTex.setSmooth(true);
            } else {
                blurShaderReady = false;
            }
        }
        menuBgDirty = true;
    }

    if (texReady) {
        if (menuBgDirty) {
            menuBgTex.setView(sf::View(sf::FloatRect(0.f, 0.f, viewWidth, viewHeight)));
            menuBgTex.clear(themes[currentThemeIndex].boardFill);
            renderMenuBoardBackground(menuBgTex);
            menuBgTex.display();
            menuBgDirty = false;
        }

        sf::Sprite sharpBgSprite(menuBgTex.getTexture());
        sharpBgSprite.setPosition(0.f, 0.f);
        window.draw(sharpBgSprite);

        if (blurShaderReady && menuBlurTempTex.getSize() == sf::Vector2u(texW, texH)) {
            float uiScale = std::clamp(viewHeight / 800.f, 0.85f, 1.80f);
            float blurRadius = 2.2f * uiScale;

            menuBlurTempTex.setView(sf::View(sf::FloatRect(0.f, 0.f, viewWidth, viewHeight)));
            menuBlurTempTex.clear(sf::Color::Transparent);
            menuBlurShader.setUniform("texture", sf::Shader::CurrentTexture);
            menuBlurShader.setUniform("direction", sf::Glsl::Vec2(1.0f / static_cast<float>(texW), 0.0f));
            menuBlurShader.setUniform("radius", blurRadius);
            menuBlurTempTex.draw(sharpBgSprite, &menuBlurShader);
            menuBlurTempTex.display();

            int rx = std::clamp(static_cast<int>(cardX), 0, static_cast<int>(texW) - 1);
            int ry = std::clamp(static_cast<int>(cardY), 0, static_cast<int>(texH) - 1);
            int rw = std::clamp(static_cast<int>(std::round(cardW)), 1, static_cast<int>(texW) - rx);
            int rh = std::clamp(static_cast<int>(std::round(cardH)), 1, static_cast<int>(texH) - ry);

            sf::Sprite blurCardSprite(menuBlurTempTex.getTexture(), sf::IntRect(rx, ry, rw, rh));
            blurCardSprite.setPosition(static_cast<float>(rx), static_cast<float>(ry));
            menuBlurShader.setUniform("texture", sf::Shader::CurrentTexture);
            menuBlurShader.setUniform("direction", sf::Glsl::Vec2(0.0f, 1.0f / static_cast<float>(texH)));
            menuBlurShader.setUniform("radius", blurRadius);
            window.draw(blurCardSprite, &menuBlurShader);

            sf::RectangleShape glassTint(sf::Vector2f(cardW, cardH));
            glassTint.setPosition(cardX, cardY);
            glassTint.setFillColor(sf::Color(43, 30, 15, 165));
            window.draw(glassTint);
        } else {
            sf::RectangleShape fallbackBackdrop(sf::Vector2f(cardW, cardH));
            fallbackBackdrop.setPosition(cardX, cardY);
            fallbackBackdrop.setFillColor(sf::Color(43, 30, 15, 232));
            window.draw(fallbackBackdrop);
        }
    } else {
        renderMenuBoardBackground(window);
        sf::RectangleShape fallbackBackdrop(sf::Vector2f(cardW, cardH));
        fallbackBackdrop.setPosition(cardX, cardY);
        fallbackBackdrop.setFillColor(sf::Color(43, 30, 15, 232));
        window.draw(fallbackBackdrop);
    }

    float stoneDecoR = std::clamp(cardH * 0.034f, 15.f, 34.f);
    drawStone(cardX + cardW * 0.11f, cardY + cardH * 0.090f, stoneDecoR, StoneColor::BLACK);
    drawStone(cardX + cardW * 0.89f, cardY + cardH * 0.090f, stoneDecoR, StoneColor::WHITE);

    unsigned int titleSz = static_cast<unsigned int>(std::clamp(cardH * 0.054f, 24.f, 50.f));
    unsigned int subSz = static_cast<unsigned int>(std::clamp(cardH * 0.025f, 13.f, 24.f));

    drawCenteredText(
        "GO GAME (CO VAY)",
        titleSz,
        {cardX + cardW * 0.15f, cardY + cardH * 0.040f, cardW * 0.70f, cardH * 0.075f},
        WoodPalette::GoldAccent,
        true);

    drawCenteredText(
        "Chinese Rules  |  Komi 7.5  |  F11 Fullscreen",
        subSz,
        {cardX, cardY + cardH * 0.122f, cardW, cardH * 0.040f},
        WoodPalette::MenuOptText,
        false);

    if (fontLoaded) {
        unsigned int labelSz = static_cast<unsigned int>(std::clamp(cardH * 0.027f, 14.f, 26.f));
        auto drawSectionTitle = [&](const std::string& title, float yRatio) {
            sf::Text t;
            t.setFont(font);
            t.setString(title);
            t.setCharacterSize(labelSz);
            t.setStyle(sf::Text::Bold);
            t.setFillColor(WoodPalette::MenuSectionTitle);
            t.setPosition(std::round(cardX + sidePad), std::round(cardY + cardH * yRatio));
            window.draw(t);
        };

        drawSectionTitle("1. Board Size", 0.185f);
        drawSectionTitle("2. Game Mode", 0.340f);
        drawSectionTitle("3. AI Difficulty (for Player vs AI)", 0.495f);
        drawSectionTitle("4. Appearance & Audio", 0.650f);
    }

    for (const auto& btn : menuButtons) {
        drawButton(btn);
    }

    if (statusIsWarning) {
        unsigned int warnSz = static_cast<unsigned int>(std::clamp(cardH * 0.023f, 13.f, 22.f));
        drawCenteredText(
            statusMessage,
            warnSz,
            {cardX + 20.f, cardY + cardH * 0.94f, cardW - 40.f, cardH * 0.055f},
            sf::Color(255, 158, 120),
            false);
    }
}

void UI::renderInGame() {
    renderBoard();
    renderSidePanel();

    if (game.isGameOver() && showVictoryBanner) {
        renderVictoryBanner();
    }
}

void UI::renderBoard() {
    const Board& board = game.getBoard();
    int n = board.getSize();
    const BoardTheme& theme = themes[currentThemeIndex];
    GamePhase phase = game.getPhase();

    sf::RectangleShape fullBoardBg(sf::Vector2f(panelX, viewHeight));
    fullBoardBg.setPosition(0.f, 0.f);
    fullBoardBg.setFillColor(theme.boardFill);
    window.draw(fullBoardBg);

    float gridSpan = static_cast<float>(n - 1) * cellSize;
    float lineThickness = (cellSize >= 24.f) ? 2.0f : 1.0f;
    float halfThick = (lineThickness >= 2.0f) ? (lineThickness * 0.5f) : 0.f;

    for (int i = 0; i < n; ++i) {
        float offset = std::round(static_cast<float>(i) * cellSize);

        sf::RectangleShape hLine(sf::Vector2f(gridSpan + lineThickness, lineThickness));
        hLine.setOrigin(halfThick, halfThick);
        hLine.setPosition(std::round(boardOriginX), std::round(boardOriginY + offset));
        hLine.setFillColor(sf::Color::Black);
        window.draw(hLine);

        sf::RectangleShape vLine(sf::Vector2f(lineThickness, gridSpan + lineThickness));
        vLine.setOrigin(halfThick, halfThick);
        vLine.setPosition(std::round(boardOriginX + offset), std::round(boardOriginY));
        vLine.setFillColor(sf::Color::Black);
        window.draw(vLine);
    }

    if (fontLoaded && cellSize >= 14.f) {
        const std::string colLetters = "ABCDEFGHJKLMNOPQRST";
        unsigned int coordFontSize = static_cast<unsigned int>(std::clamp(cellSize * 0.40f, 10.f, 24.f));
        float labelDist = cellSize * 0.84f;
        float boxHalfH = static_cast<float>(coordFontSize) * 0.75f;

        for (int i = 0; i < n && i < static_cast<int>(colLetters.size()); ++i) {
            float pos = static_cast<float>(i) * cellSize;

            std::string cStr(1, colLetters[static_cast<std::size_t>(i)]);
            drawCenteredText(cStr, coordFontSize,
                             {boardOriginX + pos - cellSize * 0.5f, boardOriginY - labelDist - boxHalfH, cellSize, boxHalfH * 2.f},
                             theme.coordText, true);
            drawCenteredText(cStr, coordFontSize,
                             {boardOriginX + pos - cellSize * 0.5f, boardOriginY + gridSpan + labelDist - boxHalfH, cellSize, boxHalfH * 2.f},
                             theme.coordText, true);

            std::string rStr = std::to_string(n - i);
            float rBoxW = std::max(28.f, cellSize * 0.8f);
            drawCenteredText(rStr, coordFontSize,
                             {boardOriginX - labelDist - rBoxW * 0.5f, boardOriginY + pos - boxHalfH, rBoxW, boxHalfH * 2.f},
                             theme.coordText, true);
            drawCenteredText(rStr, coordFontSize,
                             {boardOriginX + gridSpan + labelDist - rBoxW * 0.5f, boardOriginY + pos - boxHalfH, rBoxW, boxHalfH * 2.f},
                             theme.coordText, true);
        }
    }

    float hoshiRadius = std::max(2.8f, std::round(cellSize * 0.115f));
    for (int r = 0; r < n; ++r) {
        for (int c = 0; c < n; ++c) {
            if (isStarPoint(n, r, c)) {
                sf::CircleShape star(hoshiRadius, 20);
                star.setOrigin(hoshiRadius, hoshiRadius);
                star.setPosition(
                    std::round(boardOriginX + static_cast<float>(c) * cellSize),
                    std::round(boardOriginY + static_cast<float>(r) * cellSize));
                star.setFillColor(sf::Color::Black);
                window.draw(star);
            }
        }
    }

    for (const auto& fx : captureEffects) {
        float progress = std::clamp(fx.elapsed / 0.45f, 0.f, 1.f);
        float rad = cellSize * (0.18f + 0.24f * progress);
        sf::Uint8 alpha = static_cast<sf::Uint8>((1.f - progress) * 110.f);
        sf::CircleShape pulse(rad, 24);
        pulse.setOrigin(rad, rad);
        pulse.setPosition(
            boardOriginX + static_cast<float>(fx.col) * cellSize,
            boardOriginY + static_cast<float>(fx.row) * cellSize);
        pulse.setFillColor(sf::Color(195, 48, 28, alpha));
        window.draw(pulse);
    }

    if (phase == GamePhase::PLAYING && !waitingForAI && !game.isAITurn() && board.isValidPosition(hoverRow, hoverCol)) {
        if (board.isEmpty(hoverRow, hoverCol)) {
            float hx = boardOriginX + static_cast<float>(hoverCol) * cellSize;
            float hy = boardOriginY + static_cast<float>(hoverRow) * cellSize;

            if (canPlacePreview(hoverRow, hoverCol)) {
                drawStone(hx, hy, cellSize * 0.45f, game.getCurrentTurn(), 115);
            } else {
                float warnR = cellSize * 0.24f;
                sf::CircleShape warnDisc(warnR, 24);
                warnDisc.setOrigin(warnR, warnR);
                warnDisc.setPosition(hx, hy);
                warnDisc.setFillColor(sf::Color(195, 42, 32, 110));
                window.draw(warnDisc);
            }
        }
    }

    float baseStoneRadius = cellSize * 0.455f;

    if (phase == GamePhase::SCORING && !showVictoryBanner &&
        board.isValidPosition(hoverRow, hoverCol) && !board.isEmpty(hoverRow, hoverCol)) {
        std::vector<Board::Position> hoveredGroup;
        board.getGroupAndLiberties(hoverRow, hoverCol, hoveredGroup);
        for (const Board::Position& pos : hoveredGroup) {
            float gx = boardOriginX + static_cast<float>(pos.col) * cellSize;
            float gy = boardOriginY + static_cast<float>(pos.row) * cellSize;
            sf::CircleShape hl(baseStoneRadius + 3.f, 28);
            hl.setOrigin(baseStoneRadius + 3.f, baseStoneRadius + 3.f);
            hl.setPosition(gx, gy);
            hl.setFillColor(sf::Color(230, 185, 90, 130));
            window.draw(hl);
        }
    }

    bool showDeadOverlay = (phase == GamePhase::SCORING || phase == GamePhase::GAME_OVER);

    for (int r = 0; r < n; ++r) {
        for (int c = 0; c < n; ++c) {
            StoneColor cell = board.getStone(r, c);
            if (cell == StoneColor::EMPTY) {
                continue;
            }
            float cx = boardOriginX + static_cast<float>(c) * cellSize;
            float cy = boardOriginY + static_cast<float>(r) * cellSize;

            bool isDeadStone = showDeadOverlay && game.isMarkedDead(r, c);
            if (isDeadStone) {
                drawStone(cx, cy, baseStoneRadius * 0.92f, cell, 105);

                float xLen = baseStoneRadius * 1.15f;
                float xThick = std::max(2.0f, cellSize * 0.08f);
                for (float angle : {45.f, -45.f}) {
                    sf::RectangleShape bar(sf::Vector2f(xLen, xThick));
                    bar.setOrigin(xLen * 0.5f, xThick * 0.5f);
                    bar.setPosition(cx, cy);
                    bar.setRotation(angle);
                    bar.setFillColor(sf::Color(215, 46, 36, 235));
                    window.draw(bar);
                }
            } else {
                float radius = baseStoneRadius;
                if (r == uiLastMoveRow && c == uiLastMoveCol && lastPlaceAnimTimer < 1.f) {
                    float scale = 0.78f + 0.22f * lastPlaceAnimTimer;
                    radius *= scale;
                }
                drawStone(cx, cy, radius, cell, 255);
            }
        }
    }

    if (board.isValidPosition(uiLastMoveRow, uiLastMoveCol) &&
        !board.isEmpty(uiLastMoveRow, uiLastMoveCol) &&
        !(showDeadOverlay && game.isMarkedDead(uiLastMoveRow, uiLastMoveCol))) {
        StoneColor lastColor = board.getStone(uiLastMoveRow, uiLastMoveCol);
        float lx = boardOriginX + static_cast<float>(uiLastMoveCol) * cellSize;
        float ly = boardOriginY + static_cast<float>(uiLastMoveRow) * cellSize;

        sf::Color markerColor = (lastColor == StoneColor::BLACK) ? WoodPalette::GoldAccent : sf::Color(205, 42, 30);
        float dotR = std::max(2.5f, cellSize * 0.115f);
        sf::CircleShape centerDot(dotR, 20);
        centerDot.setOrigin(dotR, dotR);
        centerDot.setPosition(lx, ly);
        centerDot.setFillColor(markerColor);
        window.draw(centerDot);
    }

    if (showDeadOverlay) {
        std::vector<std::vector<StoneColor>> territoryMap = computeTerritoryMap();
        float sqSize = std::max(5.f, std::round(cellSize * 0.25f));
        for (int r = 0; r < n; ++r) {
            for (int c = 0; c < n; ++c) {
                StoneColor owner = territoryMap[r][c];
                if (owner == StoneColor::EMPTY || !board.isEmpty(r, c)) {
                    continue;
                }
                sf::RectangleShape terrSq(sf::Vector2f(sqSize, sqSize));
                terrSq.setOrigin(sqSize * 0.5f, sqSize * 0.5f);
                terrSq.setPosition(
                    boardOriginX + static_cast<float>(c) * cellSize,
                    boardOriginY + static_cast<float>(r) * cellSize);
                if (owner == StoneColor::BLACK) {
                    terrSq.setFillColor(sf::Color(24, 16, 8, 225));
                } else {
                    terrSq.setFillColor(sf::Color(248, 244, 234, 235));
                }
                window.draw(terrSq);
            }
        }
    }
}

void UI::renderSidePanel() {
    float uiScale = std::clamp(viewHeight / 800.f, 0.85f, 1.65f);

    sf::RectangleShape panelBg(sf::Vector2f(panelWidth, viewHeight));
    panelBg.setPosition(panelX, 0.f);
    panelBg.setFillColor(WoodPalette::SidePanelBg);
    window.draw(panelBg);

    sf::RectangleShape divider(sf::Vector2f(std::max(2.f, std::round(2.f * uiScale)), viewHeight));
    divider.setPosition(panelX, 0.f);
    divider.setFillColor(WoodPalette::SidePanelDivider);
    window.draw(divider);

    float pad = std::round(16.f * uiScale);
    float innerW = panelWidth - 2.f * pad;
    float x0 = panelX + pad;
    float curY = std::round(14.f * uiScale);
    float cardGap = std::round(10.f * uiScale);

    std::string modeLabel = "2 Players";
    if (game.getGameMode() == GameMode::PLAYER_VS_AI) {
        std::string playerColStr = (game.getAIColor() == StoneColor::BLACK) ? "White" : "Black";
        AIDifficulty diff = game.getAIDifficulty();
        std::string diffStr = (diff == AIDifficulty::EASY)
                                  ? "Easy"
                                  : ((diff == AIDifficulty::MEDIUM) ? "Medium" : "Hard");
        modeLabel = "vs AI (" + playerColStr + ", " + diffStr + ")";
    }
    std::string subHeader = std::to_string(game.getBoard().getSize()) + "x" +
                            std::to_string(game.getBoard().getSize()) + "  |  " + modeLabel;

    unsigned int headerSz = static_cast<unsigned int>(std::round(22.f * uiScale));
    unsigned int subHeaderSz = static_cast<unsigned int>(std::round(14.f * uiScale));
    float headerH = std::round(28.f * uiScale);
    float subHeaderH = std::round(22.f * uiScale);

    drawCenteredText("GO GAME", headerSz, {x0, curY, innerW, headerH}, WoodPalette::GoldAccent, true);
    curY += headerH;
    drawCenteredText(subHeader, subHeaderSz, {x0, curY, innerW, subHeaderH}, WoodPalette::MenuOptText, false);
    curY += subHeaderH + std::round(6.f * uiScale);

    float turnCardH = std::round(56.f * uiScale);
    sf::RectangleShape turnCard(sf::Vector2f(innerW, turnCardH));
    turnCard.setPosition(x0, curY);
    turnCard.setFillColor(WoodPalette::InfoCardBg);
    window.draw(turnCard);

    GamePhase phase = game.getPhase();
    StoneColor displayStoneColor = game.getCurrentTurn();
    std::string turnTitle;

    if (phase == GamePhase::GAME_OVER) {
        StoneColor winCol = game.getFinalScore().winner;
        displayStoneColor = (winCol == StoneColor::EMPTY) ? StoneColor::BLACK : winCol;
        if (winCol == StoneColor::BLACK) {
            turnTitle = "Winner: BLACK";
        } else if (winCol == StoneColor::WHITE) {
            turnTitle = "Winner: WHITE";
        } else {
            turnTitle = "Result: DRAW";
        }
    } else if (phase == GamePhase::SCORING) {
        Board::ScoreResult liveSc = game.calculateCurrentScore();
        displayStoneColor = (liveSc.winner == StoneColor::EMPTY) ? game.getCurrentTurn() : liveSc.winner;
        turnTitle = "Phase: SCORING";
    } else if (waitingForAI || game.isAITurn()) {
        turnTitle = (game.getAIColor() == StoneColor::BLACK)
                        ? "AI (Black) thinking..."
                        : "AI (White) thinking...";
    } else {
        turnTitle = (game.getCurrentTurn() == StoneColor::BLACK) ? "Turn: BLACK" : "Turn: WHITE";
    }

    drawStone(x0 + std::round(28.f * uiScale), curY + turnCardH * 0.5f, std::round(15.f * uiScale), displayStoneColor);

    int displayPasses = (phase == GamePhase::SCORING || phase == GamePhase::GAME_OVER) ? 2 : uiConsecutivePasses;
    std::string moveInfo = "Move #" + std::to_string(game.getMoveCount()) +
                           "   |   Passes: " + std::to_string(displayPasses) + "/2";

    if (fontLoaded) {
        unsigned int turnTitleSz = static_cast<unsigned int>(std::round(16.f * uiScale));
        unsigned int moveInfoSz = static_cast<unsigned int>(std::round(13.f * uiScale));
        float textLeft = std::round(x0 + 54.f * uiScale);

        sf::Text t1(turnTitle, font, turnTitleSz);
        t1.setStyle(sf::Text::Bold);
        t1.setFillColor(WoodPalette::GoldAccent);
        t1.setPosition(textLeft, std::round(curY + 8.f * uiScale));
        window.draw(t1);

        sf::Text t2(moveInfo, font, moveInfoSz);
        t2.setFillColor(WoodPalette::GameBtnText);
        t2.setPosition(textLeft, std::round(curY + 31.f * uiScale));
        window.draw(t2);
    }
    curY += turnCardH + cardGap;

    float capCardH = std::round(58.f * uiScale);
    sf::RectangleShape capCard(sf::Vector2f(innerW, capCardH));
    capCard.setPosition(x0, curY);
    capCard.setFillColor(WoodPalette::InfoCardBg);
    window.draw(capCard);

    float halfCard = innerW * 0.5f;
    float smallStoneR = std::round(10.f * uiScale);
    drawStone(x0 + std::round(20.f * uiScale), curY + capCardH * 0.5f, smallStoneR + 0.5f, StoneColor::BLACK);
    drawStone(x0 + halfCard + std::round(18.f * uiScale), curY + capCardH * 0.5f, smallStoneR - 0.5f, StoneColor::WHITE);

    if (fontLoaded) {
        unsigned int capSz = static_cast<unsigned int>(std::round(13.f * uiScale));
        sf::Text bCap("Black Captures: " + std::to_string(uiBlackCaptures), font, capSz);
        bCap.setFillColor(WoodPalette::GameBtnText);
        bCap.setPosition(std::round(x0 + 36.f * uiScale), std::round(curY + 10.f * uiScale));
        window.draw(bCap);

        std::ostringstream komiOss;
        komiOss << std::fixed << std::setprecision(1) << game.getKomi();
        sf::Text wCap("White Captures: " + std::to_string(uiWhiteCaptures) + "\nKomi: +" + komiOss.str(), font, capSz);
        wCap.setFillColor(WoodPalette::GameBtnText);
        wCap.setPosition(std::round(x0 + halfCard + 34.f * uiScale), std::round(curY + 10.f * uiScale));
        window.draw(wCap);
    }
    curY += capCardH + cardGap;

    float buttonsTopY = gameButtons.empty() ? (viewHeight - 220.f * uiScale) : gameButtons.front().bounds.top;
    float infoBoxH = std::max(72.f, buttonsTopY - curY - cardGap);
    statusBoxBounds = sf::FloatRect(x0, curY, innerW, infoBoxH);

    sf::RectangleShape statusBox(sf::Vector2f(innerW, infoBoxH));
    statusBox.setPosition(x0, curY);
    statusBox.setFillColor(WoodPalette::InfoCardBg);
    window.draw(statusBox);

    if (fontLoaded) {
        float textPadX = std::round(10.f * uiScale);
        float textY = curY + std::round(8.f * uiScale);
        unsigned int bodySz = static_cast<unsigned int>(std::round(13.f * uiScale));
        unsigned int smallSz = static_cast<unsigned int>(std::round(12.f * uiScale));
        float lineStep = std::round(17.5f * uiScale);

        if (phase == GamePhase::SCORING || phase == GamePhase::GAME_OVER) {
            const Board::ScoreResult sc = (phase == GamePhase::GAME_OVER)
                                              ? game.getFinalScore()
                                              : game.calculateCurrentScore();
            int blackDead = 0;
            int whiteDead = 0;
            countMarkedDeadStones(blackDead, whiteDead);

            std::ostringstream bLine, wLine, deadLine, winLine;
            bLine << std::fixed << std::setprecision(1)
                  << "Black: " << sc.blackStones << " live + " << sc.blackTerritory
                  << " terr = " << sc.blackTotal;
            wLine << std::fixed << std::setprecision(1)
                  << "White: " << sc.whiteStones << " + " << sc.whiteTerritory
                  << " + " << sc.komi << " = " << sc.whiteTotal;
            deadLine << "Dead removed: B " << blackDead
                     << "  |  W " << whiteDead;

            double margin = std::abs(sc.blackTotal - sc.whiteTotal);
            if (sc.winner == StoneColor::BLACK) {
                winLine << std::fixed << std::setprecision(1)
                        << ((phase == GamePhase::GAME_OVER) ? ">> BLACK WINS +" : ">> BLACK LEADS +")
                        << margin << " pts <<";
            } else if (sc.winner == StoneColor::WHITE) {
                winLine << std::fixed << std::setprecision(1)
                        << ((phase == GamePhase::GAME_OVER) ? ">> WHITE WINS +" : ">> WHITE LEADS +")
                        << margin << " pts <<";
            } else {
                winLine << ">> TIED SCORE <<";
            }

            std::string footerNote;
            if (phase == GamePhase::SCORING) {
                footerNote = statusIsWarning
                                 ? statusMessage
                                 : "(Click stone: Dead/Alive | Confirm: Finish)";
            } else {
                footerNote = statusIsWarning
                                 ? statusMessage
                                 : (showVictoryBanner ? "(Inspect Board to view final board)"
                                                      : "(Click Status Box to reopen Banner)");
            }

            std::vector<std::string> scoreLines = {
                (phase == GamePhase::GAME_OVER) ? "CHINESE RULES FINAL SCORE" : "SCORING - MARK DEAD STONES",
                bLine.str(),
                wLine.str(),
                deadLine.str(),
                winLine.str(),
                footerNote
            };

            for (std::size_t i = 0; i < scoreLines.size(); ++i) {
                if (textY + lineStep > curY + infoBoxH) break;
                bool isEmph = (i == 0 || i == 4);
                sf::Text lineTxt(scoreLines[i], font, isEmph ? bodySz : smallSz);
                if (isEmph) lineTxt.setStyle(sf::Text::Bold);
                if (i == 0 || i == 4) {
                    lineTxt.setFillColor(WoodPalette::GoldAccent);
                } else if (i == 5) {
                    lineTxt.setFillColor(statusIsWarning ? sf::Color(245, 148, 112) : sf::Color(200, 170, 118));
                } else {
                    lineTxt.setFillColor(WoodPalette::GameBtnText);
                }
                lineTxt.setPosition(std::round(x0 + textPadX), std::round(textY));
                window.draw(lineTxt);
                textY += lineStep;
            }
        } else {
            std::vector<std::string> wrapped = wrapTextToWidth(statusMessage, bodySz, innerW - 2.f * textPadX);
            for (const auto& ln : wrapped) {
                if (textY + lineStep > curY + infoBoxH) break;
                sf::Text lineTxt(ln, font, bodySz);
                lineTxt.setFillColor(
                    statusIsWarning ? sf::Color(245, 148, 112) : WoodPalette::GameBtnText);
                lineTxt.setPosition(std::round(x0 + textPadX), std::round(textY));
                window.draw(lineTxt);
                textY += lineStep;
            }

            if (!uiMoveHistory.empty() && textY + lineStep * 1.5f < curY + infoBoxH) {
                textY += std::round(6.f * uiScale);
                sf::Text hTitle("Recent moves:", font, smallSz);
                hTitle.setStyle(sf::Text::Bold);
                hTitle.setFillColor(WoodPalette::GoldAccent);
                hTitle.setPosition(std::round(x0 + textPadX), std::round(textY));
                window.draw(hTitle);
                textY += std::round(16.f * uiScale);

                float itemStep = std::round(15.5f * uiScale);
                int maxItems = std::max(1, static_cast<int>((curY + infoBoxH - textY - 4.f) / itemStep));
                int startIdx = std::max(0, static_cast<int>(uiMoveHistory.size()) - maxItems);
                for (int i = startIdx; i < static_cast<int>(uiMoveHistory.size()); ++i) {
                    sf::Text hItem(uiMoveHistory[static_cast<std::size_t>(i)], font, smallSz);
                    hItem.setFillColor(WoodPalette::MenuOptText);
                    hItem.setPosition(std::round(x0 + textPadX + 2.f), std::round(textY));
                    window.draw(hItem);
                    textY += itemStep;
                }
            }
        }
    }

    for (const auto& btn : gameButtons) {
        drawButton(btn);
    }

    unsigned int hintSz = static_cast<unsigned int>(std::clamp(11.f * uiScale, 11.f, 18.f));
    float hintBoxH = std::round(22.f * uiScale);
    std::string footerHint = game.isAwaitingScoreConfirmation()
                                 ? "Enter: Confirm Score | Space: Resume | Z: Undo"
                                 : "F11: Fullscreen | P: Pass | Z/Y: Undo/Redo";
    drawCenteredText(
        footerHint,
        hintSz,
        {x0, viewHeight - hintBoxH - 4.f, innerW, hintBoxH},
        sf::Color(168, 145, 115),
        false);
}

void UI::renderVictoryBanner() {
    sf::RectangleShape backdrop(sf::Vector2f(viewWidth, viewHeight));
    backdrop.setFillColor(sf::Color(20, 12, 5, 145));
    window.draw(backdrop);

    float bannerW = std::clamp(viewWidth * 0.48f, 430.f, 840.f);
    float bannerH = std::clamp(viewHeight * 0.46f, 300.f, 560.f);
    float bannerX = std::round((viewWidth - bannerW) * 0.5f);
    float bannerY = std::round((viewHeight - bannerH) * 0.5f);
    float bScale = bannerH / 330.f;

    sf::RectangleShape plaque(sf::Vector2f(bannerW, bannerH));
    plaque.setPosition(bannerX, bannerY);
    plaque.setFillColor(WoodPalette::MenuBg);
    window.draw(plaque);

    const Board::ScoreResult& sc = game.getFinalScore();
    int blackDead = 0;
    int whiteDead = 0;
    countMarkedDeadStones(blackDead, whiteDead);

    double margin = std::abs(sc.blackTotal - sc.whiteTotal);
    std::ostringstream headlineOss;
    if (sc.winner == StoneColor::BLACK) {
        headlineOss << std::fixed << std::setprecision(1) << "BLACK WINS BY " << margin << " POINTS!";
    } else if (sc.winner == StoneColor::WHITE) {
        headlineOss << std::fixed << std::setprecision(1) << "WHITE WINS BY " << margin << " POINTS!";
    } else {
        headlineOss << "DRAW GAME!";
    }

    unsigned int subTitleSz = static_cast<unsigned int>(std::clamp(15.f * bScale, 14.f, 24.f));
    unsigned int winTitleSz = static_cast<unsigned int>(std::clamp(23.f * bScale, 20.f, 38.f));

    drawCenteredText(
        "GAME OVER  -  CHINESE RULES SCORING",
        subTitleSz,
        {bannerX, bannerY + bannerH * 0.05f, bannerW, bannerH * 0.08f},
        WoodPalette::MenuOptText,
        true);

    float medalStoneR = std::clamp(bannerH * 0.052f, 16.f, 28.f);
    float pad = std::round(bannerW * 0.05f);
    StoneColor leftMedal = (sc.winner == StoneColor::EMPTY) ? StoneColor::BLACK : sc.winner;
    StoneColor rightMedal = (sc.winner == StoneColor::EMPTY) ? StoneColor::WHITE : sc.winner;
    drawStone(bannerX + pad + medalStoneR + 8.f, bannerY + bannerH * 0.20f, medalStoneR, leftMedal);
    drawStone(bannerX + bannerW - pad - medalStoneR - 8.f, bannerY + bannerH * 0.20f, medalStoneR, rightMedal);

    drawCenteredText(
        headlineOss.str(),
        winTitleSz,
        {bannerX + pad + medalStoneR * 2.5f, bannerY + bannerH * 0.145f, bannerW - 2.f * (pad + medalStoneR * 2.5f), bannerH * 0.11f},
        WoodPalette::GoldAccent,
        true);

    float scoreBoxX = bannerX + pad;
    float scoreBoxY = std::round(bannerY + bannerH * 0.30f);
    float scoreBoxW = bannerW - 2.f * pad;
    float btnAreaTop = bannerButtons.empty() ? (bannerY + bannerH - 70.f) : bannerButtons.front().bounds.top;
    float scoreBoxH = std::max(90.f, btnAreaTop - scoreBoxY - std::round(16.f * bScale));

    sf::RectangleShape scorePanel(sf::Vector2f(scoreBoxW, scoreBoxH));
    scorePanel.setPosition(scoreBoxX, scoreBoxY);
    scorePanel.setFillColor(WoodPalette::DarkRecessBg);
    window.draw(scorePanel);

    std::ostringstream bDetail, wDetail, deadDetail;
    bDetail << std::fixed << std::setprecision(1)
            << "Black :   " << sc.blackStones << " Stones  +  " << sc.blackTerritory
            << " Territory   =   " << sc.blackTotal << " pts";
    wDetail << std::fixed << std::setprecision(1)
            << "White :   " << sc.whiteStones << " Stones  +  " << sc.whiteTerritory
            << " Terr  +  " << sc.komi << " Komi   =   " << sc.whiteTotal << " pts";
    deadDetail << "Dead Stones Removed :   Black " << blackDead
               << "   |   White " << whiteDead;

    unsigned int rowSz = static_cast<unsigned int>(std::clamp(14.f * bScale, 13.f, 22.f));
    unsigned int deadSz = static_cast<unsigned int>(std::clamp(13.f * bScale, 12.f, 20.f));
    float rowH = scoreBoxH / 3.f;

    drawCenteredText(bDetail.str(), rowSz, {scoreBoxX + 10.f, scoreBoxY + 2.f, scoreBoxW - 20.f, rowH},
                     sc.winner == StoneColor::BLACK ? WoodPalette::GoldAccent : WoodPalette::GameBtnText,
                     sc.winner == StoneColor::BLACK);
    drawCenteredText(wDetail.str(), rowSz, {scoreBoxX + 10.f, scoreBoxY + rowH, scoreBoxW - 20.f, rowH},
                     sc.winner == StoneColor::WHITE ? WoodPalette::GoldAccent : WoodPalette::GameBtnText,
                     sc.winner == StoneColor::WHITE);
    drawCenteredText(deadDetail.str(), deadSz, {scoreBoxX + 10.f, scoreBoxY + 2.f * rowH - 2.f, scoreBoxW - 20.f, rowH},
                     WoodPalette::MenuOptText, false);

    for (const auto& bBtn : bannerButtons) {
        drawButton(bBtn);
    }
}

void UI::drawStoneToTarget(
    sf::RenderTarget& target,
    float centerX,
    float centerY,
    float radius,
    StoneColor color,
    sf::Uint8 alpha) {

    if (radius <= 1.f || color == StoneColor::EMPTY) {
        return;
    }

    sf::CircleShape body(radius, 36);
    body.setOrigin(radius, radius);
    body.setPosition(centerX, centerY);
    if (color == StoneColor::BLACK) {
        body.setFillColor(sf::Color(28, 25, 22, alpha));
    } else {
        body.setFillColor(sf::Color(246, 242, 234, alpha));
    }
    target.draw(body);
}

void UI::drawStone(
    float centerX,
    float centerY,
    float radius,
    StoneColor color,
    sf::Uint8 alpha) {
    drawStoneToTarget(window, centerX, centerY, radius, color, alpha);
}

void UI::drawButton(const UIButton& btn) {
    sf::RectangleShape rect(sf::Vector2f(btn.bounds.width, btn.bounds.height));
    rect.setPosition(std::round(btn.bounds.left), std::round(btn.bounds.top));

    sf::Vector2f liveMouse = window.hasFocus()
        ? window.mapPixelToCoords(sf::Mouse::getPosition(window))
        : mouseWorldPos;
    bool hovered = btn.enabled && rect.getGlobalBounds().contains(liveMouse);

    sf::Color fill;
    sf::Color textCol;
    bool boldText = false;

    if (!btn.enabled) {
        fill = WoodPalette::GameBtnDisabledBg;
        textCol = WoodPalette::GameBtnDisabledText;
    } else if (btn.kind == ButtonKind::MENU_START) {
        fill = hovered ? WoodPalette::StartBtnHoverBg : WoodPalette::StartBtnBg;
        textCol = hovered ? sf::Color(255, 240, 192) : sf::Color(255, 248, 232);
        boldText = true;
    } else if (btn.kind == ButtonKind::MENU_SECONDARY) {
        fill = hovered ? WoodPalette::MenuSecHoverBg : WoodPalette::MenuSecBtnBg;
        textCol = hovered ? sf::Color(255, 240, 195) : sf::Color(246, 236, 220);
        boldText = true;
    } else if (btn.kind == ButtonKind::MENU_OPTION) {
        if (btn.selected || hovered) {
            fill = (btn.selected && hovered) ? sf::Color(128, 84, 40) : WoodPalette::MenuOptActiveBg;
            textCol = sf::Color(255, 244, 210);
            boldText = btn.selected;
        } else {
            fill = WoodPalette::MenuOptBg;
            textCol = WoodPalette::MenuOptText;
        }
    } else {
        if (btn.selected || hovered) {
            fill = hovered ? WoodPalette::GameBtnHoverBg : WoodPalette::MenuOptActiveBg;
            textCol = sf::Color(255, 244, 212);
            boldText = btn.selected;
        } else {
            fill = WoodPalette::GameBtnBg;
            textCol = WoodPalette::GameBtnText;
        }
    }

    rect.setFillColor(fill);
    window.draw(rect);

    unsigned int charSz = static_cast<unsigned int>(std::clamp(btn.bounds.height * 0.39f, 12.f, 28.f));
    drawCenteredText(btn.label, charSz, btn.bounds, textCol, boldText);
}

void UI::drawCenteredText(
    const std::string& str,
    unsigned int charSize,
    const sf::FloatRect& box,
    const sf::Color& color,
    bool bold) {

    if (!fontLoaded || str.empty()) {
        return;
    }

    sf::Text text(str, font, charSize);
    if (bold) {
        text.setStyle(sf::Text::Bold);
    }
    text.setFillColor(color);

    sf::FloatRect local = text.getLocalBounds();
    float tx = box.left + (box.width - local.width) * 0.5f - local.left;
    float ty = box.top + (box.height - local.height) * 0.5f - local.top;
    text.setPosition(std::round(tx), std::round(ty));
    window.draw(text);
}

std::vector<std::string> UI::wrapTextToWidth(
    const std::string& text,
    unsigned int charSize,
    float maxWidth) const {

    std::vector<std::string> lines;
    if (!fontLoaded || text.empty()) {
        return lines;
    }

    std::istringstream wordsStream(text);
    std::string word;
    std::string currentLine;

    while (wordsStream >> word) {
        std::string candidate = currentLine.empty() ? word : (currentLine + " " + word);
        sf::Text measure(candidate, font, charSize);
        if (measure.getLocalBounds().width <= maxWidth || currentLine.empty()) {
            currentLine = candidate;
        } else {
            lines.push_back(currentLine);
            currentLine = word;
        }
    }
    if (!currentLine.empty()) {
        lines.push_back(currentLine);
    }
    return lines;
}

std::string UI::getSoundThemeName() const {
    return (soundThemeIndex == 0) ? "Wood" : "Jade";
}
