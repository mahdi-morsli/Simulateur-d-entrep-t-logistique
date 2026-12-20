#ifndef STATISTIQUES_H
#define STATISTIQUES_H

#include <stdio.h>
#include "types.h"

long   statistiques_score(const Entrepot *e);
long   statistiques_distance_totale(const Entrepot *e);
double statistiques_temps_moyen(const Entrepot *e);
/* Rapport de fin ; la derniere ligne ecrite est la ligne SCORE imposee. */
void   statistiques_rapport(const Entrepot *e, FILE *sortie);

#endif /* STATISTIQUES_H */
