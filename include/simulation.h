#ifndef SIMULATION_H
#define SIMULATION_H

#include <stdio.h>
#include "types.h"

int  simulation_initialiser(Entrepot *e);
void simulation_tick(Entrepot *e);           /* fait avancer la simulation d'un tick */
int  simulation_terminee(const Entrepot *e);
void simulation_sans_affichage(Entrepot *e); /* vitesse maximale */
void simulation_signaler_blocage(Entrepot *e, FILE *sortie);

#endif /* SIMULATION_H */
