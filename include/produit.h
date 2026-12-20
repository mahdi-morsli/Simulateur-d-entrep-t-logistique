#ifndef PRODUIT_H
#define PRODUIT_H

#include "types.h"
#include "liste.h"

struct Produit {
    char reference[16];
    char nom[64];
    double poids;                 /* poids unitaire en kg */
    CATEGORIE_PRODUIT categorie;
    Position etagere;             /* case S ou le produit est range */
    Position prelevement;         /* case v voisine, ou le robot s'arrete */
    int stock;                    /* stock reel, diminue a chaque prise */
    int reserve;                  /* unites deja promises a des commandes acceptees */
};

Produit    *produit_creer(const char *reference, const char *nom, double poids,
                          CATEGORIE_PRODUIT categorie, Position etagere,
                          Position prelevement, int stock);
void        produit_liberer(void *p);
Produit    *produit_chercher(const Liste *catalogue, const char *reference);
int         produit_disponible(const Produit *p);   /* stock - reserve */
int         produit_categorie_depuis_texte(const char *s, CATEGORIE_PRODUIT *c);
const char *produit_categorie_nom(CATEGORIE_PRODUIT c);

#endif /* PRODUIT_H */
