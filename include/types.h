#ifndef TYPES_H
#define TYPES_H

/* Enumeres imposes par le sujet.
 * En C, les constantes d'enum partagent un seul espace de noms : STANDARD et
 * EN_ATTENTE apparaissent dans plusieurs enums du sujet, d'ou les prefixes
 * PRODUIT_, PRIORITE_ et COMMANDE_ sur les doublons. */
typedef enum { MUR, ETAGERE, VERS_HAUT, VERS_BAS, VERS_GAUCHE, VERS_DROITE,
               STATION_PREPARATION, STATION_CHARGE } TYPE_CASE;
typedef enum { LEGER, STANDARD, LOURD } TYPE_ROBOT;
typedef enum { LIBRE, EN_MISSION, EN_ATTENTE, EN_CHARGE, EN_PANNE } ETAT_ROBOT;
typedef enum { PRODUIT_STANDARD, FRAGILE, VOLUMINEUX } CATEGORIE_PRODUIT;
typedef enum { PRIORITE_STANDARD, EXPRESS } PRIORITE;
typedef enum { A_VENIR, COMMANDE_EN_ATTENTE, EN_PREPARATION, TERMINEE, EN_RETARD,
               REFUSEE } ETAT_COMMANDE;

/* x = colonne (0 a gauche), y = ligne (0 en haut) */
typedef struct { int x; int y; } Position;

static inline int position_egale(Position a, Position b) { return a.x == b.x && a.y == b.y; }

/* Declarations anticipees : les structures sont definies dans leur module. */
typedef struct Robot Robot;
typedef struct Produit Produit;
typedef struct Commande Commande;
typedef struct LigneCommande LigneCommande;
typedef struct Station Station;
typedef struct Entrepot Entrepot;

#endif /* TYPES_H */
