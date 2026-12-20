#include "liste_triee.h"
#include <stdlib.h>

int liste_inserer_triee(Liste *l, void *donnee, Comparateur cmp)
{
    Maillon *nouveau = malloc(sizeof *nouveau);
    if (!nouveau) return 0;
    nouveau->donnee = donnee;

    /* On avance tant que l'element courant est <= au nouveau (insertion stable). */
    Maillon *precedent = NULL, *courant = l->tete;
    while (courant && cmp(courant->donnee, donnee) <= 0) {
        precedent = courant;
        courant = courant->suivant;
    }
    nouveau->suivant = courant;
    if (precedent) precedent->suivant = nouveau;
    else l->tete = nouveau;
    if (!courant) l->queue = nouveau;
    l->taille++;
    return 1;
}

int liste_est_triee(const Liste *l, Comparateur cmp)
{
    for (const Maillon *m = l->tete; m && m->suivant; m = m->suivant)
        if (cmp(m->donnee, m->suivant->donnee) > 0) return 0;
    return 1;
}
