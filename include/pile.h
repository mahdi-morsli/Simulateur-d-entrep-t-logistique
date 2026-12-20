#ifndef PILE_H
#define PILE_H

/* Pile generique (LIFO) : bac d'un robot (le dernier produit pris est au-dessus). */

typedef struct ElementPile {
    void *donnee;
    struct ElementPile *dessous;
} ElementPile;

typedef struct {
    ElementPile *sommet;
    int taille;
} Pile;

void  pile_init(Pile *p);
int   pile_est_vide(const Pile *p);
int   pile_empiler(Pile *p, void *donnee);
void *pile_depiler(Pile *p);
void *pile_sommet(const Pile *p);
void  pile_vider(Pile *p, void (*liberer)(void *donnee));

#endif /* PILE_H */
