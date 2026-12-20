#ifndef DEPLACEMENT_H
#define DEPLACEMENT_H

#include "types.h"

/* Actions possibles d'un robot pendant un tick (une seule par tick). */
typedef enum { ACTION_ATTENDRE, ACTION_DEPLACER, ACTION_PRENDRE, ACTION_DEPOSER,
               ACTION_RECHARGER } TYPE_ACTION;

typedef struct {
    TYPE_ACTION action;
    Position destination;   /* pour ACTION_DEPLACER */
    int rang;               /* priorite : 0 couloir, 1 sortie d'allee, 2 sortie de station */
} Intention;

/* Fait agir toute la flotte pendant un tick, sans collision :
 * un robot n'entre que dans une case libre au debut du tick ; si deux robots
 * visent la meme case, celui du couloir passe avant celui qui sort d'une allee,
 * et celui qui sort d'une station passe en dernier. */
void deplacement_executer(Entrepot *e);

/* Prochaine case visee par le robot (sur le circuit). Renvoie 0 si aucune. */
int  deplacement_prochaine_case(Entrepot *e, Robot *r, Position *dest);
/* But actuel du robot (arret, station...). Renvoie 0 s'il n'en a pas. */
int  deplacement_but(const Robot *r, Position *but);

/* Le robot tombe en panne (batterie a 0 hors station de charge). */
void deplacement_panne(Entrepot *e, Robot *r);

#endif /* DEPLACEMENT_H */
