#define _CRT_SECURE_NO_WARNINGS
#include <stdlib.h>
#include <time.h>
#include "model/model.h"
#include "view/view.h"
#include "control/control.h"

int main() {
    srand((unsigned int)time(NULL));
    LoadSettings();
    InitRaylibView();
    Play();
    CloseRaylibView();
    return 0;
}
