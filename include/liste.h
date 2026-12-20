#ifndef LISTE_H
#define LISTE_H

/* Liste simplement chainee generique (donnees de type void*).
 * Utilisee pour : robots, catalogue de produits, lignes de commande,
 * trajet d'un robot (cases retirees en tete), stations, commandes. */

typedef struct Maillon {
    void *donnee;
    struct Maillon *suivant;
} Maillon;

typedef struct {
    Maillon *tete;
    Maillon *queue;
    int taille;
} Liste;

void  liste_init(Liste *l);
int   liste_est_vide(const Liste *l);
int   liste_taille(const Liste *l);
int   liste_ajouter_tete(Liste *l, void *donnee);
int   liste_ajouter_queue(Liste *l, void *donnee);
void *liste_tete(const Liste *l);
void *liste_retirer_tete(Liste *l);
void *liste_retirer_queue(Liste *l);
int   liste_supprimer(Liste *l, const void *donnee);   /* retire le maillon, ne libere pas la donnee */
int   liste_contient(const Liste *l, const void *donnee);
void *liste_chercher(const Liste *l, int (*correspond)(const void *donnee, const void *cle),
                     const void *cle);
void  liste_vider(Liste *l, void (*liberer)(void *donnee)); /* liberer peut etre NULL */

#endif /* LISTE_H */
