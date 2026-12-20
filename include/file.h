#ifndef FILE_H
#define FILE_H

/* File generique (FIFO) : files d'attente des stations, commandes standard en attente. */

typedef struct ElementFile {
    void *donnee;
    struct ElementFile *suivant;
} ElementFile;

typedef struct {
    ElementFile *tete;
    ElementFile *queue;
    int taille;
} File;

void  file_init(File *f);
int   file_est_vide(const File *f);
int   file_taille(const File *f);
int   file_enfiler(File *f, void *donnee);
void *file_defiler(File *f);
void *file_tete(const File *f);
int   file_contient(const File *f, const void *donnee);
int   file_retirer(File *f, const void *donnee); /* retrait au milieu (panne, depart) */
void  file_vider(File *f, void (*liberer)(void *donnee));

#endif /* FILE_H */
