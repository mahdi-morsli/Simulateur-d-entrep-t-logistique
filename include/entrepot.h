#ifndef ENTREPOT_H
#define ENTREPOT_H

#include "types.h"
#include "carte.h"
#include "liste.h"
#include "file.h"
#include "liste_double.h"
#include "journal.h"
#include "verificateur.h"

typedef struct {
    long terminees;              /* y compris celles en retard */
    long en_retard;
    long refusees;
    long pannes;
    long somme_temps_preparation; /* somme de (tick_fin - tick_arrivee) */
} Statistiques;

struct Entrepot {
    Carte carte;                 /* tableau 2D dynamique */
    Liste robots;                /* Robot*  (ordre du fichier) */
    Liste produits;              /* Produit* : catalogue */
    Liste stations;              /* Station* (ordre de lecture de la carte) */

    Liste commandes_a_venir;     /* Commande* triee par tick d'arrivee */
    Liste commandes_express;     /* Commande* express en attente, triee par echeance */
    File  commandes_standard;    /* Commande* standard en attente (FIFO) */
    Liste commandes_en_preparation;
    Liste commandes_terminees;   /* terminees, en retard et refusees */

    ListeDouble historique;      /* Instantane* : derniers ticks */
    int tick;
    Statistiques stats;
    Verificateur verificateur;
    Journal journal;

    /* Tableaux de travail alloues aux dimensions de la carte */
    Station **grille_stations;   /* station presente sur chaque case (ou NULL) */
    Robot   **grille_robots;     /* occupation des cases au debut du tick */
    int *dist_charge;            /* distance de chaque case a la station de charge la plus proche */
    int *bfs_dist;
    int *bfs_parent;
    int *bfs_file;

    int nb_robots;
    int nb_commandes;
    int perimetre;               /* longueur d'un tour complet (estimation) */
    int boucle;                  /* plus long tour pour revenir devant une station de charge */
    int ticks_sans_progres;
    int progres;                 /* 1 si un robot a agi pendant le tick */
    int bloque;                  /* 1 si un blocage a ete detecte */
};

void   entrepot_init(Entrepot *e);
int    entrepot_preparer(Entrepot *e);   /* apres lecture : tableaux de travail */
void   entrepot_liberer(Entrepot *e);
Robot *entrepot_robot(const Entrepot *e, const char *id);

#endif /* ENTREPOT_H */
