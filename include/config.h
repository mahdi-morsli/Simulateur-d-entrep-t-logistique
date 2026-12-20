#ifndef CONFIG_H
#define CONFIG_H

/* =====================================================================
 * Parametres du simulateur : le programme ne prend AUCUN argument.
 * Le jour de la soutenance : changer DOSSIER_SCENARIO puis relancer `make`.
 * (Les #ifndef permettent aussi de les fixer a la compilation, ex. pour les
 *  essais : make CFLAGS_EXTRA='-DAFFICHAGE_ACTIF=0'.)
 * ===================================================================== */

#ifndef DOSSIER_SCENARIO
#define DOSSIER_SCENARIO      "scenarios/01_exemple"
#endif
#ifndef AFFICHAGE_ACTIF
#define AFFICHAGE_ACTIF       1        /* 1 : mode interactif, 0 : mode sans affichage */
#endif
#ifndef GRAINE
#define GRAINE                42u      /* graine passee a srand()                     */
#endif
#ifndef MAX_TICKS
#define MAX_TICKS             50000    /* nombre maximal de ticks simules              */
#endif
#ifndef AFFICHAGE_UNICODE
#define AFFICHAGE_UNICODE     1        /* 1 : cadres et fleches Unicode, 0 : ASCII seul  */
#endif
#ifndef LARGEUR_TERMINAL
#define LARGEUR_TERMINAL      0        /* 0 : detectee automatiquement, sinon en colonnes */
#endif
#ifndef DELAI_AFFICHAGE_MS
#define DELAI_AFFICHAGE_MS    150      /* vitesse initiale de l'affichage (ms / tick)  */
#endif

/* ----- Choix de simulation (niveau 2) ----- */
#ifndef RACCOURCIS
#define RACCOURCIS            1        /* 0 : regle de base, 1 : descente par l'allee la plus rapide */
#endif
#ifndef PARKING_EN_STATION
#define PARKING_EN_STATION    1        /* 1 : un robot libre se gare dans une station de charge libre */
#endif

/* ----- Constantes du cahier des charges ----- */
#define TAILLE_HISTORIQUE       300
#define TICKS_BLOCAGE           20
#define CAPACITE_FILE_STATION   3
#define RECHARGE_PAR_TICK       5.0
#define FICHIER_JOURNAL         "simulation.log"

/* ----- Reglages internes ----- */
#define MAX_COMMANDES_EXAMINEES 64     /* commandes examinees par tick pour l'affectation */
#define DISTANCE_ENTREE_FILE    12     /* un robot entre dans la file de sa station a moins de N cases */
#define SEUIL_DEPART_CHARGE     80.0   /* % a partir duquel un robot cede la station de charge */
#define JOURNAL_LIGNES          6      /* derniers messages gardes pour l'affichage      */

#endif /* CONFIG_H */
