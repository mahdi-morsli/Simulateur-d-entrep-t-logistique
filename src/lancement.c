/* Lancement par double-clic dans l'explorateur de fichiers (Linux).
 *
 * Un programme en mode texte lance par un double-clic n'a pas de terminal :
 * on ne verrait rien. On detecte ce cas (aucune des 3 sorties standard n'est
 * un terminal) et on se relance dans un terminal, avec une pause a la fin
 * pour pouvoir lire le rapport. Depuis un terminal, rien ne change. */
#if defined(__linux__)
#define _POSIX_C_SOURCE 200809L
#endif
#include "lancement.h"
#include <errno.h>
#if defined(_WIN32)
#include <direct.h>
#else
#include <sys/stat.h>
#endif

int lancement_creer_dossier(const char *chemin)
{
#if defined(_WIN32)
    return _mkdir(chemin) == 0 || errno == EEXIST;
#else
    return mkdir(chemin, 0755) == 0 || errno == EEXIST;
#endif
}

#if defined(__linux__)
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/* Vrai si le descripteur est un tube ou un fichier : l'utilisateur a redirige
 * l'entree ou la sortie (ex. ./entrepot > rapport.txt), ce n'est pas un double-clic. */
static int est_redirige(int fd)
{
    struct stat st;
    return fstat(fd, &st) == 0 && (S_ISFIFO(st.st_mode) || S_ISREG(st.st_mode));
}

void lancement_terminal(void)
{
    /* Deja dans un terminal (ou sorties redirigees depuis un terminal) : rien a faire. */
    if (isatty(STDIN_FILENO) || isatty(STDOUT_FILENO) || isatty(STDERR_FILENO)) return;
    if (est_redirige(STDIN_FILENO) || est_redirige(STDOUT_FILENO)) return;
    if (getenv("ENTREPOT_TERMINAL")) return;                     /* deja relance : pas de boucle */
    if (!getenv("DISPLAY") && !getenv("WAYLAND_DISPLAY")) return; /* pas d'interface graphique */

    /* Chemin du programme, puis on se place dans son dossier (pour trouver scenarios/). */
    char exe[4096];
    ssize_t n = readlink("/proc/self/exe", exe, sizeof exe - 1);
    if (n <= 0) return;
    exe[n] = '\0';
    char dossier[4096];
    memcpy(dossier, exe, (size_t)n + 1);
    char *slash = strrchr(dossier, '/');
    if (slash) *slash = '\0';
    if (chdir(dossier) != 0) return;

    setenv("ENTREPOT_TERMINAL", "1", 1);
    const char *script = "\"$0\"; echo; read -r -p 'Appuyez sur Entree pour fermer' _";
    execlp("gnome-terminal", "gnome-terminal", "--maximize", "--", "bash", "-c", script, exe, (char *)NULL);
    execlp("x-terminal-emulator", "x-terminal-emulator", "-e", "bash", "-c", script, exe, (char *)NULL);
    /* Aucun terminal trouve : on continue normalement. */
}
#else
void lancement_terminal(void) {}
#endif
