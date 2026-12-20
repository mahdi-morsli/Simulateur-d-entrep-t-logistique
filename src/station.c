#include "station.h"
#include "entrepot.h"
#include "robot.h"
#include "trajet.h"
#include "commande.h"
#include "config.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

Station *station_creer(TYPE_CASE type, int numero, Position pos, Position acces)
{
    Station *s = calloc(1, sizeof *s);
    if (!s) return NULL;
    snprintf(s->id, sizeof s->id, "%c%d", type == STATION_PREPARATION ? 'P' : 'C', numero);
    s->type = type;
    s->numero = numero;
    s->pos = pos;
    s->acces = acces;
    file_init(&s->file);
    s->present = NULL;
    s->commandes_actives = 0;
    return s;
}

void station_liberer(void *station)
{
    Station *s = station;
    if (!s) return;
    file_vider(&s->file, NULL);
    free(s);
}

int station_rejoindre(Station *s, Robot *r)
{
    if (file_contient(&s->file, r)) return 1;
    if (file_taille(&s->file) >= CAPACITE_FILE_STATION) return 0;
    if (!file_enfiler(&s->file, r)) return 0;
    r->station_cible = s;
    return 1;
}

void station_quitter_file(Station *s, Robot *r)
{
    if (!s) return;
    file_retirer(&s->file, r);
    if (r->station_cible == s) r->station_cible = NULL;
}

int station_admet(const Station *s, const Robot *r)
{
    return s->present == NULL && file_tete(&s->file) == r;
}

/* Longueur de la file d'attente d'une station de preparation : robots deja dans
 * la file, plus robots en mission qui viendront y deposer, plus commandes lancees
 * qui n'ont pas encore de robot. */
int station_charge_attendue(const Entrepot *e, const Station *s)
{
    int n = file_taille(&s->file) + (s->present ? 1 : 0);
    for (const Maillon *m = e->robots.tete; m; m = m->suivant) {
        const Robot *r = m->donnee;
        if (r->commande && r->commande->station == s && r->station_cible != s && r->station_presente != s) n++;
    }
    for (const Maillon *m = e->commandes_en_preparation.tete; m; m = m->suivant) {
        const Commande *c = m->donnee;
        if (c->station == s && c->robots_actifs == 0) n++;
    }
    return n;
}

Station *station_choisir_preparation(const Entrepot *e)
{
    /* File d'attente la plus courte ; a egalite, le plus petit numero (ordre de lecture). */
    Station *meilleure = NULL;
    int meilleure_file = 0;
    for (const Maillon *m = e->stations.tete; m; m = m->suivant) {
        Station *s = m->donnee;
        if (s->type != STATION_PREPARATION) continue;
        int f = station_charge_attendue(e, s);
        if (!meilleure || f < meilleure_file) {
            meilleure = s;
            meilleure_file = f;
        }
    }
    return meilleure;
}

/* Robots (autres que r) qui se dirigent vers la station de charge s sans etre encore dans sa file. */
static int robots_en_route(const Entrepot *e, const Station *s, const Robot *r)
{
    int n = 0;
    for (const Maillon *m = e->robots.tete; m; m = m->suivant) {
        const Robot *x = m->donnee;
        if (x != r && x->station_charge == s && x->station_cible != s && x->station_presente != s) n++;
    }
    return n;
}

Station *station_choisir_charge(Entrepot *e, const Robot *r)
{
    /* Station dont la file n'est pas pleine, en minimisant distance + attente estimee. */
    Station *meilleure = NULL;
    long meilleur_score = 0;
    for (const Maillon *m = e->stations.tete; m; m = m->suivant) {
        Station *s = m->donnee;
        if (s->type != STATION_CHARGE) continue;
        if (file_taille(&s->file) >= CAPACITE_FILE_STATION) continue;
        int d = trajet_distance(e, r->pos, s->pos);
        if (d < 0) continue;
        int occupants = file_taille(&s->file) + (s->present ? 1 : 0) + robots_en_route(e, s, r);
        long score = d + 20L * occupants;
        if (!meilleure || score < meilleur_score) {
            meilleure = s;
            meilleur_score = score;
        }
    }
    return meilleure;
}

Station *station_parking_libre(Entrepot *e, const Robot *r)
{
    Station *meilleure = NULL;
    int meilleure_distance = 0;
    for (const Maillon *m = e->stations.tete; m; m = m->suivant) {
        Station *s = m->donnee;
        if (s->type != STATION_CHARGE || s->present || !file_est_vide(&s->file)) continue;
        if (robots_en_route(e, s, r) > 0) continue;
        int d = trajet_distance(e, r->pos, s->pos);
        if (d < 0) continue;
        if (!meilleure || d < meilleure_distance) {
            meilleure = s;
            meilleure_distance = d;
        }
    }
    return meilleure;
}

Station *station_chercher(const Entrepot *e, const char *id)
{
    for (const Maillon *m = e->stations.tete; m; m = m->suivant) {
        Station *s = m->donnee;
        if (strcmp(s->id, id) == 0) return s;
    }
    return NULL;
}
