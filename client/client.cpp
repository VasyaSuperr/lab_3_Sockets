#include <iostream>
#include <winsock2.h>
#include <fstream>
#include <vector>
#include <ws2tcpip.h>
#include <thread>
#include <chrono>

#pragma comment(lib, "ws2_32.lib")

#define PORT 54000
#define BUFFER_SIZE 1024
#define FRAGMENTS 56

int main() {
    // ініціалізуємо Winsock (без цього сокети не працюють у Windows)
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    // створюємо UDP-сокет
    SOCKET clientSocket = socket(AF_INET, SOCK_DGRAM, 0);

    // налаштування адреси сервера
    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;      // IPv4
    serverAddr.sin_port = htons(PORT);     // порт сервера

    // IP сервера (локальний комп'ютер)
    InetPton(AF_INET, L"127.0.0.1", &serverAddr.sin_addr);

    // відкриваємо файл, який будемо відправляти
    std::ifstream file("test.txt", std::ios::binary);

    // перевірка чи файл відкрився
    if (!file) {
        std::cout << "Error: cannot open file\n";
        return 1;
    }

    // зчитуємо весь файл у пам’ять (вектор)
    std::vector<char> data((std::istreambuf_iterator<char>(file)),
        std::istreambuf_iterator<char>());

    // меню вибору режиму передачі
    std::cout << "1 - Send as single packet\n";
    std::cout << "2 - Send in 56 fragments\n";

    int choice;
    std::cin >> choice;

    // режим 1: відправка всього файлу одним пакетом
    if (choice == 1) {
        int sent = sendto(clientSocket, data.data(), data.size(), 0,
            (sockaddr*)&serverAddr, sizeof(serverAddr));

        if (sent == SOCKET_ERROR)
            std::cout << "Send error\n";
        else
            std::cout << "File sent in one packet\n";
    }
    else {
        // режим 2: ділимо файл на 56 частин
        int partSize = data.size() / FRAGMENTS;

        for (int i = 0; i < FRAGMENTS; i++) {
            int start = i * partSize;

            // останній фрагмент забирає залишок байтів
            int size = (i == FRAGMENTS - 1)
                ? data.size() - start
                : partSize;

            // відправляємо частину файлу
            int sent = sendto(clientSocket, &data[start], size, 0,
                (sockaddr*)&serverAddr, sizeof(serverAddr));

            if (sent == SOCKET_ERROR) {
                std::cout << "Send error at fragment " << i + 1 << "\n";
            }
            else {
                std::cout << "Fragment " << i + 1 << " sent\n";
            }

            // невелика затримка, щоб UDP не втрачав пакети
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
    }

    // сигнал завершення передачі файлу
    sendto(clientSocket, "END", 3, 0,
        (sockaddr*)&serverAddr, sizeof(serverAddr));

    std::cout << "Transfer finished\n";

    // закриваємо сокет і очищаємо Winsock
    closesocket(clientSocket);
    WSACleanup();
}