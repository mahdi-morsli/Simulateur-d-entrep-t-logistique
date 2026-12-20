#ifndef LISTE_DOUBLE_H
#define LISTE_DOUBLE_H

/* Liste doublement chainee generique : historique des derniers ticks,
 * parcouru en avant (suivant) et en arriere (precedent). */

typedef struct MaillonDouble {
    void *donnee;
    struct MaillonDouble *precedent;
    struct MaillonDouble *suivant;
} MaillonDouble;

typedef struct {
    MaillonDouble *tete;
    MaillonDouble *queue;
    int taille;
} ListeDouble;

void  liste_double_init(ListeDouble *l);
int   liste_double_ajouter_queue(ListeDouble *l, void *donnee);
void *liste_double_retirer_tete(ListeDouble *l);
void  liste_double_vider(ListeDouble *l, void (*liberer)(void *donnee));

#endif /* LISTE_DOUBLE_H */
