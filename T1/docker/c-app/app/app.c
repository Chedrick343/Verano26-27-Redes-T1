#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
//T1.md 2026-12-18
//4 / 21
//nginx-deployment-c759fc8df-njjmp   1/1     Running   0          2s
int main()
{
    setvbuf (stdout, NULL, _IOLBF, 0);
    while(1) {
        time_t t = time(NULL);
        struct tm tm = *localtime(&t);
        printf("%d-%02d-%02d %02d:%02d:%02d\n", tm.tm_year + 1900, tm.tm_mon +
        1, tm.tm_mday, tm.tm_hour, tm.tm_min, tm.tm_sec);
        sleep(5);
    }
}