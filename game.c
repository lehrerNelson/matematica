/* Space Invaders - Nelson */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <conio.h>
#else
#include <termios.h>
#include <unistd.h>
#endif
int main(void) {
    int px = 20, score = 0, dir = 1;
    char aliens[4][8];
    memset(aliens, 1, sizeof aliens);
    printf("\033[2J");
    for (;;) {
        printf("\033[H SCORE %d\n", score);
        for (int r = 0; r < 4; r++) {
            for (int c = 0; c < 8; c++)
                printf(aliens[r][c] ? "  \\/  " : "      ");
            printf("\n");
        }
        for (int i = 0; i < px; i++)
            printf(" ");
        printf(" /\\\n");
        int ch = getchar();
        if (ch == 'a' && px > 0)
            px--;
        if (ch == 'd' && px < 40)
            px++;
        if (ch == ' ') {
            int col = px / 6;
            if (col < 8)
                for (int r = 3; r >= 0; r--)
                    if (aliens[r][col]) {
                        aliens[r][col] = 0;
                        score += 10;
                        break;
                    }
        }
        if (ch == 27)
            break;
    }
    return 0;
}
