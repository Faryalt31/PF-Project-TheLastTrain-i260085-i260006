#include "util.h"
#include <cstring>
#include <cstdio>

using namespace std;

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
    memmove(str, start, strlen(start) + 1);
    size_t n = strlen(str);
    while (n > 0 && (str[n-1] == ' ' || str[n-1] == '\t' || str[n-1] == '\n' || str[n-1] == '\r')) {
        str[--n] = '\0';
    }
}

bool stringEquals(const char* a, const char* b) {
    return strcmp(a, b) == 0;
}

void printHeader(const char* title) {
    printf("\n=== %s ===\n", title);
}

void clearScreen() {
    printf("\033[2J");   // erase everything on the screen
    printf("\033[H");    // move the cursor to the top-left corner
}