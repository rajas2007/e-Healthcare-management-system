#pragma once
// Portable console helpers. They replace the Turbo C++ only calls of the
// original (clrscr, getch, delay) and make every numeric prompt re-ask
// instead of looping forever on bad input.
#include <string>

#include "domain/Date.h"

namespace ehc::console {

// Thrown when standard input ends (Ctrl+D / Ctrl+Z, or the end of piped input).
struct InputClosed {};

void clearScreen();
void header(const std::string& title);
void pause();  // "Press Enter to continue..."

std::string readLine(const std::string& prompt);
int readInt(const std::string& prompt);        // asks again until a whole number is typed
double readDouble(const std::string& prompt);  // asks again until a number is typed
Date readDate(const std::string& prompt);      // "DD MM YYYY"; calendar checks are in the service
int readChoice();                              // menu choice, -1 if not a number
std::string readPassword(const std::string& prompt);  // no echo on a real terminal

}  // namespace ehc::console
