#include "deplacement.h"
#include "entrepot.h"
#include "robot.h"
#include "produit.h"
#include "commande.h"
#include "station.h"
#include "trajet.h"
#include "batterie.h"
#include "mission.h"
#include <stdlib.h>

/* ------------------------------------------------------------------ */
/* But et prochaine case                                               */
/* ------------------------------------------------------------------ */

int deplacement_but(const Robot *r, Position *but)
{
    if (r->doit_charger) {
        if (r->station_charge) {
            *but = r->station_charge->pos;
            return 1;
        }
        return 0; /* aucune station de charge choisie : il continue de tourner */
    }
    const Arret *a = liste_tete(&r->arrets);
    if (a) {
        *but = a->case_prelevement;
        return 1;
    }
    if (r->commande && !pile_est_vide(&r->bac) && r->commande->station) {
        *but = r->commande->station->pos;
        return 1;
    }
    if (r->station_charge) { /* garage dans une station de charge libre */
        *but = r->station_charge->pos;
        return 1;
    }
    return 0;
}

/* Case designee par la fleche : un robot sans but suit toujours les fleches. */
static int suivre_fleche(const Entrepot *e, const Robot *r, Position *dest)
{
    *dest = carte_suivant_fleche(&e->carte, r->pos);
    return carte_dans(&e->carte, *dest) && case_est_fleche(carte_type(&e->carte, *dest));
}

int deplacement_prochaine_case(Entrepot *e, Robot *r, Position *dest)
{
    Position but;
    if (!deplacement_but(r, &but) || position_egale(but, r->pos)) {
        robot_vider_trajet(r);
        return suivre_fleche(e, r, dest);
    }
    if (liste_est_vide(&r->trajet) || !position_egale(r->but_trajet, but)) {
        if (trajet_calculer(e, r->pos, but, &r->trajet) < 0) {
            robot_vider_trajet(r);
            return suivre_fleche(e, r, dest);
        }
        r->but_trajet = but;
    }
    Position *suivante = liste_tete(&r->trajet);
    if (!suivante) return suivre_fleche(e, r, dest);

    /* Entree dans une station : seulement si c'est son tour et qu'elle est libre.
     * Sinon il continue son chemin et refait un tour. */
    if (case_est_station(carte_type(&e->carte, *suivante))) {
        Station *s = e->grille_stations[carte_index(&e->carte, *suivante)];
        if (!s || !station_admet(s, r)) {
            /* Il perd sa place : la file suit ainsi l'ordre reel d'arrivee et un
             * robot qui refait un tour ne bloque pas ceux qui le suivent. */
            if (s) station_quitter_file(s, r);
            if (s && s == r->station_charge) r->station_charge = NULL; /* il en choisira une autre */
            robot_vider_trajet(r);
            return suivre_fleche(e, r, dest);
        }
    }
    *dest = *suivante;
    return 1;
}

/* ------------------------------------------------------------------ */
/* Actions sans deplacement                                            */
/* ------------------------------------------------------------------ */

static void prendre(Entrepot *e, Robot *r)
{
    Arret *a = liste_tete(&r->arrets);
    Produit *p = a->produit;
    pile_empiler(&r->bac, p);
    r->charge += p->poids;
    p->stock--;
    p->reserve--;
    a->quantite--;
    if (a->quantite == 0) {
        free(liste_retirer_tete(&r->arrets));
        robot_vider_trajet(r); /* nouveau but */
    }
    e->progres = 1;
}

static void deposer(Entrepot *e, Robot *r)
{
    Produit *p = pile_depiler(&r->bac); /* du dessus vers le dessous */
    Commande *c = r->commande;
    r->charge -= p->poids;
    if (r->charge < 1e-9) r->charge = 0.0;
    if (c) {
        LigneCommande *l = commande_ligne_a_deposer(c, p);
        if (l) l->deposee++;
        if (commande_est_complete(c)) commande_terminer(e, c);
        if (pile_est_vide(&r->bac) && liste_est_vide(&r->arrets)) {
            c->robots_actifs--;
            r->commande = NULL; /* tournee terminee */
        }
    }
    e->progres = 1;
}

void deplacement_panne(Entrepot *e, Robot *r)
{
    r->etat = EN_PANNE;
    r->batterie = 0.0;
    e->stats.pannes++;
    if (r->station_cible) station_quitter_file(r->station_cible, r);
    r->station_charge = NULL;
    mission_abandonner(e, r);
    robot_vider_trajet(r);
    journal_ecrire(&e->journal, e->tick, "PANNE : %s batterie vide en (%d,%d)", r->id, r->pos.x, r->pos.y);
}

/* ------------------------------------------------------------------ */
/* Decision de chaque robot                                            */
/* ------------------------------------------------------------------ */

/* Un autre robot a-t-il besoin de cette station de charge ? */
static int station_demandee(const Entrepot *e, const Station *s, const Robot *occupant)
{
    if (!file_est_vide(&s->file)) return 1;
    for (const Maillon *m = e->robots.tete; m; m = m->suivant) {
        const Robot *x = m->donnee;
        if (x != occupant && x->station_charge == s && x->doit_charger) return 1;
    }
    return 0;
}

/* Le premier robot de la file de s arrive-t-il dans les prochains ticks ? */
static int premier_proche(const Entrepot *e, const Station *s)
{
    const Robot *t = file_tete(&s->file);
    if (!t || t->station_presente) return 0;
    int d;
    if (!liste_est_vide(&t->trajet) && position_egale(t->but_trajet, s->pos)) d = liste_taille(&t->trajet);
    else d = abs(t->pos.x - s->acces.x) + abs(t->pos.y - s->acces.y) + 1;
    (void)e;
    return d <= 4;
}

static Intention decider(Entrepot *e, Robot *r)
{
    Intention it = { ACTION_ATTENDRE, r->pos, 0 };
    if (r->etat == EN_PANNE) return it;

    Station *s = r->station_presente;
    if (s) {
        it.rang = 2; /* sortie de station : passe toujours en dernier */
        it.destination = s->acces;
        if (s->type == STATION_PREPARATION) {
            if (!pile_est_vide(&r->bac) && r->commande && r->commande->station == s)
                it.action = ACTION_DEPOSER;
            else
                it.action = ACTION_DEPLACER;
        } else {
            /* Il cede la place a partir de SEUIL_DEPART_CHARGE si un robot attend,
             * ou des que le premier de la file arrive, s'il a lui-meme assez de
             * batterie (sinon le suivant devrait refaire tout un tour). */
            if (r->doit_charger && !file_est_vide(&s->file) &&
                (r->batterie >= SEUIL_DEPART_CHARGE ||
                 (premier_proche(e, s) && batterie_suffisante(e, r))))
                r->doit_charger = 0;
            /* Il ressort une fois recharge s'il a une mission, ou pour laisser la place. */
            int veut_sortir = !r->doit_charger && (r->commande != NULL || station_demandee(e, s, r));
            if (veut_sortir && r->batterie > robot_consommation(r->type)) it.action = ACTION_DEPLACER;
            else if (r->batterie < 100.0) it.action = ACTION_RECHARGER;
        }
        if (it.action == ACTION_DEPLACER && r->type == LOURD && e->tick - r->dernier_deplacement < 2)
            it.action = (s->type == STATION_CHARGE && r->batterie < 100.0) ? ACTION_RECHARGER : ACTION_ATTENDRE;
        return it;
    }

    /* Sur le circuit : prendre un produit si l'on est sur la case de l'arret. */
    const Arret *a = liste_tete(&r->arrets);
    if (a && !r->doit_charger && position_egale(a->case_prelevement, r->pos)) {
        it.action = ACTION_PRENDRE;
        return it;
    }
    if (r->type == LOURD && e->tick - r->dernier_deplacement < 2) return it; /* 1 case / 2 ticks */
    Position dest;
    if (!deplacement_prochaine_case(e, r, &dest)) return it;
    it.action = ACTION_DEPLACER;
    it.destination = dest;
    it.rang = carte_dans_allee(&e->carte, r->pos) ? 1 : 0; /* sortie d'allee apres le couloir */
    return it;
}

/* ------------------------------------------------------------------ */
/* Application d'un deplacement                                        */
/* ------------------------------------------------------------------ */

static void appliquer_deplacement(Entrepot *e, Robot *r, Position dest)
{
    const Carte *c = &e->carte;
    if (r->station_presente) { /* sortie de station */
        if (r->station_presente == r->station_charge) r->station_charge = NULL;
        r->station_presente->present = NULL;
        r->station_presente = NULL;
    }
    if (case_est_station(carte_type(c, dest))) { /* entree en station */
        Station *s = e->grille_stations[carte_index(c, dest)];
        station_quitter_file(s, r);
        s->present = r;
        r->station_presente = s;
    }
    r->pos = dest;
    r->distance++;
    r->batterie -= robot_consommation(r->type);
    if (r->batterie < 0.0) r->batterie = 0.0;
    r->dernier_deplacement = e->tick;

    Position *tete = liste_tete(&r->trajet);
    if (tete && position_egale(*tete, dest)) free(liste_retirer_tete(&r->trajet));
    else robot_vider_trajet(r);

    e->progres = 1;
    int en_charge = r->station_presente && r->station_presente->type == STATION_CHARGE;
    if (batterie_vide(r) && !en_charge) deplacement_panne(e, r);
}

void deplacement_executer(Entrepot *e)
{
    int n = e->nb_robots;
    if (n == 0) return;
    Intention *it = calloc((size_t)n, sizeof *it);
    Robot **robots = calloc((size_t)n, sizeof *robots);
    if (!it || !robots) {
        free(it);
        free(robots);
        return;
    }
    /* Occupation des cases au debut du tick. */
    int nc = carte_nb_cases(&e->carte);
    for (int k = 0; k < nc; k++) e->grille_robots[k] = NULL;
    int i = 0;
    for (Maillon *m = e->robots.tete; m; m = m->suivant, i++) {
        robots[i] = m->donnee;
        e->grille_robots[carte_index(&e->carte, robots[i]->pos)] = robots[i];
    }

    /* 1. Chaque robot choisit son action ; prendre / deposer / recharger
     *    n'interagissent pas avec les autres et sont faites tout de suite. */
    for (i = 0; i < n; i++) {
        Robot *r = robots[i];
        it[i] = decider(e, r);
        switch (it[i].action) {
        case ACTION_PRENDRE: prendre(e, r); break;
        case ACTION_DEPOSER: deposer(e, r); break;
        case ACTION_RECHARGER: {
            double avant = r->batterie;
            batterie_recharger(r);
            if (r->batterie > avant) e->progres = 1;
            break;
        }
        default: break;
        }
    }

    /* 2. Resolution des deplacements : la case doit etre libre au debut du tick ;
     *    en cas de conflit, le plus petit rang passe (couloir < allee < station),
     *    puis l'ordre du fichier robots.csv. */
    for (i = 0; i < n; i++) {
        if (it[i].action != ACTION_DEPLACER) continue;
        if (e->grille_robots[carte_index(&e->carte, it[i].destination)] != NULL) {
            it[i].action = ACTION_ATTENDRE;
            continue;
        }
        for (int j = 0; j < n; j++) {
            if (j == i || (it[j].action != ACTION_DEPLACER)) continue;
            if (!position_egale(it[j].destination, it[i].destination)) continue;
            if (it[j].rang < it[i].rang || (it[j].rang == it[i].rang && j < i)) {
                it[i].action = ACTION_ATTENDRE; /* perdu, attend */
                break;
            }
        }
    }
    /* Le meilleur candidat (rang, puis ordre) d'une case n'est jamais battu :
     * il reste donc exactement un gagnant par case. */

    /* 3. Application simultanee des deplacements gagnants. */
    for (i = 0; i < n; i++) {
        Robot *r = robots[i];
        if (it[i].action == ACTION_DEPLACER) {
            appliquer_deplacement(e, r, it[i].destination);
        } else if (it[i].action == ACTION_ATTENDRE && r->station_presente &&
                   r->station_presente->type == STATION_CHARGE && r->batterie < 100.0 &&
                   r->etat != EN_PANNE) {
            batterie_recharger(r); /* bloque a la sortie : il recharge en attendant */
        }
    }
    free(it);
    free(robots);
}
