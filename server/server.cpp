#include <iostream>
#include <winsock2.h>
#include <fstream>
#include <cstring>

#pragma comment(lib, "ws2_32.lib")

#define PORT 54000
#define BUFFER_SIZE 1024

int main() {
    // ініціалізація Winsock (обов’язково для роботи сокетів у Windows)
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    // створюємо UDP-сокет
    SOCKET serverSocket = socket(AF_INET, SOCK_DGRAM, 0);

    // структури для сервера і клієнта
    sockaddr_in serverAddr{}, clientAddr{};

    // налаштування сервера
    serverAddr.sin_family = AF_INET;        // IPv4
    serverAddr.sin_port = htons(PORT);      // порт
    serverAddr.sin_addr.s_addr = INADDR_ANY; // приймати з будь-якого IP

    // прив’язуємо сокет до порту
    if (bind(serverSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
        std::cout << "Bind error\n";
        return 1;
    }

    char buffer[BUFFER_SIZE]; // буфер для прийому даних
    int clientLen = sizeof(clientAddr);

    // відкриваємо файл для запису отриманих даних
    std::ofstream out("received.txt", std::ios::binary);

    if (!out) {
        std::cout << "Error: cannot open file\n";
        return 1;
    }

    std::cout << "Server started...\n";

    // нескінченний цикл прийому даних
    while (true) {
        // отримуємо пакет від клієнта
        int bytes = recvfrom(serverSocket, buffer, BUFFER_SIZE, 0,
            (sockaddr*)&clientAddr, &clientLen);

        // перевірка на помилку прийому
        if (bytes == SOCKET_ERROR) {
            std::cout << "Receive error\n";
            continue;
        }

        // перевіряємо сигнал завершення передачі
        if (bytes == 3 && strncmp(buffer, "END", 3) == 0) {
            std::cout << "File transfer complete\n";
            break;
        }

        // записуємо отримані дані у файл
        out.write(buffer, bytes);

        // примусово записуємо на диск (щоб не губилось)
        out.flush();

        std::cout << "Received: " << bytes << " bytes\n";
    }

    // закриваємо файл
    out.close();

    // закриваємо сокет
    closesocket(serverSocket);

    // очищаємо Winsock
    WSACleanup();
}