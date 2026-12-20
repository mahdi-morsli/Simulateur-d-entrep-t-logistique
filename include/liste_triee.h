#ifndef LISTE_TRIEE_H
#define LISTE_TRIEE_H

#include "liste.h"

/* Liste triee : insertion a la bonne place dans une Liste.
 * Utilisee pour : commandes a venir (tick d'arrivee), commandes express en
 * attente (echeance), arrets d'une tournee (ordre de passage).
 * L'insertion est stable : a cle egale, le nouvel element va apres les autres. */

typedef int (*Comparateur)(const void *a, const void *b);

int liste_inserer_triee(Liste *l, void *donnee, Comparateur cmp);
int liste_est_triee(const Liste *l, Comparateur cmp);

#endif /* LISTE_TRIEE_H */
