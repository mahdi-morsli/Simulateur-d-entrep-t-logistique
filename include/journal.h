#ifndef JOURNAL_H
#define JOURNAL_H

#include <stdio.h>
#include "config.h"

/* Journal des evenements (commandes refusees, pannes, erreurs du verificateur...).
 * Ecrit dans FICHIER_JOURNAL et garde les derniers messages pour l'affichage. */
typedef struct {
    FILE *fichier;
    char derniers[JOURNAL_LIGNES][160];
    int nb;        /* nombre de messages gardes */
    int debut;     /* indice du plus ancien (tampon circulaire) */
} Journal;

void        journal_init(Journal *j);
void        journal_ouvrir(Journal *j, const char *chemin);
void        journal_ecrire(Journal *j, int tick, const char *format, ...);
const char *journal_message(const Journal *j, int i); /* i = 0 : le plus ancien */
void        journal_fermer(Journal *j);

#endif /* JOURNAL_H */
