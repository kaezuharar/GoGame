#include "UI.h"

#include <algorithm>
#include <iostream>

UI::UI(Game& gameRef)
    : game(gameRef),
      currentScreen(ScreenState::MAIN_MENU),
      isFullscreen(false),
      windowedWidth(1160),
      windowedHeight(800),
      viewWidth(1160.f),
      viewHeight(800.f),
      currentThemeIndex(0),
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
    viewWidth = std::max(640.f, static_cast<float>(actualSize.x));
    viewHeight = std::max(520.f, static_cast<float>(actualSize.y));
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
            viewWidth = std::max(640.f, newW);
            viewHeight = std::max(520.f, newH);
            window.setView(sf::View(sf::FloatRect(0.f, 0.f, viewWidth, viewHeight)));
        }
    }
}

void UI::render() {
    window.clear(themes[currentThemeIndex].boardFill);
    window.display();
}
