#include "ui/Console.h"

#include <cstdlib>
#include <iostream>
#include <sstream>

#ifdef _WIN32
#include <io.h>
#include <windows.h>
#define EHC_ISATTY(fd) _isatty(fd)
#else
#include <termios.h>
#include <unistd.h>
#define EHC_ISATTY(fd) isatty(fd)
#endif

namespace ehc::console {

namespace {

bool stdoutIsTerminal() { return EHC_ISATTY(1) != 0; }
bool stdinIsTerminal() { return EHC_ISATTY(0) != 0; }

std::string trim(const std::string& s) {
    auto b = s.find_first_not_of(" \t\r\n");
    if (b == std::string::npos) return "";
    auto e = s.find_last_not_of(" \t\r\n");
    return s.substr(b, e - b + 1);
}

bool parseWhole(const std::string& text, int& out) {
    std::string t = trim(text);
    if (t.empty()) return false;
    char* end = nullptr;
    long v = std::strtol(t.c_str(), &end, 10);
    if (*end != '\0' || v < -2147483647L || v > 2147483647L) return false;
    out = static_cast<int>(v);
    return true;
}

}  // namespace

void clearScreen() {
    if (!stdoutIsTerminal()) return;  // keep piped output clean
#ifdef _WIN32
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    if (GetConsoleMode(h, &mode)) SetConsoleMode(h, mode | 0x0004 /*VT processing*/);
#endif
    std::cout << "\x1b[2J\x1b[H";
}

void header(const std::string& title) {
    clearScreen();
    std::cout << "\n==============================================================\n"
              << "              E-HEALTHCARE MANAGEMENT SYSTEM\n"
              << "==============================================================\n"
              << "  " << title << "\n"
              << "--------------------------------------------------------------\n";
}

void pause() {
    std::cout << "\n\nPress Enter to continue..." << std::flush;
    std::string ignored;
    std::getline(std::cin, ignored);
}

std::string readLine(const std::string& prompt) {
    std::cout << prompt << std::flush;
    std::string line;
    if (!std::getline(std::cin, line)) throw InputClosed{};
    if (!line.empty() && line.back() == '\r') line.pop_back();
    return line;
}

int readInt(const std::string& prompt) {
    for (;;) {
        int v = 0;
        if (parseWhole(readLine(prompt), v)) return v;
        std::cout << "Please enter a whole number.\n";
    }
}

double readDouble(const std::string& prompt) {
    for (;;) {
        std::string t = trim(readLine(prompt));
        char* end = nullptr;
        double v = std::strtod(t.c_str(), &end);
        if (!t.empty() && *end == '\0') return v;
        std::cout << "Please enter a number.\n";
    }
}

Date readDate(const std::string& prompt) {
    for (;;) {
        std::istringstream in(readLine(prompt));
        int d = 0, m = 0, y = 0;
        std::string extra;
        if ((in >> d >> m >> y) && !(in >> extra)) return Date(d, m, y);
        std::cout << "Please enter the date as three numbers: DD MM YYYY.\n";
    }
}

int readChoice() {
    int v = -1;
    if (!parseWhole(readLine("\nEnter Choice: "), v)) return -1;
    return v;
}

std::string readPassword(const std::string& prompt) {
    if (!stdinIsTerminal()) return readLine(prompt);  // piped input: nothing to hide
    std::cout << prompt << std::flush;
    std::string pw;
#ifdef _WIN32
    HANDLE h = GetStdHandle(STD_INPUT_HANDLE);
    DWORD mode = 0;
    GetConsoleMode(h, &mode);
    SetConsoleMode(h, mode & ~ENABLE_ECHO_INPUT);
    bool ok = static_cast<bool>(std::getline(std::cin, pw));
    SetConsoleMode(h, mode);
#else
    termios oldt{};
    tcgetattr(STDIN_FILENO, &oldt);
    termios newt = oldt;
    newt.c_lflag &= ~static_cast<tcflag_t>(ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);
    bool ok = static_cast<bool>(std::getline(std::cin, pw));
    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
#endif
    std::cout << "\n";
    if (!ok) throw InputClosed{};
    if (!pw.empty() && pw.back() == '\r') pw.pop_back();
    return pw;
}

}  // namespace ehc::console
