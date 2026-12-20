#include "statistiques.h"
#include "entrepot.h"
#include "robot.h"
#include "simulation.h"
#include "config.h"

long statistiques_distance_totale(const Entrepot *e)
{
    long total = 0;
    for (const Maillon *m = e->robots.tete; m; m = m->suivant) total += ((const Robot *)m->donnee)->distance;
    return total;
}

double statistiques_temps_moyen(const Entrepot *e)
{
    if (e->stats.terminees == 0) return 0.0;
    return (double)e->stats.somme_temps_preparation / (double)e->stats.terminees;
}

long statistiques_score(const Entrepot *e)
{
    long a_l_heure = e->stats.terminees - e->stats.en_retard;
    return 10 * a_l_heure + 3 * e->stats.en_retard - 50 * e->verificateur.erreurs - 20 * e->stats.pannes;
}

void statistiques_rapport(const Entrepot *e, FILE *sortie)
{
    long non_terminees = e->nb_commandes - e->stats.terminees - e->stats.refusees;
    fprintf(sortie, "===== Rapport de simulation =====\n");
    fprintf(sortie, "Scenario              : %s\n", DOSSIER_SCENARIO);
    fprintf(sortie, "Raccourcis            : %s\n", RACCOURCIS ? "oui" : "non (regle de base)");
    fprintf(sortie, "Ticks simules         : %d\n", e->tick);
    fprintf(sortie, "Commandes             : %d\n", e->nb_commandes);
    fprintf(sortie, "  terminees           : %ld (dont %ld en retard)\n", e->stats.terminees, e->stats.en_retard);
    fprintf(sortie, "  refusees            : %ld\n", e->stats.refusees);
    fprintf(sortie, "  non terminees       : %ld\n", non_terminees);
    fprintf(sortie, "Temps moyen de prep.  : %.1f ticks (arrivee -> dernier depot)\n", statistiques_temps_moyen(e));
    fprintf(sortie, "Distance totale       : %ld cases\n", statistiques_distance_totale(e));
    fprintf(sortie, "Erreurs verificateur  : %ld\n", e->verificateur.erreurs);
    fprintf(sortie, "Robots en panne       : %ld\n", e->stats.pannes);
    fprintf(sortie, "Blocage               : %s\n", e->bloque ? "oui" : "non");
    fprintf(sortie, "SCORE;%ld;terminees=%ld;en_retard=%ld;refusees=%ld;erreurs=%ld;pannes=%ld;ticks=%d\n",
            statistiques_score(e), e->stats.terminees, e->stats.en_retard, e->stats.refusees,
            e->verificateur.erreurs, e->stats.pannes, e->tick);
}
