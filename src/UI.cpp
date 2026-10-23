#include "UI.h"
#include <cmath>
#include <vector>
#include <string>
using namespace std;

UI::UI(int windowWidth, int windowHeight)
    : width(windowWidth),
      height(windowHeight),
      margin(50.0f),
      cellSize(36.0f),
      hoverRow(-1),
      hoverCol(-1),
      window(sf::VideoMode(windowWidth, windowHeight), "CS160 - Go Game (Week 1 Prototype)", sf::Style::Titlebar | sf::Style::Close),
      fontLoaded(false)
{
    window.setFramerateLimit(60);
    const vector<string> fontPaths = {
        "assets/arial.ttf",
        "C:/Windows/Fonts/arial.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/System/Library/Fonts/Supplemental/Arial.ttf"};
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
        cellSize = (height - 2.0f * margin) / static_cast<float>(boardSize - 1);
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

    while (window.pollEvent(event))
    {
        if (event.type == sf::Event::Closed)
        {
            window.close();
        }
        else if (event.type == sf::Event::KeyPressed)
        {
            if (event.key.code == sf::Keyboard::R)
            {
                game.resetGame();
            }
            else if (event.key.code == sf::Keyboard::Escape)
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

    int col = static_cast<int>(round(relX / cellSize));
    int row = static_cast<int>(round(relY / cellSize));

    if (row < 0 || row >= boardSize || col < 0 || col >= boardSize)
    {
        return false;
    }

    sf::Vector2f intersectionPos = boardIndexToPixel(row, col);
    float dx = static_cast<float>(mouseX) - intersectionPos.x;
    float dy = static_cast<float>(mouseY) - intersectionPos.y;
    float distance = sqrt(dx * dx + dy * dy);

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
    boardRect.setPosition(margin - 30.0f, margin - 30.0f);
    boardRect.setFillColor(sf::Color(220, 179, 92));
    boardRect.setOutlineThickness(3.0f);
    boardRect.setOutlineColor(sf::Color(90, 60, 25));
    window.draw(boardRect);
    for (int i = 0; i < boardSize; ++i)
    {
        sf::RectangleShape hLine(sf::Vector2f(gridSpan, 1.5f));
        hLine.setPosition(margin, margin + i * cellSize);
        hLine.setFillColor(sf::Color(40, 30, 20));
        window.draw(hLine);

        sf::RectangleShape vLine(sf::Vector2f(1.5f, gridSpan));
        vLine.setPosition(margin + i * cellSize, margin);
        vLine.setFillColor(sf::Color(40, 30, 20));
        window.draw(vLine);
    }
}

void UI::drawStarPoints(int boardSize)
{
    vector<int> starIndices;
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
    float panelX = height + 10.0f;
    float panelY = margin - 30.0f;
    float panelW = width - panelX - 30.0f;
    float panelH = height - 2.0f * (margin - 30.0f);

    sf::RectangleShape panel(sf::Vector2f(panelW, panelH));
    panel.setPosition(panelX, panelY);
    panel.setFillColor(sf::Color(50, 56, 66));
    panel.setOutlineThickness(2.0f);
    panel.setOutlineColor(sf::Color(100, 110, 125));
    window.draw(panel);
    float indicatorRadius = 26.0f;
    sf::CircleShape turnStone(indicatorRadius);
    turnStone.setOrigin(indicatorRadius, indicatorRadius);
    turnStone.setPosition(panelX + panelW / 2.0f, panelY + 95.0f);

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

    if (fontLoaded)
    {
        sf::Text titleText("GO GAME - 2P MODE", font, 20);
        titleText.setFillColor(sf::Color(220, 179, 92));
        titleText.setPosition(panelX + 20.0f, panelY + 20.0f);
        window.draw(titleText);

        sf::Text turnText(game.getCurrentTurnString(), font, 16);
        turnText.setFillColor(sf::Color::White);
        turnText.setPosition(panelX + 20.0f, panelY + 145.0f);
        window.draw(turnText);

        sf::Text movesText("Moves played: " + to_string(game.getMoveCount()), font, 15);
        movesText.setFillColor(sf::Color(200, 205, 215));
        movesText.setPosition(panelX + 20.0f, panelY + 190.0f);
        window.draw(movesText);

        sf::Text helpText("Controls (Week 1):\n- Left Click: Place stone\n- Press [R]: Reset board\n- Press [Esc]: Exit", font, 14);
        helpText.setFillColor(sf::Color(170, 180, 195));
        helpText.setPosition(panelX + 20.0f, panelY + 250.0f);
        window.draw(helpText);
    }
}