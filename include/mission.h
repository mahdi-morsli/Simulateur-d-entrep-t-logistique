#ifndef MISSION_H
#define MISSION_H

#include "types.h"
#include "liste.h"

/* Affectation des commandes aux robots et construction des tournees.
 * Ordre d'examen : commandes deja lancees, puis express (par echeance), puis
 * standard (ordre d'arrivee). Chaque tournee est confiee au robot libre et
 * compatible dont la distance jusqu'au premier arret est la plus courte. */
void mission_affecter(Entrepot *e);

/* Construit et confie une tournee de la commande c au robot r (station s).
 * Renvoie 1 si la tournee est confiee, 0 sinon (batterie insuffisante...). */
int  mission_confier(Entrepot *e, Robot *r, Commande *c, Station *s);

/* Nombre de cases de la tournee : robot -> arrets (dans l'ordre) -> station,
 * plus le trajet de la station a la station de charge la plus proche. */
int  mission_longueur(Entrepot *e, const Robot *r, const Liste *arrets, const Station *s);

/* Le robot tombe en panne : les unites non prises sont rendues a la commande. */
void mission_abandonner(Entrepot *e, Robot *r);

#endif /* MISSION_H */
