#include "historique.h"
#include "entrepot.h"
#include "robot.h"
#include "config.h"
#include <stdlib.h>

void historique_liberer_instantane(void *instantane)
{
    Instantane *i = instantane;
    if (!i) return;
    free(i->robots);
    free(i);
}

int historique_enregistrer(Entrepot *e)
{
    Instantane *inst = malloc(sizeof *inst);
    if (!inst) return 0;
    inst->tick = e->tick;
    inst->nb_robots = e->nb_robots;
    inst->robots = malloc((size_t)(e->nb_robots > 0 ? e->nb_robots : 1) * sizeof *inst->robots);
    if (!inst->robots) {
        free(inst);
        return 0;
    }
    int k = 0;
    for (Maillon *m = e->robots.tete; m; m = m->suivant, k++) {
        const Robot *r = m->donnee;
        inst->robots[k].pos = r->pos;
        inst->robots[k].etat = r->etat;
        inst->robots[k].batterie = r->batterie;
        inst->robots[k].charge = r->charge;
    }
    if (!liste_double_ajouter_queue(&e->historique, inst)) {
        historique_liberer_instantane(inst);
        return 0;
    }
    /* Au-dela de TAILLE_HISTORIQUE ticks, on supprime le plus ancien. */
    while (e->historique.taille > TAILLE_HISTORIQUE)
        historique_liberer_instantane(liste_double_retirer_tete(&e->historique));
    return 1;
}
