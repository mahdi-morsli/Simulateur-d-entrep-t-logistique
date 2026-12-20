#ifndef COMMANDE_H
#define COMMANDE_H

#include "types.h"
#include "liste.h"

struct LigneCommande {
    Produit *produit;
    int quantite;    /* quantite demandee */
    int affectee;    /* unites deja confiees a un robot */
    int deposee;     /* unites deja deposees a la station */
};

struct Commande {
    char id[16];
    int tick_arrivee;
    PRIORITE priorite;
    int echeance;
    Liste lignes;            /* LigneCommande* */
    Station *station;        /* station de preparation affectee au lancement */
    ETAT_COMMANDE etat;
    int tick_lancement;
    int tick_fin;
    int robots_actifs;       /* robots en mission pour cette commande */
};

Commande      *commande_creer(const char *id, int tick_arrivee, PRIORITE priorite, int echeance);
void           commande_liberer(void *commande);
int            commande_ajouter_ligne(Commande *c, Produit *p, int quantite);
int            commande_reste_a_affecter(const Commande *c);
int            commande_est_complete(const Commande *c);
LigneCommande *commande_ligne_a_deposer(Commande *c, const Produit *p);
int            comparer_tick_arrivee(const void *a, const void *b);
int            comparer_echeance(const void *a, const void *b);
const char    *commande_etat_nom(ETAT_COMMANDE e);
const char    *commande_priorite_nom(PRIORITE p);

/* Fonctions qui agissent sur l'entrepot */
void      commandes_arrivees(Entrepot *e);          /* commandes dont le tick est atteint */
void      commande_terminer(Entrepot *e, Commande *c);
Commande *commande_chercher(const Entrepot *e, const char *id);

#endif /* COMMANDE_H */
