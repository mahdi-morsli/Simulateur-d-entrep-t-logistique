#include "pile.h"
#include <stdlib.h>

void pile_init(Pile *p)
{
    p->sommet = NULL;
    p->taille = 0;
}

int pile_est_vide(const Pile *p) { return p->sommet == NULL; }

int pile_empiler(Pile *p, void *donnee)
{
    ElementPile *e = malloc(sizeof *e);
    if (!e) return 0;
    e->donnee = donnee;
    e->dessous = p->sommet;
    p->sommet = e;
    p->taille++;
    return 1;
}

void *pile_depiler(Pile *p)
{
    if (!p->sommet) return NULL;
    ElementPile *e = p->sommet;
    void *donnee = e->donnee;
    p->sommet = e->dessous;
    free(e);
    p->taille--;
    return donnee;
}

void *pile_sommet(const Pile *p) { return p->sommet ? p->sommet->donnee : NULL; }

void pile_vider(Pile *p, void (*liberer)(void *donnee))
{
    while (p->sommet) {
        void *donnee = pile_depiler(p);
        if (liberer) liberer(donnee);
    }
}
