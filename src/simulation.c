#include "simulation.h"
#include "entrepot.h"
#include "robot.h"
#include "commande.h"
#include "station.h"
#include "batterie.h"
#include "mission.h"
#include "deplacement.h"
#include "historique.h"
#include "statistiques.h"
#include "trajet.h"
#include "config.h"

int simulation_initialiser(Entrepot *e)
{
    if (!verificateur_init(&e->verificateur, e)) return 0;
    historique_enregistrer(e); /* etat initial */
    return 1;
}

/* Met a jour l'etat affiche de chaque robot (ETAT_ROBOT). */
static void mettre_a_jour_etat(Robot *r)
{
    if (r->etat == EN_PANNE) return;
    if (r->doit_charger || (r->station_presente && r->station_presente->type == STATION_CHARGE &&
                            r->batterie < 100.0 && !r->commande)) {
        r->etat = EN_CHARGE;
    } else if (r->commande) {
        /* Tout est pris et le robot attend son tour a la station : EN_ATTENTE */
        int attend = liste_est_vide(&r->arrets) && !r->station_presente &&
                     !(r->station_cible == r->commande->station &&
                       file_tete(&r->commande->station->file) == r);
        r->etat = attend ? EN_ATTENTE : EN_MISSION;
    } else {
        r->etat = LIBRE;
    }
}

/* Distance du robot a une station (trajet deja calcule si possible). */
static int distance_station(Entrepot *e, const Robot *r, const Station *s)
{
    if (!liste_est_vide(&r->trajet) && position_egale(r->but_trajet, s->pos)) return liste_taille(&r->trajet);
    int d = trajet_distance(e, r->pos, s->pos);
    return d < 0 ? DISTANCE_INFINIE : d;
}

/* Decisions de chaque robot avant l'affectation : recharge, files des stations, garage. */
static void decisions_robots(Entrepot *e)
{
    for (Maillon *m = e->robots.tete; m; m = m->suivant) {
        Robot *r = m->donnee;
        if (r->etat == EN_PANNE) continue;
        batterie_verifier(e, r);
        int en_charge = r->station_presente && r->station_presente->type == STATION_CHARGE;

        if (r->doit_charger) {
            if (!en_charge && !r->station_charge) {
                r->station_charge = station_choisir_charge(e, r);
                robot_vider_trajet(r);
            }
            /* Il n'entre dans la file que lorsqu'il approche de la station. */
            if (!en_charge && r->station_charge && r->station_cible != r->station_charge &&
                distance_station(e, r, r->station_charge) <= DISTANCE_ENTREE_FILE)
                station_rejoindre(r->station_charge, r);
        } else if (r->commande && liste_est_vide(&r->arrets) && !pile_est_vide(&r->bac) &&
                   !r->station_presente && r->station_cible != r->commande->station) {
            /* Tout est pris : il prend sa place dans la file de sa station quand il en
             * approche, pour que l'ordre de la file suive l'ordre d'arrivee. */
            if (distance_station(e, r, r->commande->station) <= DISTANCE_ENTREE_FILE)
                station_rejoindre(r->commande->station, r);
        } else if (PARKING_EN_STATION && !r->commande && !r->station_presente) {
            /* Robot libre : il va se garer dans une station de charge libre. */
            if (!r->station_charge) r->station_charge = station_parking_libre(e, r);
            if (r->station_charge && r->station_cible != r->station_charge &&
                distance_station(e, r, r->station_charge) <= DISTANCE_ENTREE_FILE)
                station_rejoindre(r->station_charge, r);
        }
        mettre_a_jour_etat(r);
    }
}

static int missions_en_cours(const Entrepot *e)
{
    if (!liste_est_vide(&e->commandes_en_preparation) || !liste_est_vide(&e->commandes_express) ||
        !file_est_vide(&e->commandes_standard))
        return 1;
    for (const Maillon *m = e->robots.tete; m; m = m->suivant)
        if (((const Robot *)m->donnee)->commande) return 1;
    return 0;
}

void simulation_tick(Entrepot *e)
{
    e->progres = 0;
    commandes_arrivees(e);
    decisions_robots(e);
    mission_affecter(e);
    deplacement_executer(e);
    verificateur_controler(&e->verificateur, e);
    for (Maillon *m = e->robots.tete; m; m = m->suivant) mettre_a_jour_etat(m->donnee);

    /* Blocage : aucun robot n'a agi pendant TICKS_BLOCAGE ticks alors que des
     * missions sont en cours. */
    if (e->progres || !missions_en_cours(e)) e->ticks_sans_progres = 0;
    else if (++e->ticks_sans_progres >= TICKS_BLOCAGE) {
        e->bloque = 1;
        journal_ecrire(&e->journal, e->tick, "BLOCAGE : aucun robot n'a bouge depuis %d ticks", TICKS_BLOCAGE);
    }
    e->tick++;
    historique_enregistrer(e); /* etat au debut du tick suivant */
}

int simulation_terminee(const Entrepot *e)
{
    if (e->bloque || e->tick >= MAX_TICKS) return 1;
    return liste_est_vide(&e->commandes_a_venir) && liste_est_vide(&e->commandes_express) &&
           file_est_vide(&e->commandes_standard) && liste_est_vide(&e->commandes_en_preparation);
}

void simulation_signaler_blocage(Entrepot *e, FILE *sortie)
{
    if (!e->bloque) return;
    fprintf(sortie, "BLOCAGE detecte au tick %d : aucun robot n'a bouge pendant %d ticks.\n", e->tick,
            TICKS_BLOCAGE);
    fprintf(sortie, "Robots concernes :\n");
    for (const Maillon *m = e->robots.tete; m; m = m->suivant) {
        const Robot *r = m->donnee;
        if (!r->commande && r->etat != EN_PANNE && !r->doit_charger) continue;
        fprintf(sortie, "  %s (%s) en (%d,%d), %s, batterie %.1f %%, commande %s\n", r->id,
                robot_type_nom(r->type), r->pos.x, r->pos.y, robot_etat_nom(r->etat), r->batterie,
                r->commande ? r->commande->id : "-");
    }
}

void simulation_sans_affichage(Entrepot *e)
{
    while (!simulation_terminee(e)) simulation_tick(e);
}
