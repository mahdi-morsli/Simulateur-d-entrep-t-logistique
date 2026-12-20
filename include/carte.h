#ifndef CARTE_H
#define CARTE_H

#include <stddef.h>
#include "types.h"

/* Carte de l'entrepot : tableau 2D alloue dynamiquement (cases[y][x]). */
typedef struct {
    int largeur;
    int hauteur;
    TYPE_CASE **cases;
} Carte;

int       carte_allouer(Carte *c, int largeur, int hauteur);
void      carte_liberer(Carte *c);

int       carte_dans(const Carte *c, Position p);
TYPE_CASE carte_type(const Carte *c, Position p);
int       carte_index(const Carte *c, Position p);
int       carte_nb_cases(const Carte *c);

int       case_est_fleche(TYPE_CASE t);    /* case de circulation : > < ^ v */
int       case_est_station(TYPE_CASE t);
int       carte_symbole_vers_type(char s, TYPE_CASE *t);
char      carte_type_vers_symbole(TYPE_CASE t);

Position  carte_suivant_fleche(const Carte *c, Position p);
int       carte_peut_descendre(const Carte *c, Position p); /* couloir haut au-dessus d'une allee */
int       carte_dans_allee(const Carte *c, Position p);     /* case v d'une allee descendante */
int       carte_est_acces(const Carte *c, Position p);      /* colonne de retour ou couloir bas */
int       carte_trouver_acces(const Carte *c, Position station, Position *acces);
int       carte_trouver_prelevement(const Carte *c, Position etagere, Position *prelevement);

/* Verifie l'organisation imposee par le sujet. En cas d'erreur, renvoie 0 et
 * remplit le numero de ligne du fichier carte.txt et le message. */
int       carte_valider(const Carte *c, int *ligne, char *message, size_t taille);

#endif /* CARTE_H */
