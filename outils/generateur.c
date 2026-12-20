/* Generateur de scenarios valides (programme separe du simulateur).
 *
 * Usage : ./generateur <dossier> [largeur hauteur robots produits commandes graine]
 * Exemple : ./generateur scenarios/05_reference 50 20 15 150 500 5
 *
 * Le dossier doit exister (le C standard ne sait pas creer de dossier).
 * Le generateur utilise son propre generateur pseudo-aleatoire (xorshift) pour
 * produire exactement les memes fichiers sur tous les systemes, a graine egale. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { unsigned long long etat; } Aleatoire;

static unsigned long long suivant(Aleatoire *a)
{
    a->etat ^= a->etat << 13;
    a->etat ^= a->etat >> 7;
    a->etat ^= a->etat << 17;
    return a->etat;
}
static int hasard(Aleatoire *a, int min, int max) /* entier dans [min, max] */
{
    if (max <= min) return min;
    return min + (int)(suivant(a) % (unsigned long long)(max - min + 1));
}
static double hasard_reel(Aleatoire *a, double min, double max)
{
    return min + (max - min) * (double)(suivant(a) % 1000000ULL) / 1000000.0;
}

typedef struct { int x, y; } Pos;

typedef struct {
    int W, H;
    char **c;
} Carte;

static int est_allee(const Carte *k, int x) { return x >= 2 && x <= k->W - 2 && k->c[2][x] == 'v'; }

static void construire_carte(Carte *k, Aleatoire *a)
{
    int W = k->W, H = k->H;
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) k->c[y][x] = '#';
    for (int x = 1; x <= W - 2; x++) k->c[1][x] = (x == W - 2) ? 'v' : '>';
    for (int x = 1; x <= W - 2; x++) k->c[H - 2][x] = (x == 1) ? '^' : '<';
    for (int y = 2; y <= H - 3; y++) {
        k->c[y][1] = '^';
        k->c[y][W - 2] = 'v';
    }
    /* Colonnes interieures : motif S v S (comme l'exemple du sujet). */
    for (int x = 2; x <= W - 3; x++) {
        char t = ((x - 2) % 3 == 1) ? 'v' : 'S';
        for (int y = 2; y <= H - 3; y++) k->c[y][x] = t;
    }
    /* Chaque etagere doit toucher exactement une allee : sinon, mur. Quelques
     * murs au hasard dans les rayonnages. */
    for (int y = 2; y <= H - 3; y++) {
        for (int x = 2; x <= W - 3; x++) {
            if (k->c[y][x] != 'S') continue;
            int nb = est_allee(k, x - 1) + est_allee(k, x + 1);
            if (nb != 1 || hasard(a, 1, 100) <= 4) k->c[y][x] = '#';
        }
    }
    /* Stations de preparation sur le bord bas, stations de charge sur le bord gauche. */
    int np = (W - 2) / 10 > 2 ? (W - 2) / 10 : 2;
    for (int i = 0; i < np; i++) {
        int x = 2 + (i * (W - 5)) / np + (W - 5) / (2 * np);
        if (x < 2) x = 2;
        if (x > W - 3) x = W - 3;
        k->c[H - 1][x] = 'P';
    }
    int nc = (H - 4) / 3 > 2 ? (H - 4) / 3 : 2;
    for (int i = 0; i < nc; i++) {
        int y = 2 + (i * (H - 4)) / nc;
        if (y > H - 3) y = H - 3;
        k->c[y][0] = 'C';
    }
}

static FILE *ouvrir(const char *dossier, const char *nom)
{
    char chemin[1024];
    snprintf(chemin, sizeof chemin, "%s/%s", dossier, nom);
    FILE *f = fopen(chemin, "w");
    if (!f) fprintf(stderr, "Impossible de creer %s (le dossier existe-t-il ?)\n", chemin);
    return f;
}

int main(int argc, char **argv)
{
    if (argc < 2) {
        fprintf(stderr, "Usage : %s <dossier> [largeur hauteur robots produits commandes graine]\n", argv[0]);
        return 2;
    }
    const char *dossier = argv[1];
    int W = argc > 2 ? atoi(argv[2]) : 41;
    int H = argc > 3 ? atoi(argv[3]) : 15;
    int nb_robots = argc > 4 ? atoi(argv[4]) : 15;
    int nb_produits = argc > 5 ? atoi(argv[5]) : 120;
    int nb_commandes = argc > 6 ? atoi(argv[6]) : 500;
    unsigned long long graine = argc > 7 ? strtoull(argv[7], NULL, 10) : 1;
    if (W < 8 || H < 6 || nb_robots < 1 || nb_produits < 1 || nb_commandes < 0) {
        fprintf(stderr, "Parametres invalides (largeur >= 8, hauteur >= 6, au moins 1 robot et 1 produit)\n");
        return 2;
    }
    Aleatoire a = { graine * 2654435761ULL + 88172645463325252ULL };

    Carte k = { W, H, NULL };
    k.c = malloc((size_t)H * sizeof *k.c);
    if (!k.c) return 1;
    for (int y = 0; y < H; y++) {
        k.c[y] = malloc((size_t)W + 1);
        if (!k.c[y]) return 1;
        k.c[y][W] = '\0';
    }
    construire_carte(&k, &a);

    /* Listes de cases utiles (tableaux dynamiques) */
    Pos *etageres = malloc((size_t)W * H * sizeof *etageres);
    Pos *circuit = malloc((size_t)W * H * sizeof *circuit);
    if (!etageres || !circuit) return 1;
    int ne = 0, ncir = 0;
    for (int y = 0; y < H; y++) {
        for (int x = 0; x < W; x++) {
            if (k.c[y][x] == 'S') etageres[ne++] = (Pos){ x, y };
            /* depart des robots : couloirs et colonnes exterieures */
            if ((y == 1 || y == H - 2 || x == 1 || x == W - 2) && strchr("<>^v", k.c[y][x]))
                circuit[ncir++] = (Pos){ x, y };
        }
    }
    if (ne == 0) { fprintf(stderr, "Carte sans etagere\n"); return 1; }
    if (nb_robots > ncir) nb_robots = ncir;

    /* carte.txt */
    FILE *f = ouvrir(dossier, "carte.txt");
    if (!f) return 1;
    fprintf(f, "%d %d\n", W, H);
    for (int y = 0; y < H; y++) fprintf(f, "%s\n", k.c[y]);
    fclose(f);

    /* produits.csv */
    char (*categorie)[12] = malloc((size_t)nb_produits * sizeof *categorie);
    double *poids = malloc((size_t)nb_produits * sizeof *poids);
    int *stock = malloc((size_t)nb_produits * sizeof *stock);
    if (!categorie || !poids || !stock) return 1;
    f = ouvrir(dossier, "produits.csv");
    if (!f) return 1;
    fprintf(f, "reference;nom;poids_kg;categorie;x;y;stock\n");
    for (int i = 0; i < nb_produits; i++) {
        int t = hasard(&a, 1, 100);
        Pos p = etageres[hasard(&a, 0, ne - 1)];
        if (t <= 78) {
            strcpy(categorie[i], "STANDARD");
            poids[i] = hasard_reel(&a, 0.1, 8.0);
            stock[i] = hasard(&a, 40, 250);
        } else if (t <= 90) { /* 12 % de fragiles */
            strcpy(categorie[i], "FRAGILE");
            poids[i] = hasard_reel(&a, 0.2, 5.0);
            stock[i] = hasard(&a, 20, 120);
        } else {
            strcpy(categorie[i], "VOLUMINEUX");
            poids[i] = hasard_reel(&a, 15.0, 90.0);
            stock[i] = hasard(&a, 10, 40);
        }
        fprintf(f, "P%04d;Produit %d;%.2f;%s;%d;%d;%d\n", i + 1, i + 1, poids[i], categorie[i], p.x, p.y, stock[i]);
    }
    fclose(f);

    /* robots.csv : au moins un robot lourd */
    f = ouvrir(dossier, "robots.csv");
    if (!f) return 1;
    fprintf(f, "id;type;x;y;batterie\n");
    for (int i = 0; i < nb_robots; i++) {
        /* tirage d'une case de depart libre (on retire la case tiree du tableau) */
        int j = hasard(&a, 0, ncir - 1);
        Pos p = circuit[j];
        circuit[j] = circuit[--ncir];
        int t = hasard(&a, 1, 100);
        const char *type = (i == 0) ? "LOURD" : t <= 30 ? "LEGER" : t <= 75 ? "STANDARD" : "LOURD";
        fprintf(f, "R%02d;%s;%d;%d;%d\n", i + 1, type, p.x, p.y, hasard(&a, 60, 100));
    }
    fclose(f);

    /* commandes.csv : arrivees croissantes, 20 % d'express */
    f = ouvrir(dossier, "commandes.csv");
    if (!f) return 1;
    fprintf(f, "id;tick_arrivee;priorite;echeance;lignes\n");
    /* Rythme d'arrivee : chaque robot fait environ une commande par tour et demi
     * d'entrepot ; on laisse un peu de marge pour que les commandes soient
     * realisables a temps. */
    int tour = 2 * (W + H);
    int ecart = (5 * tour) / (2 * nb_robots) + 2;
    int tick = 0;
    for (int i = 0; i < nb_commandes; i++) {
        tick += hasard(&a, 0, 2 * ecart);
        int express = hasard(&a, 1, 100) <= 20;
        int echeance = tick + (express ? 3 * tour : 6 * tour) + hasard(&a, 0, tour);
        int nb_lignes = hasard(&a, 1, 3);
        int deja[3] = { -1, -1, -1 };
        fprintf(f, "C%04d;%d;%s;%d;", i + 1, tick, express ? "EXPRESS" : "STANDARD", echeance);
        for (int l = 0; l < nb_lignes; l++) {
            int p;
            do p = hasard(&a, 0, nb_produits - 1);
            while (p == deja[0] || p == deja[1]);
            deja[l] = p;
            int q = strcmp(categorie[p], "VOLUMINEUX") == 0 ? 1
                  : strcmp(categorie[p], "FRAGILE") == 0 ? hasard(&a, 1, 2) : hasard(&a, 1, 4);
            fprintf(f, "%sP%04dx%d", l ? "|" : "", p + 1, q);
        }
        fprintf(f, "\n");
    }
    fclose(f);

    printf("Scenario genere dans %s : carte %d x %d, %d robots, %d produits, %d commandes (graine %llu)\n",
           dossier, W, H, nb_robots, nb_produits, nb_commandes, graine);
    for (int y = 0; y < H; y++) free(k.c[y]);
    free(k.c);
    free(etageres);
    free(circuit);
    free(categorie);
    free(poids);
    free(stock);
    return 0;
}
