#include "liste.h"
#include <stdlib.h>

void liste_init(Liste *l)
{
    l->tete = NULL;
    l->queue = NULL;
    l->taille = 0;
}

int liste_est_vide(const Liste *l) { return l->tete == NULL; }

int liste_taille(const Liste *l) { return l->taille; }

static Maillon *maillon_creer(void *donnee)
{
    Maillon *m = malloc(sizeof *m);
    if (m) {
        m->donnee = donnee;
        m->suivant = NULL;
    }
    return m;
}

int liste_ajouter_tete(Liste *l, void *donnee)
{
    Maillon *m = maillon_creer(donnee);
    if (!m) return 0;
    m->suivant = l->tete;
    l->tete = m;
    if (!l->queue) l->queue = m;
    l->taille++;
    return 1;
}

int liste_ajouter_queue(Liste *l, void *donnee)
{
    Maillon *m = maillon_creer(donnee);
    if (!m) return 0;
    if (l->queue) l->queue->suivant = m;
    else l->tete = m;
    l->queue = m;
    l->taille++;
    return 1;
}

void *liste_tete(const Liste *l) { return l->tete ? l->tete->donnee : NULL; }

void *liste_retirer_tete(Liste *l)
{
    if (!l->tete) return NULL;
    Maillon *m = l->tete;
    void *donnee = m->donnee;
    l->tete = m->suivant;
    if (!l->tete) l->queue = NULL;
    free(m);
    l->taille--;
    return donnee;
}

void *liste_retirer_queue(Liste *l)
{
    if (!l->tete) return NULL;
    Maillon *precedent = NULL, *m = l->tete;
    while (m->suivant) {
        precedent = m;
        m = m->suivant;
    }
    void *donnee = m->donnee;
    if (precedent) precedent->suivant = NULL;
    else l->tete = NULL;
    l->queue = precedent;
    free(m);
    l->taille--;
    return donnee;
}

int liste_supprimer(Liste *l, const void *donnee)
{
    Maillon *precedent = NULL, *m = l->tete;
    while (m && m->donnee != donnee) {
        precedent = m;
        m = m->suivant;
    }
    if (!m) return 0;
    if (precedent) precedent->suivant = m->suivant;
    else l->tete = m->suivant;
    if (l->queue == m) l->queue = precedent;
    free(m);
    l->taille--;
    return 1;
}

int liste_contient(const Liste *l, const void *donnee)
{
    for (const Maillon *m = l->tete; m; m = m->suivant)
        if (m->donnee == donnee) return 1;
    return 0;
}

void *liste_chercher(const Liste *l, int (*correspond)(const void *donnee, const void *cle),
                     const void *cle)
{
    for (const Maillon *m = l->tete; m; m = m->suivant)
        if (correspond(m->donnee, cle)) return m->donnee;
    return NULL;
}

void liste_vider(Liste *l, void (*liberer)(void *donnee))
{
    while (l->tete) {
        void *donnee = liste_retirer_tete(l);
        if (liberer) liberer(donnee);
    }
}
