#ifndef AFFICHAGE_H
#define AFFICHAGE_H

#include "types.h"
#include "historique.h"

/* Affichage dans le terminal avec les sequences d'echappement ANSI.
 * `instantane` NULL : etat courant ; sinon etat enregistre dans l'historique. */
void affichage_rendu(const Entrepot *e, const Instantane *instantane, int en_pause,
                     int delai_ms, const char *message);
void affichage_detail_robot(const Entrepot *e, const Robot *r, char *tampon, int taille);
void affichage_detail_commande(const Commande *c, char *tampon, int taille);
void affichage_effacer_ecran(void);
void affichage_curseur(int visible);   /* 0 : cache le curseur pendant la lecture continue */

#endif /* AFFICHAGE_H */
