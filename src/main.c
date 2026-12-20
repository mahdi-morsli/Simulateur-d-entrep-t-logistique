#include <stdio.h>
#include <stdlib.h>
#include "config.h"
#include "entrepot.h"
#include "fichiers.h"
#include "simulation.h"
#include "statistiques.h"
#include "interface.h"
#include "lancement.h"

/* Aucun argument : tous les parametres sont dans config.h. */
int main(void)
{
    lancement_terminal(); /* double-clic : ouvre un terminal (Linux) */
    srand(GRAINE); /* determinisme : meme graine, memes resultats */

    Entrepot e;
    entrepot_init(&e);
    if (!scenario_charger(&e, DOSSIER_SCENARIO)) {
        fprintf(stderr, "Scenario invalide : %s\n", DOSSIER_SCENARIO);
        entrepot_liberer(&e);
        return 1;
    }
    if (!entrepot_preparer(&e) || !simulation_initialiser(&e)) {
        fprintf(stderr, "Memoire insuffisante\n");
        entrepot_liberer(&e);
        return 1;
    }
    journal_ouvrir(&e.journal, FICHIER_JOURNAL);

    if (AFFICHAGE_ACTIF) interface_executer(&e);
    else simulation_sans_affichage(&e);

    simulation_signaler_blocage(&e, stdout);
    statistiques_rapport(&e, stdout); /* derniere ligne : SCORE;... */
    entrepot_liberer(&e);
    return 0;
}
