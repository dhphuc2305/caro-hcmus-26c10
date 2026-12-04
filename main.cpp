#define _CRT_SECURE_NO_WARNINGS
#include <stdlib.h>
#include <stdbool.h>
#include <time.h>

void LoadSettings();
void InitRaylibView();
void CloseRaylibView();
void Play();

int main() {
    srand((unsigned int)time(NULL));
    LoadSettings();
    InitRaylibView();
    Play();
    CloseRaylibView();
    return 0;
}
