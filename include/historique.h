#ifndef HISTORIQUE_H
#define HISTORIQUE_H

#include "types.h"

/* Etat d'un robot a un tick donne. */
typedef struct {
    Position pos;
    ETAT_ROBOT etat;
    double batterie;
    double charge;
} EtatRobot;

/* Instantane d'un tick : etat et position de chaque robot. */
typedef struct {
    int tick;
    int nb_robots;
    EtatRobot *robots;   /* tableau dynamique, dans l'ordre de la liste des robots */
} Instantane;

/* Ajoute l'etat courant en queue ; au-dela de TAILLE_HISTORIQUE, la tete
 * (le plus ancien) est supprimee. */
int  historique_enregistrer(Entrepot *e);
void historique_liberer_instantane(void *instantane);

#endif /* HISTORIQUE_H */
