#include "liste_double.h"
#include <stdlib.h>

void liste_double_init(ListeDouble *l)
{
    l->tete = NULL;
    l->queue = NULL;
    l->taille = 0;
}

int liste_double_ajouter_queue(ListeDouble *l, void *donnee)
{
    MaillonDouble *m = malloc(sizeof *m);
    if (!m) return 0;
    m->donnee = donnee;
    m->suivant = NULL;
    m->precedent = l->queue;
    if (l->queue) l->queue->suivant = m;
    else l->tete = m;
    l->queue = m;
    l->taille++;
    return 1;
}

void *liste_double_retirer_tete(ListeDouble *l)
{
    if (!l->tete) return NULL;
    MaillonDouble *m = l->tete;
    void *donnee = m->donnee;
    l->tete = m->suivant;
    if (l->tete) l->tete->precedent = NULL;
    else l->queue = NULL;
    free(m);
    l->taille--;
    return donnee;
}

void liste_double_vider(ListeDouble *l, void (*liberer)(void *donnee))
{
    while (l->tete) {
        void *donnee = liste_double_retirer_tete(l);
        if (liberer) liberer(donnee);
    }
}
