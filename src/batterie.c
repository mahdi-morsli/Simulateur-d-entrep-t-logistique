#include "batterie.h"
#include "entrepot.h"
#include "robot.h"
#include "station.h"
#include "config.h"

#define EPSILON 1e-6

double batterie_cout(TYPE_ROBOT t, int nb_cases) { return nb_cases * robot_consommation(t); }

double batterie_marge(const Entrepot *e, TYPE_ROBOT t)
{
    /* Un tour complet devant une station (le robot peut devoir le refaire si la
     * station n'est pas libre a son passage), plus une reserve pour un second
     * refus, limitee a 15 % pour que les robots lourds puissent encore travailler. */
    double tour = batterie_cout(t, e->boucle);
    return tour + (tour < 15.0 ? tour : 15.0) + 1.0;
}

int batterie_distance_charge(const Entrepot *e, Position p)
{
    int d = e->dist_charge[carte_index(&e->carte, p)];
    return d >= 0 ? d : e->perimetre;
}

int batterie_vide(const Robot *r) { return r->batterie <= EPSILON; }

/* Batterie necessaire pour pouvoir encore atteindre une station de charge depuis
 * la position du robot, avec la marge d'un tour. */
static double batterie_besoin(const Entrepot *e, const Robot *r)
{
    /* On regarde aussi la case suivante : en depassant l'acces d'une station de
     * charge, la distance a parcourir passe d'une case a un tour complet. */
    int d = batterie_distance_charge(e, r->pos);
    const Position *suivante = liste_tete(&r->trajet);
    Position apres = suivante ? *suivante : carte_suivant_fleche(&e->carte, r->pos);
    if (carte_dans(&e->carte, apres) && !case_est_station(carte_type(&e->carte, apres))) {
        int d2 = batterie_distance_charge(e, apres) + 1;
        if (d2 > d) d = d2;
    }
    double besoin = batterie_cout(r->type, d) + batterie_marge(e, r->type);
    /* Sur une tres grande carte, un robot lourd pourrait "avoir besoin" de plus
     * que sa batterie pleine : on plafonne pour eviter qu'il retourne sans fin
     * a la station. */
    return besoin > 90.0 ? 90.0 : besoin;
}

int batterie_suffisante(const Entrepot *e, const Robot *r)
{
    /* En sortant d'une station, il faut pouvoir refaire un tour complet. */
    return r->batterie >= batterie_cout(r->type, e->boucle) + batterie_marge(e, r->type);
}

void batterie_verifier(Entrepot *e, Robot *r)
{
    if (r->etat == EN_PANNE || r->doit_charger) return;
    if (r->station_presente && r->station_presente->type == STATION_CHARGE) return;
    if (r->batterie >= batterie_besoin(e, r)) return;
    r->doit_charger = 1;
    /* S'il attendait une station de preparation, il quitte la file pour aller se recharger. */
    if (r->station_cible && r->station_cible->type == STATION_PREPARATION)
        station_quitter_file(r->station_cible, r);
    journal_ecrire(&e->journal, e->tick, "%s doit se recharger (batterie %.1f %%)", r->id, r->batterie);
}

void batterie_recharger(Robot *r)
{
    r->batterie += RECHARGE_PAR_TICK;
    if (r->batterie >= 100.0 - EPSILON) {
        r->batterie = 100.0;
        r->doit_charger = 0;
    }
}
