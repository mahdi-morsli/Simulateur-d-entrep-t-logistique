#ifndef BATTERIE_H
#define BATTERIE_H

#include "types.h"

double batterie_cout(TYPE_ROBOT t, int nb_cases);        /* % consomme pour nb_cases */
double batterie_marge(const Entrepot *e, TYPE_ROBOT t);  /* reserve de securite (%) */
int    batterie_distance_charge(const Entrepot *e, Position p);
/* Envoie le robot se recharger si sa batterie ne lui permet plus d'atteindre
 * une station de charge avec la marge de securite. */
void   batterie_verifier(Entrepot *e, Robot *r);
int    batterie_suffisante(const Entrepot *e, const Robot *r);
void   batterie_recharger(Robot *r);                     /* +5 % (dans une station) */
int    batterie_vide(const Robot *r);

#endif /* BATTERIE_H */
