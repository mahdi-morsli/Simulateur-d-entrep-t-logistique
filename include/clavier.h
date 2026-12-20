#ifndef CLAVIER_H
#define CLAVIER_H

/* Petite couche dependante du systeme (terminal) :
 *  - lecture d'une touche sans bloquer pendant la lecture continue,
 *  - attente en millisecondes,
 *  - activation des couleurs ANSI sous Windows.
 * Le C standard ne permet ni l'un ni l'autre : on utilise POSIX (Linux, macOS,
 * WSL) ou conio/windows.h (MinGW). Sans ces API, la lecture continue ne peut
 * pas etre interrompue, mais le mode pas a pas fonctionne toujours. */

void clavier_initialiser(void);
void clavier_mode_direct(int actif);  /* 1 : touches lues sans Entree ni echo */
int  clavier_touche(void);            /* 0 si aucune touche appuyee */
void clavier_attendre_ms(int ms);
int  clavier_largeur_terminal(void);  /* nombre de colonnes, 0 si inconnu */

#endif /* CLAVIER_H */
