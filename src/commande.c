#include "commande.h"
#include "entrepot.h"
#include "produit.h"
#include "robot.h"
#include "station.h"
#include "liste_triee.h"
#include <stdlib.h>
#include <string.h>

Commande *commande_creer(const char *id, int tick_arrivee, PRIORITE priorite, int echeance)
{
    Commande *c = calloc(1, sizeof *c);
    if (!c) return NULL;
    strncpy(c->id, id, sizeof c->id - 1);
    c->tick_arrivee = tick_arrivee;
    c->priorite = priorite;
    c->echeance = echeance;
    liste_init(&c->lignes);
    c->station = NULL;
    c->etat = A_VENIR;
    c->tick_lancement = -1;
    c->tick_fin = -1;
    c->robots_actifs = 0;
    return c;
}

void commande_liberer(void *commande)
{
    Commande *c = commande;
    if (!c) return;
    liste_vider(&c->lignes, free);
    free(c);
}

int commande_ajouter_ligne(Commande *c, Produit *p, int quantite)
{
    /* Un meme produit cite deux fois : on additionne les quantites. */
    for (Maillon *m = c->lignes.tete; m; m = m->suivant) {
        LigneCommande *l = m->donnee;
        if (l->produit == p) {
            l->quantite += quantite;
            return 1;
        }
    }
    LigneCommande *l = calloc(1, sizeof *l);
    if (!l) return 0;
    l->produit = p;
    l->quantite = quantite;
    if (!liste_ajouter_queue(&c->lignes, l)) {
        free(l);
        return 0;
    }
    return 1;
}

int commande_reste_a_affecter(const Commande *c)
{
    int reste = 0;
    for (const Maillon *m = c->lignes.tete; m; m = m->suivant) {
        const LigneCommande *l = m->donnee;
        reste += l->quantite - l->affectee;
    }
    return reste;
}

int commande_est_complete(const Commande *c)
{
    for (const Maillon *m = c->lignes.tete; m; m = m->suivant) {
        const LigneCommande *l = m->donnee;
        if (l->deposee < l->quantite) return 0;
    }
    return 1;
}

LigneCommande *commande_ligne_a_deposer(Commande *c, const Produit *p)
{
    for (Maillon *m = c->lignes.tete; m; m = m->suivant) {
        LigneCommande *l = m->donnee;
        if (l->produit == p && l->deposee < l->quantite) return l;
    }
    return NULL;
}

int comparer_tick_arrivee(const void *a, const void *b)
{
    const Commande *x = a, *y = b;
    return (x->tick_arrivee > y->tick_arrivee) - (x->tick_arrivee < y->tick_arrivee);
}

int comparer_echeance(const void *a, const void *b)
{
    const Commande *x = a, *y = b;
    return (x->echeance > y->echeance) - (x->echeance < y->echeance);
}

const char *commande_etat_nom(ETAT_COMMANDE e)
{
    switch (e) {
    case A_VENIR: return "A_VENIR";
    case COMMANDE_EN_ATTENTE: return "EN_ATTENTE";
    case EN_PREPARATION: return "EN_PREPARATION";
    case TERMINEE: return "TERMINEE";
    case EN_RETARD: return "EN_RETARD";
    case REFUSEE: return "REFUSEE";
    }
    return "?";
}

const char *commande_priorite_nom(PRIORITE p) { return p == EXPRESS ? "EXPRESS" : "STANDARD"; }

/* Un robot en etat de marche peut-il transporter au moins une unite de p ? */
static int produit_transportable(const Entrepot *e, const Produit *p)
{
    for (const Maillon *m = e->robots.tete; m; m = m->suivant) {
        const Robot *r = m->donnee;
        if (r->etat != EN_PANNE && robot_peut_porter(r, p)) return 1;
    }
    return 0;
}

/* Renvoie NULL si la commande est realisable, sinon la cause du refus. */
static const char *cause_refus(const Entrepot *e, const Commande *c, const Produit **fautif)
{
    for (const Maillon *m = c->lignes.tete; m; m = m->suivant) {
        const LigneCommande *l = m->donnee;
        *fautif = l->produit;
        if (produit_disponible(l->produit) < l->quantite) return "stock insuffisant";
        if (!produit_transportable(e, l->produit)) return "aucun robot capable de transporter";
    }
    return NULL;
}

void commandes_arrivees(Entrepot *e)
{
    Commande *c;
    while ((c = liste_tete(&e->commandes_a_venir)) && c->tick_arrivee <= e->tick) {
        liste_retirer_tete(&e->commandes_a_venir);
        const Produit *fautif = NULL;
        const char *cause = cause_refus(e, c, &fautif);
        if (cause) {
            c->etat = REFUSEE;
            c->tick_fin = e->tick;
            e->stats.refusees++;
            liste_ajouter_queue(&e->commandes_terminees, c);
            journal_ecrire(&e->journal, e->tick, "Commande %s refusee : %s (%s)", c->id, cause,
                           fautif ? fautif->reference : "?");
            continue;
        }
        /* Reservation du stock : il diminuera reellement a chaque prise. */
        for (Maillon *m = c->lignes.tete; m; m = m->suivant) {
            LigneCommande *l = m->donnee;
            l->produit->reserve += l->quantite;
        }
        c->etat = COMMANDE_EN_ATTENTE;
        if (c->priorite == EXPRESS) liste_inserer_triee(&e->commandes_express, c, comparer_echeance);
        else file_enfiler(&e->commandes_standard, c);
        journal_ecrire(&e->journal, e->tick, "Commande %s arrivee (%s, echeance %d)", c->id,
                       commande_priorite_nom(c->priorite), c->echeance);
    }
}

void commande_terminer(Entrepot *e, Commande *c)
{
    c->tick_fin = e->tick;
    c->etat = (c->tick_fin > c->echeance) ? EN_RETARD : TERMINEE;
    e->stats.terminees++;
    if (c->etat == EN_RETARD) e->stats.en_retard++;
    e->stats.somme_temps_preparation += c->tick_fin - c->tick_arrivee;
    if (c->station) c->station->commandes_actives--;
    liste_supprimer(&e->commandes_en_preparation, c);
    liste_ajouter_queue(&e->commandes_terminees, c);
    journal_ecrire(&e->journal, e->tick, "Commande %s terminee%s a %s", c->id,
                   c->etat == EN_RETARD ? " EN RETARD" : "", c->station ? c->station->id : "?");
}

static Commande *chercher_dans(const Liste *l, const char *id)
{
    for (const Maillon *m = l->tete; m; m = m->suivant) {
        Commande *c = m->donnee;
        if (strcmp(c->id, id) == 0) return c;
    }
    return NULL;
}

Commande *commande_chercher(const Entrepot *e, const char *id)
{
    Commande *c;
    if ((c = chercher_dans(&e->commandes_a_venir, id))) return c;
    if ((c = chercher_dans(&e->commandes_express, id))) return c;
    if ((c = chercher_dans(&e->commandes_en_preparation, id))) return c;
    if ((c = chercher_dans(&e->commandes_terminees, id))) return c;
    for (const ElementFile *f = e->commandes_standard.tete; f; f = f->suivant) {
        c = f->donnee;
        if (strcmp(c->id, id) == 0) return c;
    }
    return NULL;
}
