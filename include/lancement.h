#ifndef LANCEMENT_H
#define LANCEMENT_H

/* Si le programme a ete lance par un double-clic (pas de terminal), le relance
 * dans un terminal plein ecran, depuis son propre dossier. Linux uniquement ;
 * ne fait rien si le programme est deja lance depuis un terminal. */
void lancement_terminal(void);

/* Cree le dossier s'il n'existe pas (pour le generateur). Retourne 1 si le dossier existe ensuite. */
int lancement_creer_dossier(const char *chemin);

#endif
