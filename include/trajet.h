#ifndef TRAJET_H
#define TRAJET_H

#include "types.h"
#include "liste.h"

/* Construction des trajets par parcours en largeur (BFS) sur le graphe de
 * circulation : chaque case pointe vers la case designee par sa fleche, plus
 *   - sur le couloir haut, la descente dans une allee : toujours permise si
 *     RACCOURCIS vaut 1, sinon seulement dans l'allee de la destination
 *     (regle de base) ;
 *   - l'entree dans la station de destination depuis sa case d'acces ;
 *   - la sortie d'une station vers sa case d'acces. */

#define DISTANCE_INFINIE 1000000000

/* Remplit `trajet` (Position*) des cases de la suivante jusqu'a `arrivee`.
 * Renvoie le nombre de cases, ou -1 si `arrivee` est inaccessible. */
int  trajet_calculer(Entrepot *e, Position depart, Position arrivee, Liste *trajet);
int  trajet_distance(Entrepot *e, Position depart, Position arrivee);

/* Distances depuis `depart` vers toutes les cases (sans destination). */
void trajet_distances_depuis(Entrepot *e, Position depart, int *dist);
/* Distance vers une case de prelevement a partir d'un tableau `dist`. */
int  trajet_distance_prelevement(const Entrepot *e, const int *dist, Position prelevement);

/* Calcule e->dist_charge : distance de chaque case a la station de charge la plus proche. */
void trajet_preparer_distances_charge(Entrepot *e);

void trajet_vider(Liste *trajet);

#endif /* TRAJET_H */
