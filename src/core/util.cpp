#include "util.h"
#include <cstring>
#include <cstdio>

// Keeps val inside [minVal, maxVal].
int clampInt(int val, int minVal, int maxVal) {
    if (val < minVal) return minVal;
    if (val > maxVal) return maxVal;
    return val;
}

// Removes leading and trailing spaces, tabs, and line endings, in place.
void trimWhitespace(char* str) {
    if (str == nullptr) return;
    char* start = str;
    while (*start == ' ' || *start == '\t' || *start == '\n' || *start == '\r') start++;
    std::memmove(str, start, std::strlen(start) + 1);
    size_t n = std::strlen(str);
    while (n > 0 && (str[n-1] == ' ' || str[n-1] == '\t' || str[n-1] == '\n' || str[n-1] == '\r')) {
        str[--n] = '\0';
    }
}

bool stringEquals(const char* a, const char* b) {
    return std::strcmp(a, b) == 0;
}

void printHeader(const char* title) {
    std::printf("\n=== %s ===\n", title);
}

void clearScreen() {
    std::printf("\033[2J\033[H");
}