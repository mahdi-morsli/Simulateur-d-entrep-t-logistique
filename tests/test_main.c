/* Programme de test : make test
 * Verifie les structures de donnees (liste, liste triee, pile, file, liste
 * double), la lecture de fichiers valides et invalides, les trajets, le
 * verificateur et l'historique. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "liste.h"
#include "liste_triee.h"
#include "liste_double.h"
#include "pile.h"
#include "file.h"
#include "entrepot.h"
#include "fichiers.h"
#include "trajet.h"
#include "robot.h"
#include "station.h"
#include "simulation.h"
#include "historique.h"
#include "statistiques.h"
#include "config.h"

static int nb_tests = 0, nb_echecs = 0;

#define VERIFIER(condition)                                                              \
    do {                                                                                 \
        nb_tests++;                                                                      \
        if (!(condition)) {                                                              \
            nb_echecs++;                                                                 \
            printf("  ECHEC ligne %d : %s\n", __LINE__, #condition);                     \
        }                                                                                \
    } while (0)

static int entiers[10] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9 };

static int cmp_entiers(const void *a, const void *b)
{
    int x = *(const int *)a, y = *(const int *)b;
    return (x > y) - (x < y);
}
static int egal_entier(const void *donnee, const void *cle) { return *(const int *)donnee == *(const int *)cle; }

static void test_liste(void)
{
    printf("Liste simplement chainee\n");
    Liste l;
    liste_init(&l);
    VERIFIER(liste_est_vide(&l) && liste_taille(&l) == 0);
    VERIFIER(liste_ajouter_queue(&l, &entiers[1]));
    VERIFIER(liste_ajouter_queue(&l, &entiers[2]));
    VERIFIER(liste_ajouter_tete(&l, &entiers[0]));
    VERIFIER(liste_taille(&l) == 3 && liste_tete(&l) == &entiers[0] && l.queue->donnee == &entiers[2]);
    int cle = 2;
    VERIFIER(liste_chercher(&l, egal_entier, &cle) == &entiers[2]);
    cle = 7;
    VERIFIER(liste_chercher(&l, egal_entier, &cle) == NULL);
    VERIFIER(liste_supprimer(&l, &entiers[2]) && l.queue->donnee == &entiers[1]); /* suppression en queue */
    VERIFIER(!liste_supprimer(&l, &entiers[9]));
    VERIFIER(liste_retirer_tete(&l) == &entiers[0]);
    VERIFIER(liste_retirer_queue(&l) == &entiers[1] && liste_est_vide(&l) && l.queue == NULL);
    VERIFIER(liste_retirer_tete(&l) == NULL);
    for (int i = 0; i < 5; i++) liste_ajouter_queue(&l, malloc(sizeof(int)));
    liste_vider(&l, free); /* liberation */
    VERIFIER(liste_est_vide(&l) && l.tete == NULL && l.queue == NULL);
}

static void test_liste_triee(void)
{
    printf("Liste triee\n");
    Liste l;
    liste_init(&l);
    int ordre[] = { 5, 1, 8, 3, 3, 9, 0 };
    for (int i = 0; i < 7; i++) liste_inserer_triee(&l, &entiers[ordre[i]], cmp_entiers);
    VERIFIER(liste_taille(&l) == 7 && liste_est_triee(&l, cmp_entiers));
    VERIFIER(liste_tete(&l) == &entiers[0] && l.queue->donnee == &entiers[9]);
    /* stabilite : a cle egale, ordre d'insertion conserve */
    int a = 4, b = 4;
    liste_inserer_triee(&l, &a, cmp_entiers);
    liste_inserer_triee(&l, &b, cmp_entiers);
    Maillon *m = l.tete;
    while (m && m->donnee != &a) m = m->suivant;
    VERIFIER(m && m->suivant && m->suivant->donnee == &b);
    liste_vider(&l, NULL);
    VERIFIER(liste_est_vide(&l));
}

static void test_pile(void)
{
    printf("Pile\n");
    Pile p;
    pile_init(&p);
    VERIFIER(pile_est_vide(&p) && pile_depiler(&p) == NULL);
    pile_empiler(&p, &entiers[1]);
    pile_empiler(&p, &entiers[2]);
    pile_empiler(&p, &entiers[3]);
    VERIFIER(p.taille == 3 && pile_sommet(&p) == &entiers[3]);
    VERIFIER(pile_depiler(&p) == &entiers[3]); /* dernier entre, premier sorti */
    VERIFIER(pile_depiler(&p) == &entiers[2]);
    pile_vider(&p, NULL);
    VERIFIER(pile_est_vide(&p) && p.taille == 0);
}

static void test_file(void)
{
    printf("File\n");
    File f;
    file_init(&f);
    VERIFIER(file_est_vide(&f) && file_defiler(&f) == NULL);
    for (int i = 1; i <= 4; i++) file_enfiler(&f, &entiers[i]);
    VERIFIER(file_taille(&f) == 4 && file_tete(&f) == &entiers[1]);
    VERIFIER(file_contient(&f, &entiers[3]) && !file_contient(&f, &entiers[7]));
    VERIFIER(file_retirer(&f, &entiers[4]) && f.queue->donnee == &entiers[3]); /* retrait en queue */
    VERIFIER(file_retirer(&f, &entiers[2]));                                    /* retrait au milieu */
    VERIFIER(file_defiler(&f) == &entiers[1]);                                  /* premier entre, premier sorti */
    VERIFIER(file_defiler(&f) == &entiers[3] && file_est_vide(&f) && f.queue == NULL);
    file_enfiler(&f, &entiers[5]);
    file_vider(&f, NULL);
    VERIFIER(file_est_vide(&f));
}

static void test_liste_double(void)
{
    printf("Liste doublement chainee\n");
    ListeDouble l;
    liste_double_init(&l);
    for (int i = 0; i < 5; i++) liste_double_ajouter_queue(&l, &entiers[i]);
    VERIFIER(l.taille == 5);
    int ok = 1, i = 0;
    for (MaillonDouble *m = l.tete; m; m = m->suivant, i++) ok &= (m->donnee == &entiers[i]); /* en avant */
    VERIFIER(ok && i == 5);
    ok = 1;
    i = 4;
    for (MaillonDouble *m = l.queue; m; m = m->precedent, i--) ok &= (m->donnee == &entiers[i]); /* en arriere */
    VERIFIER(ok && i == -1);
    VERIFIER(liste_double_retirer_tete(&l) == &entiers[0] && l.tete->precedent == NULL);
    liste_double_vider(&l, NULL);
    VERIFIER(l.taille == 0 && l.tete == NULL && l.queue == NULL);
}

static int charger(Entrepot *e, const char *dossier)
{
    entrepot_init(e);
    if (!scenario_charger(e, dossier)) return 0;
    if (!entrepot_preparer(e)) return 0;
    return simulation_initialiser(e);
}

static void test_lecture(void)
{
    printf("Lecture de fichiers\n");
    Entrepot e;
    VERIFIER(charger(&e, "scenarios/01_exemple"));
    VERIFIER(e.carte.largeur == 20 && e.carte.hauteur == 9);
    VERIFIER(liste_taille(&e.robots) == 3 && liste_taille(&e.produits) == 3 && e.nb_commandes == 3);
    VERIFIER(liste_taille(&e.stations) == 4);
    Station *p2 = station_chercher(&e, "P2"), *c1 = station_chercher(&e, "C1");
    VERIFIER(p2 && p2->pos.x == 10 && p2->pos.y == 8 && p2->acces.x == 10 && p2->acces.y == 7);
    VERIFIER(c1 && c1->pos.x == 0 && c1->pos.y == 3 && c1->acces.x == 1 && c1->acces.y == 3);
    entrepot_liberer(&e);

    const char *invalides[] = { "fleche_incoherente", "reference_inconnue", "ligne_mal_formee",
                                "produit_hors_etagere", "robot_sur_mur", "dimensions_fausses" };
    printf("  (6 messages d'erreur attendus ci-dessous)\n");
    fflush(stdout);
    for (int i = 0; i < 6; i++) {
        char dossier[128];
        snprintf(dossier, sizeof dossier, "scenarios/erreurs/%s", invalides[i]);
        entrepot_init(&e);
        VERIFIER(scenario_charger(&e, dossier) == 0);
        entrepot_liberer(&e);
    }
    entrepot_init(&e);
    VERIFIER(scenario_charger(&e, "scenarios/dossier_inexistant") == 0);
    entrepot_liberer(&e);
}

static void test_trajet(void)
{
    printf("Trajets\n");
    Entrepot e;
    VERIFIER(charger(&e, "scenarios/01_exemple"));
    /* Exemple du sujet : R02 en (8,1) prend le vase en (13,4) depuis (12,4),
     * puis le depose a P2 (10,8) : 13 deplacements. */
    Position depart = { 8, 1 }, prelevement = { 12, 4 }, p2 = { 10, 8 };
    Liste t;
    liste_init(&t);
    int d1 = trajet_calculer(&e, depart, prelevement, &t);
    VERIFIER(d1 == 7 && liste_taille(&t) == 7); /* 4 vers la droite, 3 vers le bas */
    Position *premiere = liste_tete(&t);
    VERIFIER(premiere && premiere->x == 9 && premiere->y == 1);
    int d2 = trajet_distance(&e, prelevement, p2);
    VERIFIER(d1 + d2 == 13);
    /* Etagere a gauche du robot : il doit faire le tour de l'entrepot. */
    Position vis = { 3, 2 };
    VERIFIER(trajet_distance(&e, depart, vis) > 20);
    trajet_vider(&t);
    entrepot_liberer(&e);
}

static void test_verificateur(void)
{
    printf("Verificateur\n");
    Entrepot e;
    VERIFIER(charger(&e, "scenarios/01_exemple"));
    Robot *r1 = entrepot_robot(&e, "R01"), *r2 = entrepot_robot(&e, "R02");
    /* Deplacement legal : R02 avance d'une case vers la droite. */
    r2->pos.x = 9;
    verificateur_controler(&e.verificateur, &e);
    VERIFIER(e.verificateur.erreurs == 0);
    /* Deplacement interdit : R02 recule contre la fleche. */
    e.tick = 1;
    r2->pos.x = 8;
    verificateur_controler(&e.verificateur, &e);
    VERIFIER(e.verificateur.erreurs == 1);
    /* Deux robots sur la meme case (et teleportation). */
    e.tick = 2;
    r1->pos = r2->pos;
    verificateur_controler(&e.verificateur, &e);
    VERIFIER(e.verificateur.erreurs >= 3);
    entrepot_liberer(&e);

    /* Simulation complete de l'exemple : zero erreur. */
    VERIFIER(charger(&e, "scenarios/01_exemple"));
    while (!simulation_terminee(&e)) simulation_tick(&e);
    VERIFIER(e.verificateur.erreurs == 0 && e.stats.terminees == 3 && e.stats.pannes == 0);
    entrepot_liberer(&e);
}

static void test_historique(void)
{
    printf("Historique et determinisme\n");
    Entrepot e;
    VERIFIER(charger(&e, "scenarios/02_petit"));
    for (int i = 0; i < 400 && !simulation_terminee(&e); i++) simulation_tick(&e);
    VERIFIER(e.historique.taille == TAILLE_HISTORIQUE);
    const Instantane *dernier = e.historique.queue->donnee;
    const Instantane *premier = e.historique.tete->donnee;
    VERIFIER(dernier->tick == e.tick && premier->tick == e.tick - TAILLE_HISTORIQUE + 1);
    while (!simulation_terminee(&e)) simulation_tick(&e);
    long score1 = statistiques_score(&e);
    int ticks1 = e.tick;
    entrepot_liberer(&e);
    VERIFIER(charger(&e, "scenarios/02_petit"));
    while (!simulation_terminee(&e)) simulation_tick(&e);
    VERIFIER(statistiques_score(&e) == score1 && e.tick == ticks1);
    entrepot_liberer(&e);
}

int main(void)
{
    test_liste();
    test_liste_triee();
    test_pile();
    test_file();
    test_liste_double();
    test_lecture();
    test_trajet();
    test_verificateur();
    test_historique();
    printf("\n%d tests, %d echec(s)\n", nb_tests, nb_echecs);
    return nb_echecs == 0 ? 0 : 1;
}
