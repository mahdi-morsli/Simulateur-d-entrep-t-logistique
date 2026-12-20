#ifndef FICHIERS_H
#define FICHIERS_H

#include "types.h"

/* Lit carte.txt, produits.csv, robots.csv et commandes.csv du dossier.
 * Renvoie 1 si tout est valide. Sinon affiche sur stderr
 * "Erreur : fichier <f>, ligne <n> : <cause>" et renvoie 0 (sans planter). */
int scenario_charger(Entrepot *e, const char *dossier);

#endif /* FICHIERS_H */
