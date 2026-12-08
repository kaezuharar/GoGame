#include "UI.h"

#include <algorithm>
#include <cmath>
#include <iostream>

UI::UI(Game& gameRef)
    : game(gameRef),
      currentScreen(ScreenState::IN_GAME),
      isFullscreen(false),
      windowedWidth(1160),
      windowedHeight(800),
      viewWidth(1160.f),
      viewHeight(800.f),
      boardOriginX(80.f),
      boardOriginY(80.f),
      cellSize(34.f),
      currentThemeIndex(0),
      mouseWorldPos(-1000.f, -1000.f),
      hoverRow(-1),
      hoverCol(-1),
      cachedHoverRow(-2),
      cachedHoverCol(-2),
      cachedHoverMoveCount(-1),
      cachedHoverTurn(StoneColor::EMPTY),
      cachedHoverValid(false),
      fontLoaded(false) {

    initDefaultWindowSize();
    detectProjectRoot();
    initThemes();
    loadFontWithFallback();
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

void UI::invalidateHoverCache() {
    cachedHoverRow = -2;
    cachedHoverCol = -2;
    cachedHoverMoveCount = -1;
    cachedHoverTurn = StoneColor::EMPTY;
    cachedHoverValid = false;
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

void UI::recalculateLayout(float newWidth, float newHeight) {
    viewWidth = std::max(640.f, newWidth);
    viewHeight = std::max(520.f, newHeight);

    float availW = viewWidth;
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
}

void UI::run() {
    while (window.isOpen()) {
        processEvents();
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
    }
}

void UI::handleMouseMoved(int pixelX, int pixelY) {
    mouseWorldPos = window.mapPixelToCoords(sf::Vector2i(pixelX, pixelY));
    if (currentScreen == ScreenState::IN_GAME) {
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

    if (currentScreen == ScreenState::IN_GAME && game.getPhase() == GamePhase::PLAYING) {
        int r = -1;
        int c = -1;
        if (worldPosToBoardCoord(mouseWorldPos.x, mouseWorldPos.y, r, c)) {
            if (game.makeMove(r, c)) {
                invalidateHoverCache();
            }
        }
    }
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
    if (currentScreen == ScreenState::IN_GAME) {
        renderInGame();
    }
    window.display();
}

void UI::renderInGame() {
    renderBoard();
}

void UI::renderBoard() {
    const Board& board = game.getBoard();
    int n = board.getSize();
    const BoardTheme& theme = themes[currentThemeIndex];
    GamePhase phase = game.getPhase();

    sf::RectangleShape fullBoardBg(sf::Vector2f(viewWidth, viewHeight));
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

    if (phase == GamePhase::PLAYING && board.isValidPosition(hoverRow, hoverCol)) {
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
    for (int r = 0; r < n; ++r) {
        for (int c = 0; c < n; ++c) {
            StoneColor cell = board.getStone(r, c);
            if (cell == StoneColor::EMPTY) {
                continue;
            }
            float cx = boardOriginX + static_cast<float>(c) * cellSize;
            float cy = boardOriginY + static_cast<float>(r) * cellSize;
            drawStone(cx, cy, baseStoneRadius, cell, 255);
        }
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
