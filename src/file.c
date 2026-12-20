#include "file.h"
#include <stdlib.h>

void file_init(File *f)
{
    f->tete = NULL;
    f->queue = NULL;
    f->taille = 0;
}

int file_est_vide(const File *f) { return f->tete == NULL; }

int file_taille(const File *f) { return f->taille; }

int file_enfiler(File *f, void *donnee)
{
    ElementFile *e = malloc(sizeof *e);
    if (!e) return 0;
    e->donnee = donnee;
    e->suivant = NULL;
    if (f->queue) f->queue->suivant = e;
    else f->tete = e;
    f->queue = e;
    f->taille++;
    return 1;
}

void *file_defiler(File *f)
{
    if (!f->tete) return NULL;
    ElementFile *e = f->tete;
    void *donnee = e->donnee;
    f->tete = e->suivant;
    if (!f->tete) f->queue = NULL;
    free(e);
    f->taille--;
    return donnee;
}

void *file_tete(const File *f) { return f->tete ? f->tete->donnee : NULL; }

int file_contient(const File *f, const void *donnee)
{
    for (const ElementFile *e = f->tete; e; e = e->suivant)
        if (e->donnee == donnee) return 1;
    return 0;
}

int file_retirer(File *f, const void *donnee)
{
    ElementFile *precedent = NULL, *e = f->tete;
    while (e && e->donnee != donnee) {
        precedent = e;
        e = e->suivant;
    }
    if (!e) return 0;
    if (precedent) precedent->suivant = e->suivant;
    else f->tete = e->suivant;
    if (f->queue == e) f->queue = precedent;
    free(e);
    f->taille--;
    return 1;
}

void file_vider(File *f, void (*liberer)(void *donnee))
{
    while (f->tete) {
        void *donnee = file_defiler(f);
        if (liberer) liberer(donnee);
    }
}
