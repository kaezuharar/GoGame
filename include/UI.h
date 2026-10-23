#ifndef UI_H
#define UI_H

#include <SFML/Graphics.hpp>
#include "Game.h"

class UI
{
public:
    UI(int windowWidth = 1000, int windowHeight = 760);

    // Vòng lặp giao diện chính
    void run(Game &game);

private:
    int width;
    int height;
    float margin;
    float cellSize;
    int hoverRow;
    int hoverCol;

    sf::RenderWindow window;
    sf::Font font;
    bool fontLoaded;

    void processEvents(Game &game);

    bool pixelToBoardIndex(int mouseX, int mouseY, int boardSize, int &outRow, int &outCol) const;

    sf::Vector2f boardIndexToPixel(int row, int col) const;

    void render(const Game &game);
    void drawBoardGrid(int boardSize);
    void drawStarPoints(int boardSize);
    void drawStones(const Board &board);
    void drawHoverPreview(const Game &game);
    void drawTurnIndicatorPanel(const Game &game);
};

#endif