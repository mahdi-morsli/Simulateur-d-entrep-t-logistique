#include "journal.h"
#include <stdarg.h>
#include <string.h>

void journal_init(Journal *j)
{
    j->fichier = NULL;
    j->nb = 0;
    j->debut = 0;
}

void journal_ouvrir(Journal *j, const char *chemin)
{
    j->fichier = fopen(chemin, "w");
}

void journal_ecrire(Journal *j, int tick, const char *format, ...)
{
    char texte[150];
    va_list args;
    va_start(args, format);
    vsnprintf(texte, sizeof texte, format, args);
    va_end(args);

    if (j->fichier) fprintf(j->fichier, "[tick %d] %s\n", tick, texte);

    /* Tampon circulaire des derniers messages */
    int i;
    if (j->nb < JOURNAL_LIGNES) {
        i = (j->debut + j->nb) % JOURNAL_LIGNES;
        j->nb++;
    } else {
        i = j->debut;
        j->debut = (j->debut + 1) % JOURNAL_LIGNES;
    }
    snprintf(j->derniers[i], sizeof j->derniers[i], "[%d] %s", tick, texte);
}

const char *journal_message(const Journal *j, int i)
{
    if (i < 0 || i >= j->nb) return "";
    return j->derniers[(j->debut + i) % JOURNAL_LIGNES];
}

void journal_fermer(Journal *j)
{
    if (j->fichier) fclose(j->fichier);
    j->fichier = NULL;
}
