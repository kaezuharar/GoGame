#include "../include/Game.h"
#include "../include/UI.h"

// AI-assisted: see AI02
int main()
{
    // Khởi tạo ván cờ Vây kích thước chuẩn 19x19 ở chế độ 2 người chơi (2-Player Mode)
    Game game(19, GameMode::TWO_PLAYER);

    // Khởi tạo giao diện đồ họa SFML và chạy vòng lặp sự kiện
    UI ui(1000, 760);
    ui.run(game);

    return 0;
}