@echo off
g++ -std=c++17 -O2 -DENABLE_SFML_AUDIO src/main.cpp src/Game.cpp src/Board.cpp src/AI.cpp src/UI.cpp -Iinclude -IC:/SFML/include -LC:/SFML/lib -lsfml-graphics -lsfml-window -lsfml-system -lsfml-audio -o GoGame.exe
if %errorlevel% equ 0 (
    GoGame.exe
)
