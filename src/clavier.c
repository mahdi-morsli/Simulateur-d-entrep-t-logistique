/* Couche dependante du systeme pour le terminal (voir clavier.h).
 * La seule variable de fichier (`reglages_origine`) est justifiee : elle garde
 * les reglages du terminal pour les restaurer a la sortie. */
#if !defined(_WIN32)
#define _POSIX_C_SOURCE 200809L
#endif
#if defined(__APPLE__)
#define _DARWIN_C_SOURCE /* TIOCGWINSZ */
#endif

#include "clavier.h"
#include <stdio.h>
#include <time.h>

#if defined(_WIN32)
#include <conio.h>
#include <windows.h>
#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif

void clavier_initialiser(void)
{
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    if (GetConsoleMode(h, &mode)) SetConsoleMode(h, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    SetConsoleOutputCP(CP_UTF8); /* cadres et fleches Unicode */
}
int clavier_largeur_terminal(void)
{
    CONSOLE_SCREEN_BUFFER_INFO info;
    if (!GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &info)) return 0;
    return info.srWindow.Right - info.srWindow.Left + 1;
}
void clavier_mode_direct(int actif) { (void)actif; }
int clavier_touche(void) { return _kbhit() ? _getch() : 0; }
void clavier_attendre_ms(int ms) { Sleep((DWORD)(ms > 0 ? ms : 0)); }

#elif defined(__unix__) || defined(__APPLE__)
#include <sys/ioctl.h>
#include <sys/select.h>
#include <termios.h>
#include <unistd.h>

static struct termios reglages_origine;
static int reglages_sauves = 0;

void clavier_initialiser(void)
{
    if (tcgetattr(STDIN_FILENO, &reglages_origine) == 0) reglages_sauves = 1;
}

void clavier_mode_direct(int actif)
{
    if (!reglages_sauves) return;
    if (actif) {
        struct termios t = reglages_origine;
        t.c_lflag &= (tcflag_t) ~(ICANON | ECHO);
        t.c_cc[VMIN] = 0;
        t.c_cc[VTIME] = 0;
        tcsetattr(STDIN_FILENO, TCSANOW, &t);
    } else {
        tcsetattr(STDIN_FILENO, TCSANOW, &reglages_origine);
    }
}

int clavier_touche(void)
{
    fd_set ensemble;
    struct timeval attente = { 0, 0 };
    FD_ZERO(&ensemble);
    FD_SET(STDIN_FILENO, &ensemble);
    if (select(STDIN_FILENO + 1, &ensemble, NULL, NULL, &attente) <= 0) return 0;
    unsigned char ch;
    if (read(STDIN_FILENO, &ch, 1) != 1) return 0;
    return ch;
}

int clavier_largeur_terminal(void)
{
    struct winsize ws;
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0 && ws.ws_col > 0) return ws.ws_col;
    return 0;
}

void clavier_attendre_ms(int ms)
{
    if (ms <= 0) return;
    struct timespec t = { ms / 1000, (long)(ms % 1000) * 1000000L };
    nanosleep(&t, NULL);
}

#else /* C standard seul : pas de lecture sans blocage */
void clavier_initialiser(void) {}
void clavier_mode_direct(int actif) { (void)actif; }
int clavier_touche(void) { return 0; }
int clavier_largeur_terminal(void) { return 0; }
void clavier_attendre_ms(int ms)
{
    clock_t fin = clock() + (clock_t)((double)ms * CLOCKS_PER_SEC / 1000.0);
    while (clock() < fin) {}
}
#endif
