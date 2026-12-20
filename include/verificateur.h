#ifndef VERIFICATEUR_H
#define VERIFICATEUR_H

#include "types.h"

/* Verificateur INDEPENDANT du module de deplacement : il garde sa propre copie
 * des positions et controle chaque tick, a partir de la carte seule :
 *   - pas deux robots sur une case,
 *   - pas de deplacement interdit (sens des fleches, stations, murs),
 *   - pas d'entree dans une case occupee au debut du tick,
 *   - un robot lourd n'avance qu'une fois tous les 2 ticks,
 *   - un robot en panne ne bouge plus, la charge maximale est respectee. */
typedef struct {
    int nb_robots;
    Position *positions;     /* positions au debut du tick */
    int *dernier_mouvement;  /* tick du dernier deplacement de chaque robot */
    int *en_panne;
    int *occupation;         /* W*H : indice du robot ou -1 */
    long erreurs;
} Verificateur;

int  verificateur_init(Verificateur *v, const Entrepot *e);
void verificateur_controler(Verificateur *v, Entrepot *e);
void verificateur_liberer(Verificateur *v);

#endif /* VERIFICATEUR_H */
