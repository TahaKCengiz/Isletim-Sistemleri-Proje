#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif
#include "utils.h"
#ifdef _WIN32
#include <windows.h>
#else
#include <time.h>
#include <errno.h>
#endif

/* Geçen süreyi saniye olarak bulmak için sistemin monoton saatini kullanıyoruz. */
double now_sec(void)
{
#ifdef _WIN32
    LARGE_INTEGER counter, frequency;
    QueryPerformanceCounter(&counter);
    QueryPerformanceFrequency(&frequency);
    return (double)counter.QuadPart / frequency.QuadPart;
#else
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec + t.tv_nsec / 1000000000.0;
#endif
}

/* Labdaki sleep gibi threadi milisaniye cinsinden bekletiyoruz. Windows ve Linux için farklı uyku fonksiyonu gerekiyor. */
void sleep_ms(int ms)
{
#ifdef _WIN32
    Sleep(ms);
#else
    struct timespec t;
    t.tv_sec = ms / 1000;
    t.tv_nsec = (ms % 1000) * 1000000L;
    while (nanosleep(&t, &t) == -1 && errno == EINTR) {
        /* Sinyal gelirse kalan süreyi bekle. */
    }
#endif
}
