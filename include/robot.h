#ifndef ROBOT_H
#define ROBOT_H

#include "types.h"
#include "liste.h"
#include "pile.h"

/* Un arret d'une tournee : une case de prelevement et le produit a y prendre. */
typedef struct {
    Position case_prelevement;
    Produit *produit;
    LigneCommande *ligne;   /* ligne de commande servie par cet arret */
    int quantite;           /* unites restant a prendre ici */
    int rang;               /* ordre de passage sur le circuit (cle de tri) */
} Arret;

struct Robot {
    char id[16];
    TYPE_ROBOT type;
    ETAT_ROBOT etat;
    Position pos;
    double batterie;            /* en % */
    double charge;              /* kg transportes */
    Pile bac;                   /* Produit* : le dernier pris est au sommet */
    Liste arrets;               /* Arret* : liste triee des arrets restants */
    Liste trajet;               /* Position* : cases restantes jusqu'au but */
    long distance;              /* cases parcourues depuis le debut */

    int index;                  /* rang dans la liste des robots (ordre du fichier) */
    Commande *commande;         /* mission en cours (NULL si aucune) */
    Station *station_cible;     /* station dans la file de laquelle le robot attend */
    Station *station_charge;    /* station de charge visee (recharge ou garage) */
    Station *station_presente;  /* station ou le robot se trouve (NULL sur le circuit) */
    int doit_charger;           /* 1 : le robot doit aller se recharger */
    int dernier_deplacement;    /* tick du dernier deplacement (robot lourd) */
    Position but_trajet;        /* but pour lequel `trajet` a ete calcule */
    int *dist;                  /* distances depuis le robot (affectation), W*H cases */
};

Robot      *robot_creer(const char *id, TYPE_ROBOT type, Position pos, double batterie,
                        int nb_cases);
void        robot_liberer(void *robot);
double      robot_charge_max(TYPE_ROBOT t);
double      robot_consommation(TYPE_ROBOT t);       /* % par case */
int         robot_peut_porter(const Robot *r, const Produit *p);
int         robot_type_depuis_texte(const char *s, TYPE_ROBOT *t);
const char *robot_type_nom(TYPE_ROBOT t);
const char *robot_etat_nom(ETAT_ROBOT e);
char        robot_symbole(const Robot *r);          /* caractere affiche sur la carte */
int         comparer_arrets(const void *a, const void *b);
void        robot_vider_trajet(Robot *r);

#endif /* ROBOT_H */
