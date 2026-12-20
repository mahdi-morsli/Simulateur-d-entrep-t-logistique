#include "robot.h"
#include "produit.h"
#include "trajet.h"
#include <stdlib.h>
#include <string.h>

Robot *robot_creer(const char *id, TYPE_ROBOT type, Position pos, double batterie, int nb_cases)
{
    Robot *r = calloc(1, sizeof *r);
    if (!r) return NULL;
    r->dist = malloc((size_t)nb_cases * sizeof *r->dist);
    if (!r->dist) {
        free(r);
        return NULL;
    }
    strncpy(r->id, id, sizeof r->id - 1);
    r->type = type;
    r->etat = LIBRE;
    r->pos = pos;
    r->batterie = batterie;
    r->charge = 0.0;
    pile_init(&r->bac);
    liste_init(&r->arrets);
    liste_init(&r->trajet);
    r->distance = 0;
    r->commande = NULL;
    r->station_cible = NULL;
    r->station_charge = NULL;
    r->station_presente = NULL;
    r->doit_charger = 0;
    r->dernier_deplacement = -2; /* un robot lourd peut bouger des le tick 0 */
    r->but_trajet.x = -1;
    r->but_trajet.y = -1;
    return r;
}

void robot_vider_trajet(Robot *r)
{
    trajet_vider(&r->trajet);
    r->but_trajet.x = -1;
    r->but_trajet.y = -1;
}

void robot_liberer(void *robot)
{
    Robot *r = robot;
    if (!r) return;
    pile_vider(&r->bac, NULL);        /* les produits appartiennent au catalogue */
    liste_vider(&r->arrets, free);
    trajet_vider(&r->trajet);
    free(r->dist);
    free(r);
}

double robot_charge_max(TYPE_ROBOT t)
{
    switch (t) {
    case LEGER: return 10.0;
    case STANDARD: return 40.0;
    case LOURD: return 150.0;
    }
    return 0.0;
}

double robot_consommation(TYPE_ROBOT t)
{
    switch (t) {
    case LEGER: return 0.1;
    case STANDARD: return 0.2;
    case LOURD: return 0.3;
    }
    return 0.0;
}

int robot_peut_porter(const Robot *r, const Produit *p)
{
    if (p->categorie == VOLUMINEUX && r->type != LOURD) return 0;
    return p->poids <= robot_charge_max(r->type) + 1e-9;
}

int robot_type_depuis_texte(const char *s, TYPE_ROBOT *t)
{
    if (strcmp(s, "LEGER") == 0) { *t = LEGER; return 1; }
    if (strcmp(s, "STANDARD") == 0) { *t = STANDARD; return 1; }
    if (strcmp(s, "LOURD") == 0) { *t = LOURD; return 1; }
    return 0;
}

const char *robot_type_nom(TYPE_ROBOT t)
{
    switch (t) {
    case LEGER: return "LEGER";
    case STANDARD: return "STANDARD";
    case LOURD: return "LOURD";
    }
    return "?";
}

const char *robot_etat_nom(ETAT_ROBOT e)
{
    switch (e) {
    case LIBRE: return "LIBRE";
    case EN_MISSION: return "EN_MISSION";
    case EN_ATTENTE: return "EN_ATTENTE";
    case EN_CHARGE: return "EN_CHARGE";
    case EN_PANNE: return "EN_PANNE";
    }
    return "?";
}

char robot_symbole(const Robot *r)
{
    static const char symboles[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
    return symboles[r->index % (int)(sizeof symboles - 1)];
}

int comparer_arrets(const void *a, const void *b)
{
    const Arret *x = a, *y = b;
    return (x->rang > y->rang) - (x->rang < y->rang);
}
