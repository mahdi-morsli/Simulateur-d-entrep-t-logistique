#include "entrepot.h"
#include "robot.h"
#include "produit.h"
#include "commande.h"
#include "station.h"
#include "historique.h"
#include "trajet.h"
#include <stdlib.h>
#include <string.h>

void entrepot_init(Entrepot *e)
{
    memset(e, 0, sizeof *e);
    liste_init(&e->robots);
    liste_init(&e->produits);
    liste_init(&e->stations);
    liste_init(&e->commandes_a_venir);
    liste_init(&e->commandes_express);
    file_init(&e->commandes_standard);
    liste_init(&e->commandes_en_preparation);
    liste_init(&e->commandes_terminees);
    liste_double_init(&e->historique);
    journal_init(&e->journal);
}

int entrepot_preparer(Entrepot *e)
{
    int n = carte_nb_cases(&e->carte);
    e->grille_stations = calloc((size_t)n, sizeof *e->grille_stations);
    e->grille_robots = calloc((size_t)n, sizeof *e->grille_robots);
    e->dist_charge = malloc((size_t)n * sizeof *e->dist_charge);
    e->bfs_dist = malloc((size_t)n * sizeof *e->bfs_dist);
    e->bfs_parent = malloc((size_t)n * sizeof *e->bfs_parent);
    e->bfs_file = malloc((size_t)n * sizeof *e->bfs_file);
    if (!e->grille_stations || !e->grille_robots || !e->dist_charge || !e->bfs_dist ||
        !e->bfs_parent || !e->bfs_file)
        return 0;

    for (Maillon *m = e->stations.tete; m; m = m->suivant) {
        Station *s = m->donnee;
        e->grille_stations[carte_index(&e->carte, s->pos)] = s;
    }
    int i = 0;
    for (Maillon *m = e->robots.tete; m; m = m->suivant) ((Robot *)m->donnee)->index = i++;
    e->nb_robots = i;
    e->perimetre = 2 * (e->carte.largeur + e->carte.hauteur);
    trajet_preparer_distances_charge(e);

    /* Longueur du tour qu'un robot refait s'il ne peut pas entrer dans une
     * station de charge (sert de marge de securite pour la batterie). */
    e->boucle = 0;
    for (Maillon *m = e->stations.tete; m; m = m->suivant) {
        Station *s = m->donnee;
        if (s->type != STATION_CHARGE) continue;
        Position apres = carte_suivant_fleche(&e->carte, s->acces);
        int d = trajet_distance(e, apres, s->pos);
        if (d >= 0 && d + 1 > e->boucle) e->boucle = d + 1;
    }
    if (e->boucle == 0) e->boucle = e->perimetre;
    return 1;
}

void entrepot_liberer(Entrepot *e)
{
    liste_vider(&e->robots, robot_liberer);
    liste_vider(&e->produits, produit_liberer);
    liste_vider(&e->stations, station_liberer);
    liste_vider(&e->commandes_a_venir, commande_liberer);
    liste_vider(&e->commandes_express, commande_liberer);
    file_vider(&e->commandes_standard, commande_liberer);
    liste_vider(&e->commandes_en_preparation, commande_liberer);
    liste_vider(&e->commandes_terminees, commande_liberer);
    liste_double_vider(&e->historique, historique_liberer_instantane);
    verificateur_liberer(&e->verificateur);
    journal_fermer(&e->journal);
    carte_liberer(&e->carte);
    free(e->grille_stations);
    free(e->grille_robots);
    free(e->dist_charge);
    free(e->bfs_dist);
    free(e->bfs_parent);
    free(e->bfs_file);
    e->grille_stations = NULL;
    e->grille_robots = NULL;
    e->dist_charge = e->bfs_dist = e->bfs_parent = e->bfs_file = NULL;
}

Robot *entrepot_robot(const Entrepot *e, const char *id)
{
    for (const Maillon *m = e->robots.tete; m; m = m->suivant) {
        Robot *r = m->donnee;
        if (strcmp(r->id, id) == 0) return r;
    }
    return NULL;
}
