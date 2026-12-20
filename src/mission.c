#include "mission.h"
#include "entrepot.h"
#include "robot.h"
#include "produit.h"
#include "commande.h"
#include "station.h"
#include "trajet.h"
#include "batterie.h"
#include "liste_triee.h"
#include "config.h"
#include <limits.h>
#include <stdlib.h>

#define EPSILON 1e-9

/* ------------------------------------------------------------------ */
/* Disponibilite et distance                                           */
/* ------------------------------------------------------------------ */

static int robot_disponible(const Robot *r)
{
    if (r->etat == EN_PANNE || r->commande) return 0;
    /* Un robot qui doit se recharger n'est disponible que s'il est deja en charge
     * (il partira si sa batterie suffit pour la tournee). */
    if (r->doit_charger) return r->station_presente && r->station_presente->type == STATION_CHARGE;
    return 1;
}

/* Distance du robot au plus proche produit de c qu'il peut transporter (-1 si aucun). */
static int distance_premier_arret(const Entrepot *e, const Robot *r, const Commande *c)
{
    int meilleure = -1;
    for (const Maillon *m = c->lignes.tete; m; m = m->suivant) {
        const LigneCommande *l = m->donnee;
        if (l->quantite - l->affectee <= 0 || !robot_peut_porter(r, l->produit)) continue;
        int d = trajet_distance_prelevement(e, r->dist, l->produit->prelevement);
        if (d >= 0 && (meilleure < 0 || d < meilleure)) meilleure = d;
    }
    return meilleure;
}

/* ------------------------------------------------------------------ */
/* Construction d'une tournee                                          */
/* ------------------------------------------------------------------ */

int mission_longueur(Entrepot *e, const Robot *r, const Liste *arrets, const Station *s)
{
    long total = 0;
    Position courant = r->pos;
    for (const Maillon *m = arrets->tete; m; m = m->suivant) {
        const Arret *a = m->donnee;
        int d = trajet_distance(e, courant, a->case_prelevement);
        if (d < 0) return INT_MAX / 2;
        total += d;
        courant = a->case_prelevement;
    }
    int d = trajet_distance(e, courant, s->pos);
    if (d < 0) return INT_MAX / 2;
    total += d + batterie_distance_charge(e, s->pos);
    return total > INT_MAX / 2 ? INT_MAX / 2 : (int)total;
}

static Arret *arret_creer(LigneCommande *l, int quantite, int rang)
{
    Arret *a = malloc(sizeof *a);
    if (!a) return NULL;
    a->case_prelevement = l->produit->prelevement;
    a->produit = l->produit;
    a->ligne = l;
    a->quantite = quantite;
    a->rang = rang;
    return a;
}

typedef struct {
    LigneCommande *ligne;
    int distance;
} Candidat;

/* Remplit `arrets` (liste triee par ordre de passage) en respectant :
 *  - la charge maximale du robot,
 *  - les produits volumineux reserves aux robots lourds,
 *  - un seul produit fragile, pris en dernier (rien ne doit etre pose dessus). */
static void construire_arrets(const Entrepot *e, const Robot *r, Commande *c, Liste *arrets)
{
    double capacite = robot_charge_max(r->type) - r->charge;
    double charge = 0.0;

    /* Produits non fragiles, du plus proche au plus loin. */
    int nb = liste_taille(&c->lignes), n = 0;
    Candidat *cand = malloc((size_t)(nb > 0 ? nb : 1) * sizeof *cand);
    if (!cand) return;
    for (Maillon *m = c->lignes.tete; m; m = m->suivant) {
        LigneCommande *l = m->donnee;
        if (l->quantite - l->affectee <= 0 || !robot_peut_porter(r, l->produit)) continue;
        if (l->produit->categorie == FRAGILE) continue;
        int d = trajet_distance_prelevement(e, r->dist, l->produit->prelevement);
        if (d < 0) continue;
        /* tri par insertion (stable, donc deterministe) */
        int k = n++;
        while (k > 0 && cand[k - 1].distance > d) {
            cand[k] = cand[k - 1];
            k--;
        }
        cand[k].ligne = l;
        cand[k].distance = d;
    }
    for (int i = 0; i < n; i++) {
        LigneCommande *l = cand[i].ligne;
        int reste = l->quantite - l->affectee;
        int place = (int)((capacite - charge) / l->produit->poids + EPSILON);
        int q = reste < place ? reste : place;
        if (q <= 0) continue;
        Arret *a = arret_creer(l, q, cand[i].distance);
        if (!a) break;
        liste_inserer_triee(arrets, a, comparer_arrets);
        charge += q * l->produit->poids;
    }
    free(cand);

    /* Un seul produit fragile, en dernier : son rang est le plus grand possible. */
    for (Maillon *m = c->lignes.tete; m; m = m->suivant) {
        LigneCommande *l = m->donnee;
        if (l->produit->categorie != FRAGILE) continue;
        if (l->quantite - l->affectee <= 0 || !robot_peut_porter(r, l->produit)) continue;
        if (l->produit->poids > capacite - charge + EPSILON) continue;
        Arret *a = arret_creer(l, 1, INT_MAX);
        if (a) liste_inserer_triee(arrets, a, comparer_arrets);
        break;
    }
}

int mission_confier(Entrepot *e, Robot *r, Commande *c, Station *s)
{
    Liste arrets;
    liste_init(&arrets);
    construire_arrets(e, r, c, &arrets);
    if (liste_est_vide(&arrets)) return 0;

    /* Batterie : longueur du trajet (en cases, en comptant la liste des arrets)
     * + retour vers une station de charge. Si elle ne suffit pas, le robot va
     * d'abord se recharger. Seul un robot charge a 100 % dont la tournee reste
     * trop longue la raccourcit (arrets les plus lointains retires). */
    double marge = batterie_marge(e, r->type);
    int longueur = mission_longueur(e, r, &arrets, s);
    if (batterie_cout(r->type, longueur) + marge > r->batterie) {
        if (r->batterie < 100.0 - 1e-6) {
            liste_vider(&arrets, free);
            if (!r->doit_charger)
                journal_ecrire(&e->journal, e->tick, "%s : batterie insuffisante pour %s (%.1f %%), recharge d'abord",
                               r->id, c->id, r->batterie);
            r->doit_charger = 1;
            return 0;
        }
        while (batterie_cout(r->type, longueur) + marge > r->batterie && liste_taille(&arrets) > 1) {
            free(liste_retirer_queue(&arrets));
            longueur = mission_longueur(e, r, &arrets, s);
        }
    }

    /* La tournee est confiee. */
    int unites = 0;
    double poids = 0.0;
    for (Maillon *m = arrets.tete; m; m = m->suivant) {
        Arret *a = m->donnee;
        a->ligne->affectee += a->quantite;
        unites += a->quantite;
        poids += a->quantite * a->produit->poids;
    }
    liste_vider(&r->arrets, free);
    r->arrets = arrets;
    r->commande = c;
    r->doit_charger = 0;
    c->robots_actifs++;
    if (r->station_cible) station_quitter_file(r->station_cible, r);
    if (!r->station_presente) r->station_charge = NULL; /* il renonce a se garer */
    robot_vider_trajet(r);
    r->etat = EN_MISSION;
    journal_ecrire(&e->journal, e->tick, "%s -> %s : %d arret(s), %d unite(s), %.1f kg, station %s",
                   r->id, c->id, liste_taille(&r->arrets), unites, poids, s->id);
    return 1;
}

/* ------------------------------------------------------------------ */
/* Affectation                                                         */
/* ------------------------------------------------------------------ */

static void lancer_commande(Entrepot *e, Commande *c, Station *s)
{
    if (c->priorite == EXPRESS) liste_supprimer(&e->commandes_express, c);
    else file_retirer(&e->commandes_standard, c);
    c->etat = EN_PREPARATION;
    c->station = s;
    c->tick_lancement = e->tick;
    s->commandes_actives++;
    liste_ajouter_queue(&e->commandes_en_preparation, c);
}

void mission_affecter(Entrepot *e)
{
    /* Commandes a examiner, dans l'ordre de priorite. */
    Liste candidates;
    liste_init(&candidates);
    int nb = 0;
    for (Maillon *m = e->commandes_en_preparation.tete; m && nb < MAX_COMMANDES_EXAMINEES; m = m->suivant)
        if (commande_reste_a_affecter(m->donnee) > 0) { liste_ajouter_queue(&candidates, m->donnee); nb++; }
    for (Maillon *m = e->commandes_express.tete; m && nb < MAX_COMMANDES_EXAMINEES; m = m->suivant) {
        liste_ajouter_queue(&candidates, m->donnee);
        nb++;
    }
    for (ElementFile *f = e->commandes_standard.tete; f && nb < MAX_COMMANDES_EXAMINEES; f = f->suivant) {
        liste_ajouter_queue(&candidates, f->donnee);
        nb++;
    }
    if (liste_est_vide(&candidates)) return;

    /* Robots libres, avec leurs distances vers toutes les cases. */
    Liste libres;
    liste_init(&libres);
    for (Maillon *m = e->robots.tete; m; m = m->suivant) {
        Robot *r = m->donnee;
        if (!robot_disponible(r)) continue;
        trajet_distances_depuis(e, r->pos, r->dist);
        liste_ajouter_queue(&libres, r);
    }

    for (Maillon *m = candidates.tete; m && !liste_est_vide(&libres); m = m->suivant) {
        Commande *c = m->donnee;
        while (!liste_est_vide(&libres) && commande_reste_a_affecter(c) > 0) {
            /* Robot libre et compatible le plus proche du premier arret. */
            Robot *meilleur = NULL;
            int meilleure_distance = 0;
            for (Maillon *mr = libres.tete; mr; mr = mr->suivant) {
                Robot *r = mr->donnee;
                int d = distance_premier_arret(e, r, c);
                if (d >= 0 && (!meilleur || d < meilleure_distance)) {
                    meilleur = r;
                    meilleure_distance = d;
                }
            }
            if (!meilleur) break; /* aucun robot compatible : commande suivante */
            Station *s = c->station ? c->station : station_choisir_preparation(e);
            if (!s) break;
            liste_supprimer(&libres, meilleur);
            if (!mission_confier(e, meilleur, c, s)) continue; /* il part se recharger */
            if (c->etat == COMMANDE_EN_ATTENTE) {
                lancer_commande(e, c, s);
                journal_ecrire(&e->journal, e->tick, "Commande %s lancee, station %s", c->id, s->id);
            }
        }
    }
    liste_vider(&libres, NULL);
    liste_vider(&candidates, NULL);
}

/* ------------------------------------------------------------------ */
/* Panne                                                               */
/* ------------------------------------------------------------------ */

void mission_abandonner(Entrepot *e, Robot *r)
{
    Commande *c = r->commande;
    if (!c) return;
    /* Unites pas encore prises : rendues a la commande (le stock reste reserve). */
    for (Maillon *m = r->arrets.tete; m; m = m->suivant) {
        Arret *a = m->donnee;
        a->ligne->affectee -= a->quantite;
    }
    liste_vider(&r->arrets, free);
    /* Unites dans le bac : perdues. On les redemande si le stock le permet. */
    while (!pile_est_vide(&r->bac)) {
        Produit *p = pile_depiler(&r->bac);
        for (Maillon *m = c->lignes.tete; m; m = m->suivant) {
            LigneCommande *l = m->donnee;
            if (l->produit != p || l->affectee <= l->deposee) continue;
            if (produit_disponible(p) > 0) {
                p->reserve++;
                l->affectee--;
            }
            break;
        }
    }
    r->charge = 0.0;
    c->robots_actifs--;
    r->commande = NULL;
    journal_ecrire(&e->journal, e->tick, "Mission de %s pour %s abandonnee (panne)", r->id, c->id);
}
