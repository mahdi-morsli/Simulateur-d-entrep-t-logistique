#include "trajet.h"
#include "entrepot.h"
#include "station.h"
#include "config.h"
#include <stdlib.h>

void trajet_vider(Liste *trajet) { liste_vider(trajet, free); }

/* Cases atteignables en un deplacement depuis p, vers la destination `cible`.
 * Renvoie le nombre de voisins ecrits dans `voisins` (3 au plus). */
static int voisins(const Entrepot *e, Position p, Position cible, const Station *station_cible,
                   Position voisins[3])
{
    const Carte *c = &e->carte;
    int n = 0;
    TYPE_CASE t = carte_type(c, p);

    /* Dans une station : on ne peut que ressortir vers la case d'acces. */
    if (case_est_station(t)) {
        const Station *s = e->grille_stations[carte_index(c, p)];
        if (s) voisins[n++] = s->acces;
        return n;
    }
    /* 1. Suivre la fleche. */
    Position suivant = carte_suivant_fleche(c, p);
    if (carte_dans(c, suivant) && case_est_fleche(carte_type(c, suivant))) voisins[n++] = suivant;

    /* 2. Sur le couloir haut, tourner vers le bas pour entrer dans une allee. */
    if (carte_peut_descendre(c, p) && t != VERS_BAS) {
        int autorise = RACCOURCIS || (carte_dans_allee(c, cible) && cible.x == p.x);
        if (autorise) {
            Position bas = { p.x, 2 };
            voisins[n++] = bas;
        }
    }
    /* 3. Entrer dans la station de destination depuis sa case d'acces. */
    if (station_cible && position_egale(p, station_cible->acces)) voisins[n++] = station_cible->pos;
    return n;
}

/* Parcours en largeur depuis `depart`. Si `arrivee` est sur la carte, on
 * s'arrete des qu'elle est atteinte. Resultats dans e->bfs_dist / e->bfs_parent. */
static int parcours_largeur(Entrepot *e, Position depart, Position arrivee)
{
    const Carte *c = &e->carte;
    int n = carte_nb_cases(c);
    for (int i = 0; i < n; i++) {
        e->bfs_dist[i] = -1;
        e->bfs_parent[i] = -1;
    }
    const Station *station_cible = NULL;
    int cible_valide = carte_dans(c, arrivee);
    if (cible_valide && case_est_station(carte_type(c, arrivee)))
        station_cible = e->grille_stations[carte_index(c, arrivee)];
    int cible = cible_valide ? carte_index(c, arrivee) : -1;

    int debut = 0, fin = 0;
    int i0 = carte_index(c, depart);
    e->bfs_dist[i0] = 0;
    e->bfs_file[fin++] = i0;
    while (debut < fin) {
        int i = e->bfs_file[debut++];
        if (i == cible) return e->bfs_dist[i];
        Position p = { i % c->largeur, i / c->largeur };
        Position v[3];
        int nv = voisins(e, p, arrivee, station_cible, v);
        for (int k = 0; k < nv; k++) {
            int j = carte_index(c, v[k]);
            if (e->bfs_dist[j] >= 0) continue;
            /* On ne traverse jamais une station qui n'est pas la destination. */
            if (case_est_station(carte_type(c, v[k])) && j != cible) continue;
            e->bfs_dist[j] = e->bfs_dist[i] + 1;
            e->bfs_parent[j] = i;
            e->bfs_file[fin++] = j;
        }
    }
    return cible >= 0 ? e->bfs_dist[cible] : 0;
}

int trajet_distance(Entrepot *e, Position depart, Position arrivee)
{
    if (position_egale(depart, arrivee)) return 0;
    return parcours_largeur(e, depart, arrivee);
}

int trajet_calculer(Entrepot *e, Position depart, Position arrivee, Liste *trajet)
{
    trajet_vider(trajet);
    if (position_egale(depart, arrivee)) return 0;
    int d = parcours_largeur(e, depart, arrivee);
    if (d < 0) return -1;
    /* Remontee des parents : on ajoute chaque case en tete de liste. */
    const Carte *c = &e->carte;
    int i = carte_index(c, arrivee);
    int i0 = carte_index(c, depart);
    while (i != i0) {
        Position *p = malloc(sizeof *p);
        if (!p) {
            trajet_vider(trajet);
            return -1;
        }
        p->x = i % c->largeur;
        p->y = i / c->largeur;
        liste_ajouter_tete(trajet, p);
        i = e->bfs_parent[i];
    }
    return d;
}

void trajet_distances_depuis(Entrepot *e, Position depart, int *dist)
{
    Position aucune = { -1, -1 };
    parcours_largeur(e, depart, aucune);
    int n = carte_nb_cases(&e->carte);
    for (int i = 0; i < n; i++) dist[i] = e->bfs_dist[i];
}

int trajet_distance_prelevement(const Entrepot *e, const int *dist, Position prelevement)
{
    /* Avec la regle de base, le parcours sans destination ne descend pas dans les
     * allees interieures : on y arrive par le haut de l'allee, puis on descend. */
    const Carte *c = &e->carte;
    int meilleure = DISTANCE_INFINIE;
    int d = dist[carte_index(c, prelevement)];
    if (d >= 0) meilleure = d;
    Position haut = { prelevement.x, 1 };
    int dh = dist[carte_index(c, haut)];
    if (dh >= 0 && dh + prelevement.y - 1 < meilleure) meilleure = dh + prelevement.y - 1;
    return meilleure == DISTANCE_INFINIE ? -1 : meilleure;
}

void trajet_preparer_distances_charge(Entrepot *e)
{
    /* Parcours en largeur "a l'envers" depuis toutes les stations de charge :
     * dist_charge[i] = nombre de cases pour entrer dans la station la plus proche. */
    const Carte *c = &e->carte;
    int n = carte_nb_cases(c);
    int *dist = e->dist_charge;
    for (int i = 0; i < n; i++) dist[i] = -1;
    int debut = 0, fin = 0;
    for (Maillon *m = e->stations.tete; m; m = m->suivant) {
        Station *s = m->donnee;
        if (s->type != STATION_CHARGE) continue;
        int i = carte_index(c, s->pos);
        dist[i] = 0;
        e->bfs_file[fin++] = i;
    }
    static const int DX[4] = { 1, 0, -1, 0 };
    static const int DY[4] = { 0, -1, 0, 1 };
    while (debut < fin) {
        int i = e->bfs_file[debut++];
        Position q = { i % c->largeur, i / c->largeur };
        if (case_est_station(carte_type(c, q))) {
            /* On entre dans une station depuis sa case d'acces. */
            Station *s = e->grille_stations[i];
            int j = carte_index(c, s->acces);
            if (dist[j] < 0) {
                dist[j] = dist[i] + 1;
                e->bfs_file[fin++] = j;
            }
            continue;
        }
        /* Predecesseurs : cases dont la fleche pointe vers q. */
        for (int d = 0; d < 4; d++) {
            Position p = { q.x + DX[d], q.y + DY[d] };
            if (!carte_dans(c, p) || !case_est_fleche(carte_type(c, p))) continue;
            if (!position_egale(carte_suivant_fleche(c, p), q)) continue;
            int j = carte_index(c, p);
            if (dist[j] < 0) {
                dist[j] = dist[i] + 1;
                e->bfs_file[fin++] = j;
            }
        }
        /* Predecesseur par descente depuis le couloir haut (raccourci). */
        if (RACCOURCIS && q.y == 2 && carte_type(c, q) == VERS_BAS) {
            Position p = { q.x, 1 };
            int j = carte_index(c, p);
            if (carte_type(c, p) != VERS_BAS && dist[j] < 0) {
                dist[j] = dist[i] + 1;
                e->bfs_file[fin++] = j;
            }
        }
    }
    /* Un robot dans une station de preparation doit d'abord ressortir. */
    for (Maillon *m = e->stations.tete; m; m = m->suivant) {
        Station *s = m->donnee;
        if (s->type == STATION_CHARGE) continue;
        int ja = carte_index(c, s->acces);
        dist[carte_index(c, s->pos)] = dist[ja] >= 0 ? dist[ja] + 1 : -1;
    }
}
