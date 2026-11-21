#include "UI.h"
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace
{
    constexpr float PANEL_MIN_WIDTH = 240.0f;

    // Tính vị trí và kích thước của Panel bên phải
    sf::FloatRect getPanelRect(int windowWidth, int windowHeight, float margin)
    {
        float boardMaxSpan = std::min(
            static_cast<float>(windowHeight) - 2.0f * margin,
            static_cast<float>(windowWidth) - PANEL_MIN_WIDTH - 2.0f * margin - 20.0f);

        float panelX = margin + boardMaxSpan + 45.0f;
        float panelY = margin - 30.0f;
        float panelW = std::max(180.0f, static_cast<float>(windowWidth) - panelX - 20.0f);
        float panelH = static_cast<float>(windowHeight) - 2.0f * (margin - 30.0f);

        return sf::FloatRect(panelX, panelY, panelW, panelH);
    }

    // Tính vùng nút Reset nằm ở dưới bảng điều khiển
    sf::FloatRect getResetButtonRect(int windowWidth, int windowHeight, float margin)
    {
        sf::FloatRect panel = getPanelRect(windowWidth, windowHeight, margin);
        float btnW = panel.width - 40.0f;
        float btnH = 44.0f;
        float btnX = panel.left + 20.0f;
        float btnY = panel.top + panel.height - btnH - 25.0f;

        return sf::FloatRect(btnX, btnY, btnW, btnH);
    }
}

UI::UI(int windowWidth, int windowHeight)
    : width(windowWidth),
      height(windowHeight),
      margin(50.0f),
      cellSize(36.0f),
      hoverRow(-1),
      hoverCol(-1),
      window(sf::VideoMode(windowWidth, windowHeight), "Go Game", sf::Style::Titlebar | sf::Style::Close),
      fontLoaded(false)
{
    window.setFramerateLimit(60);

    const std::vector<std::string> fontPaths = {"assets/arial.ttf"};
    for (const auto &path : fontPaths)
    {
        if (font.loadFromFile(path))
        {
            fontLoaded = true;
            break;
        }
    }
}

void UI::run(Game &game)
{
    int boardSize = game.getBoard().getSize();
    if (boardSize > 1)
    {
        float availableSpan = std::min(
            static_cast<float>(height) - 2.0f * margin,
            static_cast<float>(width) - PANEL_MIN_WIDTH - 2.0f * margin - 20.0f);
        // Làm tròn thành số nguyên pixel để mọi ô có khoảng cách pixel bằng nhau tuyệt đối
        cellSize = std::floor(availableSpan / static_cast<float>(boardSize - 1));
    }
    while (window.isOpen())
    {
        processEvents(game);
        render(game);
    }
}

void UI::processEvents(Game &game)
{
    sf::Event event;
    int boardSize = game.getBoard().getSize();
    sf::FloatRect resetBtnRect = getResetButtonRect(width, height, margin);

    while (window.pollEvent(event))
    {
        if (event.type == sf::Event::Closed)
        {
            window.close();
        }
        else if (event.type == sf::Event::KeyPressed)
        {
            if (event.key.code == sf::Keyboard::Escape)
            {
                window.close();
            }
        }
        else if (event.type == sf::Event::MouseMoved)
        {
            int r = -1, c = -1;
            if (pixelToBoardIndex(event.mouseMove.x, event.mouseMove.y, boardSize, r, c))
            {
                hoverRow = r;
                hoverCol = c;
            }
            else
            {
                hoverRow = -1;
                hoverCol = -1;
            }
        }
        else if (event.type == sf::Event::MouseButtonPressed)
        {
            if (event.mouseButton.button == sf::Mouse::Left)
            {
                sf::Vector2f clickPos(
                    static_cast<float>(event.mouseButton.x),
                    static_cast<float>(event.mouseButton.y));

                // Kiểm tra nếu người chơi bấm vào nút Reset
                if (resetBtnRect.contains(clickPos))
                {
                    game.resetGame();
                    hoverRow = -1;
                    hoverCol = -1;
                    continue;
                }

                // Kiểm tra đánh cờ trên bàn
                int r = -1, c = -1;
                if (pixelToBoardIndex(event.mouseButton.x, event.mouseButton.y, boardSize, r, c))
                {
                    game.makeMove(r, c);
                }
            }
        }
    }
}

bool UI::pixelToBoardIndex(int mouseX, int mouseY, int boardSize, int &outRow, int &outCol) const
{
    float relX = static_cast<float>(mouseX) - margin;
    float relY = static_cast<float>(mouseY) - margin;

    int col = static_cast<int>(std::round(relX / cellSize));
    int row = static_cast<int>(std::round(relY / cellSize));

    if (row < 0 || row >= boardSize || col < 0 || col >= boardSize)
    {
        return false;
    }

    sf::Vector2f intersectionPos = boardIndexToPixel(row, col);
    float dx = static_cast<float>(mouseX) - intersectionPos.x;
    float dy = static_cast<float>(mouseY) - intersectionPos.y;
    float distance = std::sqrt(dx * dx + dy * dy);

    if (distance <= cellSize * 0.42f)
    {
        outRow = row;
        outCol = col;
        return true;
    }
    return false;
}

sf::Vector2f UI::boardIndexToPixel(int row, int col) const
{
    return sf::Vector2f(margin + col * cellSize, margin + row * cellSize);
}

void UI::render(const Game &game)
{
    window.clear(sf::Color(35, 39, 46));

    int boardSize = game.getBoard().getSize();
    drawBoardGrid(boardSize);
    drawStarPoints(boardSize);
    drawStones(game.getBoard());
    drawHoverPreview(game);
    drawTurnIndicatorPanel(game);

    window.display();
}

void UI::drawBoardGrid(int boardSize)
{
    float gridSpan = cellSize * static_cast<float>(boardSize - 1);
    sf::RectangleShape boardRect(sf::Vector2f(gridSpan + 60.0f, gridSpan + 60.0f));
    boardRect.setPosition(std::round(margin - 30.0f), std::round(margin - 30.0f));
    boardRect.setFillColor(sf::Color(220, 179, 92));
    boardRect.setOutlineThickness(3.0f);
    boardRect.setOutlineColor(sf::Color(90, 60, 25));
    window.draw(boardRect);
    // Dùng số nguyên pixel (1.0f cho nét mảnh đều, hoặc 2.0f cho nét đậm đều)
    const float lineThickness = 1.0f;
    for (int i = 0; i < boardSize; ++i)
    {
        float offset = std::round(margin + i * cellSize);
        sf::RectangleShape hLine(sf::Vector2f(gridSpan + lineThickness, lineThickness));
        hLine.setPosition(std::round(margin), offset);
        hLine.setFillColor(sf::Color(40, 30, 20));
        window.draw(hLine);
        sf::RectangleShape vLine(sf::Vector2f(lineThickness, gridSpan + lineThickness));
        vLine.setPosition(offset, std::round(margin));
        vLine.setFillColor(sf::Color(40, 30, 20));
        window.draw(vLine);
    }
}

void UI::drawStarPoints(int boardSize)
{
    std::vector<int> starIndices;
    if (boardSize == 19)
    {
        starIndices = {3, 9, 15};
    }
    else if (boardSize == 13)
    {
        starIndices = {3, 6, 9};
    }
    else if (boardSize == 9)
    {
        starIndices = {2, 4, 6};
    }

    float radius = 3.5f;
    for (int r : starIndices)
    {
        for (int c : starIndices)
        {
            sf::CircleShape star(radius);
            star.setOrigin(radius, radius);
            star.setPosition(boardIndexToPixel(r, c));
            star.setFillColor(sf::Color(40, 30, 20));
            window.draw(star);
        }
    }
}

void UI::drawStones(const Board &board)
{
    int boardSize = board.getSize();
    float stoneRadius = cellSize * 0.44f;

    for (int r = 0; r < boardSize; ++r)
    {
        for (int c = 0; c < boardSize; ++c)
        {
            StoneColor color = board.getStone(r, c);
            if (color == StoneColor::EMPTY)
                continue;

            sf::CircleShape stone(stoneRadius);
            stone.setOrigin(stoneRadius, stoneRadius);
            stone.setPosition(boardIndexToPixel(r, c));

            if (color == StoneColor::BLACK)
            {
                stone.setFillColor(sf::Color(25, 25, 25));
                stone.setOutlineThickness(1.5f);
                stone.setOutlineColor(sf::Color(80, 80, 80));
            }
            else
            {
                stone.setFillColor(sf::Color(245, 245, 245));
                stone.setOutlineThickness(1.5f);
                stone.setOutlineColor(sf::Color(160, 160, 160));
            }
            window.draw(stone);
        }
    }
}

void UI::drawHoverPreview(const Game &game)
{
    if (hoverRow < 0 || hoverCol < 0)
        return;
    if (!game.getBoard().isEmpty(hoverRow, hoverCol))
        return;

    float stoneRadius = cellSize * 0.42f;
    sf::CircleShape preview(stoneRadius);
    preview.setOrigin(stoneRadius, stoneRadius);
    preview.setPosition(boardIndexToPixel(hoverRow, hoverCol));

    if (game.getCurrentTurn() == StoneColor::BLACK)
    {
        preview.setFillColor(sf::Color(25, 25, 25, 110));
    }
    else
    {
        preview.setFillColor(sf::Color(245, 245, 245, 140));
    }
    window.draw(preview);
}

void UI::drawTurnIndicatorPanel(const Game &game)
{
    sf::FloatRect panelBounds = getPanelRect(width, height, margin);
    float panelX = panelBounds.left;
    float panelY = panelBounds.top;
    float panelW = panelBounds.width;
    float panelH = panelBounds.height;

    sf::RectangleShape panel(sf::Vector2f(panelW, panelH));
    panel.setPosition(panelX, panelY);
    panel.setFillColor(sf::Color(50, 56, 66));
    panel.setOutlineThickness(2.0f);
    panel.setOutlineColor(sf::Color(100, 110, 125));
    window.draw(panel);

    // Sử dụng currentY cộng dồn động để các hàng không bao giờ chồng lên nhau
    float currentY = panelY + 20.0f;

    if (fontLoaded)
    {
        sf::Text titleText("GO GAME - 2P MODE", font, 18);
        titleText.setFillColor(sf::Color(220, 179, 92));
        titleText.setPosition(panelX + 20.0f, currentY);
        window.draw(titleText);

        currentY += titleText.getLocalBounds().height + 28.0f;
    }
    else
    {
        currentY += 40.0f;
    }

    // Quân cờ hiển thị lượt đi hiện tại
    float indicatorRadius = 24.0f;
    sf::CircleShape turnStone(indicatorRadius);
    turnStone.setOrigin(indicatorRadius, indicatorRadius);
    turnStone.setPosition(panelX + panelW / 2.0f, currentY + indicatorRadius);

    if (game.getCurrentTurn() == StoneColor::BLACK)
    {
        turnStone.setFillColor(sf::Color(20, 20, 20));
        turnStone.setOutlineThickness(3.0f);
        turnStone.setOutlineColor(sf::Color(220, 179, 92));
    }
    else
    {
        turnStone.setFillColor(sf::Color(245, 245, 245));
        turnStone.setOutlineThickness(3.0f);
        turnStone.setOutlineColor(sf::Color(220, 179, 92));
    }
    window.draw(turnStone);

    currentY += indicatorRadius * 2.0f + 22.0f;

    if (fontLoaded)
    {
        sf::Text turnText(game.getCurrentTurnString(), font, 16);
        turnText.setFillColor(sf::Color::White);
        turnText.setLineSpacing(1.25f);
        turnText.setPosition(panelX + 20.0f, currentY);
        window.draw(turnText);

        currentY += turnText.getLocalBounds().height + 22.0f;

        sf::Text movesText("Moves played: " + std::to_string(game.getMoveCount()), font, 15);
        movesText.setFillColor(sf::Color(200, 205, 215));
        movesText.setPosition(panelX + 20.0f, currentY);
        window.draw(movesText);

        currentY += movesText.getLocalBounds().height + 30.0f;

        sf::Text helpText(
            "Controls:\n"
            "- Left Click: Place stone\n"
            "- Reset Button: New game\n"
            "- Press [Esc]: Exit",
            font, 14);
        helpText.setFillColor(sf::Color(170, 180, 195));
        helpText.setLineSpacing(1.35f);
        helpText.setPosition(panelX + 20.0f, currentY);
        window.draw(helpText);
    }

    // Vẽ nút Reset Board
    sf::FloatRect btnBounds = getResetButtonRect(width, height, margin);
    sf::Vector2i mousePixel = sf::Mouse::getPosition(window);
    bool isHoveringReset = btnBounds.contains(
        static_cast<float>(mousePixel.x),
        static_cast<float>(mousePixel.y));

    sf::RectangleShape resetBtn(sf::Vector2f(btnBounds.width, btnBounds.height));
    resetBtn.setPosition(btnBounds.left, btnBounds.top);
    resetBtn.setFillColor(isHoveringReset ? sf::Color(205, 95, 75) : sf::Color(175, 70, 55));
    resetBtn.setOutlineThickness(2.0f);
    resetBtn.setOutlineColor(isHoveringReset ? sf::Color(245, 215, 150) : sf::Color(220, 179, 92));
    window.draw(resetBtn);

    if (fontLoaded)
    {
        sf::Text btnText("RESET BOARD", font, 15);
        btnText.setFillColor(sf::Color::White);
        sf::FloatRect textRect = btnText.getLocalBounds();
        btnText.setOrigin(
            textRect.left + textRect.width / 2.0f,
            textRect.top + textRect.height / 2.0f);
        btnText.setPosition(
            btnBounds.left + btnBounds.width / 2.0f,
            btnBounds.top + btnBounds.height / 2.0f);
        window.draw(btnText);
    }
}