/*
 * main.c - Programme principal : menus iteratifs du simulateur
 *
 * Projet Programmation C : Gestion de processus et de memoire
 *   - file d'attente de processus (liste chainee)      -> processus.c
 *   - allocation des ressources memoire (tableau dyn.)  -> memoire.c
 *   - lien file / memoire                               -> systeme.c
 *   - ordonnancement et temps d'attente par priorite    -> ordonnancement.c
 *   - sauvegarde / chargement en fichiers               -> fichier.c
 *   - saisies securisees                                -> saisie.c
 */
#include <stdio.h>
#include <stdlib.h>
#include "saisie.h"
#include "processus.h"
#include "memoire.h"
#include "systeme.h"
#include "ordonnancement.h"
#include "fichier.h"

#define PID_MAX 1000000

/* ================================================================== */
/*  Affichage commun                                                   */
/* ================================================================== */

static void afficher_banniere(void)
{
    printf("%s%s", C_GRAS, C_CYAN);
    printf("  ==================================================================\n");
    printf("     SIMULATEUR DE GESTION DE PROCESSUS ET DE MEMOIRE  (langage C)\n");
    printf("  ==================================================================\n");
    printf("%s", C_RESET);
}

static void afficher_etat(const Systeme *s)
{
    printf("  File : %d processus (%s%d prets%s, %s%d bloques%s) | Termines : %d\n",
           s->file.taille,
           C_VERT, file_compter_etat(&s->file, ETAT_PRET), C_RESET,
           C_ROUGE, file_compter_etat(&s->file, ETAT_BLOQUE), C_RESET,
           s->termines.taille);
    printf("  Memoire : %d blocs, %d Ko | Strategie : %s",
           s->memoire.nb, memoire_totale(&s->memoire), strategie_texte(s->strategie));
    if (s->modifie)
        printf("  %s[non sauvegarde]%s", C_JAUNE, C_RESET);
    printf("\n");
}

static void entete_ecran(const Systeme *s, const char *sous_titre)
{
    effacer_ecran();
    afficher_banniere();
    afficher_etat(s);
    titre(sous_titre);
}

/* ================================================================== */
/*  1. Gestion de la file d'attente                                    */
/* ================================================================== */

static void action_ajouter(Systeme *s)
{
    char nom[TAILLE_NOM];
    int prio, arrivee, duree, mem, pid;
    Processus *p;

    lire_chaine("Nom du processus (20 car. max)", nom, sizeof nom);
    prio    = lire_entier("Priorite (1 = haute, 5 = basse)", PRIO_MIN, PRIO_MAX);
    arrivee = lire_entier("Instant d'arrivee", 0, ARRIVEE_MAX);
    duree   = lire_entier("Duree d'execution (unites de temps)", 1, DUREE_MAX);
    mem     = lire_entier("Memoire requise (Ko)", 1, TAILLE_BLOC_MAX);

    pid = systeme_ajouter_processus(s, nom, prio, arrivee, duree, mem);
    if (pid < 0) {
        msg_erreur("Allocation dynamique impossible : processus non ajoute.");
        return;
    }
    p = file_chercher_pid(&s->file, pid);
    msg_succes("Processus P%d \"%s\" ajoute en queue de file.", pid, nom);
    if (p->etat == ETAT_PRET)
        msg_info("Bloc B%d alloue (%s).", p->bloc_id, strategie_texte(s->strategie));
    else
        msg_attention("Aucun bloc libre de %d Ko ou plus : processus BLOQUE en attente de memoire.", mem);
}

static void action_executer(Systeme *s)
{
    Processus p;
    int debloques;

    if (file_est_vide(&s->file)) {
        msg_erreur("La file d'attente est vide.");
        return;
    }
    if (!systeme_executer_suivant(s, &p)) {
        msg_erreur("Aucun processus PRET : tous attendent de la memoire.");
        msg_info("Ajoutez un bloc memoire ou supprimez un processus.");
        return;
    }
    msg_succes("Processus P%d \"%s\" retire de la file et execute (%d unites).",
               p.pid, p.nom, p.duree);
    msg_info("Sa memoire a ete liberee ; il est maintenant dans l'historique.");
    debloques = systeme_reallouer_bloques(s);
    if (debloques > 0)
        msg_succes("%d processus bloque(s) ont obtenu un bloc memoire.", debloques);
}

static void action_supprimer(Systeme *s)
{
    Processus p;
    int pid, debloques;

    if (file_est_vide(&s->file)) {
        msg_erreur("La file d'attente est vide.");
        return;
    }
    file_afficher(&s->file, "File d'attente");
    pid = lire_entier("PID du processus a supprimer", 1, PID_MAX);
    if (file_chercher_pid(&s->file, pid) == NULL) {
        msg_erreur("Aucun processus avec le PID %d dans la file.", pid);
        return;
    }
    if (!confirmer("Confirmer la suppression")) {
        msg_info("Suppression annulee.");
        return;
    }
    systeme_supprimer_processus(s, pid, &p);
    msg_succes("Processus P%d \"%s\" supprime, memoire liberee.", p.pid, p.nom);
    debloques = systeme_reallouer_bloques(s);
    if (debloques > 0)
        msg_succes("%d processus bloque(s) ont obtenu un bloc memoire.", debloques);
}

static void action_modifier(Systeme *s)
{
    char nom[TAILLE_NOM];
    int pid, prio, arrivee, duree, mem;
    Processus *p;

    if (file_est_vide(&s->file)) {
        msg_erreur("La file d'attente est vide.");
        return;
    }
    file_afficher(&s->file, "File d'attente");
    pid = lire_entier("PID du processus a modifier", 1, PID_MAX);
    p = file_chercher_pid(&s->file, pid);
    if (p == NULL) {
        msg_erreur("Aucun processus avec le PID %d dans la file.", pid);
        return;
    }

    msg_info("Appuyez sur Entree pour garder la valeur actuelle.");
    lire_chaine_defaut("Nom", nom, sizeof nom, p->nom);
    prio    = lire_entier_defaut("Priorite", PRIO_MIN, PRIO_MAX, p->priorite);
    arrivee = lire_entier_defaut("Instant d'arrivee", 0, ARRIVEE_MAX, p->arrivee);
    duree   = lire_entier_defaut("Duree", 1, DUREE_MAX, p->duree);
    mem     = lire_entier_defaut("Memoire (Ko)", 1, TAILLE_BLOC_MAX, p->memoire);

    systeme_modifier_processus(s, pid, nom, prio, arrivee, duree, mem);
    p = file_chercher_pid(&s->file, pid);
    msg_succes("Processus P%d modifie.", pid);
    processus_afficher_entete();
    processus_afficher_ligne(p);
    processus_afficher_pied();
    if (p->etat == ETAT_BLOQUE)
        msg_attention("Pas de bloc suffisant pour %d Ko : processus BLOQUE.", p->memoire);
    if (systeme_reallouer_bloques(s) > 0)
        msg_succes("Des processus bloques ont obtenu de la memoire.");
}

static void action_rechercher(Systeme *s)
{
    int choix, nb;
    Processus *p;
    char motif[TAILLE_NOM];

    printf("  1. Par PID\n  2. Par nom (ou partie du nom)\n  3. Par priorite\n");
    choix = lire_entier("Type de recherche", 1, 3);

    if (choix == 1) {
        int pid = lire_entier("PID", 1, PID_MAX);
        p = file_chercher_pid(&s->file, pid);
        if (p == NULL)
            p = file_chercher_pid(&s->termines, pid);
        if (p == NULL) {
            msg_erreur("Aucun processus avec le PID %d.", pid);
            return;
        }
        processus_afficher_entete();
        processus_afficher_ligne(p);
        processus_afficher_pied();
    } else if (choix == 2) {
        lire_chaine("Nom recherche", motif, sizeof motif);
        nb = file_chercher_nom(&s->file, motif);
        if (nb == 0)
            msg_erreur("Aucun processus dont le nom contient \"%s\".", motif);
        else
            msg_succes("%d processus trouve(s).", nb);
    } else {
        int prio = lire_entier("Priorite", PRIO_MIN, PRIO_MAX);
        nb = file_afficher_priorite(&s->file, prio);
        if (nb == 0)
            msg_erreur("Aucun processus de priorite %d.", prio);
        else
            msg_succes("%d processus trouve(s).", nb);
    }
}

static void action_trier(Systeme *s)
{
    int critere, ordre;

    if (s->file.taille < 2) {
        msg_erreur("Il faut au moins 2 processus pour trier.");
        return;
    }
    printf("  1. PID   2. Priorite   3. Arrivee   4. Duree   5. Memoire   6. Nom\n");
    critere = lire_entier("Critere de tri", TRI_PID, TRI_NOM);
    ordre = lire_entier("Ordre (1 = croissant, 2 = decroissant)", 1, 2);
    file_trier(&s->file, (CritereTri)critere, ordre == 1);
    s->modifie = 1;
    msg_succes("File triee (l'ordre de la file change l'ordre d'execution).");
    file_afficher(&s->file, "File d'attente triee");
}

static void menu_file(Systeme *s)
{
    int choix;
    do {
        entete_ecran(s, "GESTION DE LA FILE D'ATTENTE");
        printf("  1. Ajouter un processus (enfiler)\n");
        printf("  2. Executer le prochain processus pret (retrait)\n");
        printf("  3. Supprimer un processus\n");
        printf("  4. Modifier un processus\n");
        printf("  5. Rechercher un processus\n");
        printf("  6. Afficher la file d'attente\n");
        printf("  7. Trier la file\n");
        printf("  8. Historique des processus termines\n");
        printf("  9. Statistiques\n");
        printf("  0. Retour au menu principal\n\n");
        choix = lire_entier("Votre choix", 0, 9);
        printf("\n");

        switch (choix) {
        case 1: action_ajouter(s); break;
        case 2: action_executer(s); break;
        case 3: action_supprimer(s); break;
        case 4: action_modifier(s); break;
        case 5: action_rechercher(s); break;
        case 6: file_afficher(&s->file, "File d'attente (tete en haut)"); break;
        case 7: action_trier(s); break;
        case 8: file_afficher(&s->termines, "Historique des processus termines"); break;
        case 9: systeme_statistiques(s); break;
        default: break;
        }
        if (choix != 0)
            pause_ecran();
    } while (choix != 0);
}

/* ================================================================== */
/*  2. Gestion de la memoire (ressources)                              */
/* ================================================================== */

static void action_ajouter_bloc(Systeme *s)
{
    int taille = lire_entier("Taille du nouveau bloc (Ko)", 1, TAILLE_BLOC_MAX);
    int id = memoire_ajouter_bloc(&s->memoire, taille);
    int debloques;
    if (id < 0) {
        msg_erreur("Allocation dynamique impossible.");
        return;
    }
    s->modifie = 1;
    journal("BLOC      B%d ajoute (%d Ko)", id, taille);
    msg_succes("Bloc B%d de %d Ko ajoute.", id, taille);
    debloques = systeme_reallouer_bloques(s);
    if (debloques > 0)
        msg_succes("%d processus bloque(s) ont obtenu un bloc memoire.", debloques);
}

static void action_supprimer_bloc(Systeme *s)
{
    int id, r;
    if (s->memoire.nb == 0) {
        msg_erreur("Aucun bloc memoire.");
        return;
    }
    memoire_afficher(&s->memoire);
    id = lire_entier("Numero du bloc a supprimer (ex: 3 pour B3)", 1, PID_MAX);
    r = memoire_supprimer_bloc(&s->memoire, id);
    if (r == 0)
        msg_erreur("Le bloc B%d n'existe pas.", id);
    else if (r < 0)
        msg_erreur("Le bloc B%d est occupe : executez ou supprimez d'abord son processus.", id);
    else {
        s->modifie = 1;
        journal("BLOC      B%d supprime", id);
        msg_succes("Bloc B%d supprime.", id);
    }
}

static void action_strategie(Systeme *s)
{
    int choix;
    printf("  1. First-Fit : premier bloc libre assez grand (rapide)\n");
    printf("  2. Best-Fit  : plus petit bloc suffisant (moins de gaspillage)\n");
    printf("  3. Worst-Fit : plus grand bloc libre\n");
    choix = lire_entier("Strategie", STRAT_FIRST_FIT, STRAT_WORST_FIT);
    s->strategie = (Strategie)choix;
    s->modifie = 1;
    msg_succes("Strategie : %s.", strategie_texte(s->strategie));
    if (s->file.taille > 0 &&
        confirmer("Reallouer maintenant tous les processus avec cette strategie")) {
        int bloques = systeme_reallouer_tout(s);
        memoire_afficher(&s->memoire);
        msg_info("%d processus bloque(s) avec %s.", bloques, strategie_texte(s->strategie));
    }
}

static void action_comparer_strategies(Systeme *s)
{
    Strategie origine = s->strategie;
    int st;

    if (s->file.taille == 0 || s->memoire.nb == 0) {
        msg_erreur("Il faut des processus et des blocs memoire.");
        return;
    }
    for (st = STRAT_FIRST_FIT; st <= STRAT_WORST_FIT; st++) {
        int bloques;
        s->strategie = (Strategie)st;
        bloques = systeme_reallouer_tout(s);
        printf("  %s--- %s : %d processus bloque(s) ---%s\n",
               C_GRAS, strategie_texte(s->strategie), bloques, C_RESET);
        memoire_afficher(&s->memoire);
        printf("\n");
    }
    s->strategie = origine;
    systeme_reallouer_tout(s);
    msg_info("Allocation remise avec la strategie courante (%s).", strategie_texte(origine));
}

static void menu_memoire(Systeme *s)
{
    int choix, n;
    do {
        entete_ecran(s, "GESTION DE LA MEMOIRE (RESSOURCES)");
        printf("  1. Afficher la carte memoire\n");
        printf("  2. Ajouter un bloc memoire\n");
        printf("  3. Supprimer un bloc libre\n");
        printf("  4. Changer la strategie d'allocation\n");
        printf("  5. Relancer l'allocation des processus bloques\n");
        printf("  6. Comparer First-Fit / Best-Fit / Worst-Fit\n");
        printf("  7. Statistiques memoire\n");
        printf("  0. Retour au menu principal\n\n");
        choix = lire_entier("Votre choix", 0, 7);
        printf("\n");

        switch (choix) {
        case 1: memoire_afficher(&s->memoire); break;
        case 2: action_ajouter_bloc(s); break;
        case 3: action_supprimer_bloc(s); break;
        case 4: action_strategie(s); break;
        case 5:
            n = systeme_reallouer_bloques(s);
            if (n > 0)
                msg_succes("%d processus debloque(s).", n);
            else
                msg_info("Aucun processus n'a pu etre debloque.");
            break;
        case 6: action_comparer_strategies(s); break;
        case 7: memoire_statistiques(&s->memoire); break;
        default: break;
        }
        if (choix != 0)
            pause_ecran();
    } while (choix != 0);
}

/* ================================================================== */
/*  3. Ordonnancement et temps d'attente                               */
/* ================================================================== */

static void menu_ordonnancement(Systeme *s)
{
    int choix, n, quantum = 2;
    Processus *tab;
    Simulation sim;

    do {
        entete_ecran(s, "ORDONNANCEMENT ET TEMPS D'ATTENTE");
        printf("  Simulation sur les processus de la file d'attente.\n\n");
        printf("  1. FCFS  - premier arrive, premier servi\n");
        printf("  2. SJF   - plus court d'abord\n");
        printf("  3. Priorite non preemptive\n");
        printf("  4. Priorite preemptive\n");
        printf("  5. Round Robin (tourniquet)\n");
        printf("  6. Comparer tous les algorithmes\n");
        printf("  0. Retour au menu principal\n\n");
        choix = lire_entier("Votre choix", 0, 6);
        printf("\n");
        if (choix == 0)
            break;

        tab = file_vers_tableau(&s->file, &n);
        if (tab == NULL) {
            msg_erreur("La file est vide : ajoutez des processus d'abord.");
            pause_ecran();
            continue;
        }
        if (choix == ALGO_RR || choix == 6)
            quantum = lire_entier("Quantum de temps", 1, 100);

        if (choix == 6) {
            comparer_algorithmes(tab, n, quantum);
        } else if (simuler(tab, n, (Algorithme)choix, quantum, &sim)) {
            simulation_afficher(&sim);
            journal("SIMULATION %s : attente moyenne = %.2f",
                    algo_texte((Algorithme)choix), sim.attente_moy);
            simulation_liberer(&sim);
        } else {
            msg_erreur("Memoire insuffisante pour la simulation.");
        }
        free(tab);
        pause_ecran();
    } while (choix != 0);
}

/* ================================================================== */
/*  Sauvegarde / chargement / exemple                                  */
/* ================================================================== */

static void action_sauvegarder(Systeme *s)
{
    if (fichier_sauvegarder(s))
        msg_succes("Donnees sauvegardees dans %s, %s et %s.",
                   FICHIER_PROCESSUS, FICHIER_HISTORIQUE, FICHIER_MEMOIRE);
    else
        msg_erreur("Echec de l'ecriture des fichiers (droits, disque plein ?).");
}

static void action_charger(Systeme *s)
{
    int invalides;
    if (s->modifie && !confirmer("Des modifications seront perdues. Continuer")) {
        msg_info("Chargement annule.");
        return;
    }
    if (!fichier_charger(s, &invalides)) {
        msg_erreur("Aucune sauvegarde trouvee (%s / %s).", FICHIER_PROCESSUS, FICHIER_MEMOIRE);
        return;
    }
    msg_succes("Donnees chargees : %d processus, %d termines, %d blocs memoire.",
               s->file.taille, s->termines.taille, s->memoire.nb);
    if (invalides > 0)
        msg_attention("%d ligne(s) invalide(s) ignoree(s) dans les fichiers.", invalides);
}

static void action_exemple(Systeme *s)
{
    if ((s->file.taille > 0 || s->memoire.nb > 0) &&
        !confirmer("Remplacer les donnees actuelles par l'exemple")) {
        msg_info("Operation annulee.");
        return;
    }
    systeme_charger_exemple(s);
    msg_succes("Exemple charge : 5 blocs memoire et 7 processus.");
    file_afficher(&s->file, "File d'attente");
    printf("\n");
    memoire_afficher(&s->memoire);
}

/* ================================================================== */
/*  Programme principal                                                */
/* ================================================================== */

int main(void)
{
    Systeme sys;
    int choix, invalides;

    console_init();
    systeme_init(&sys);

    effacer_ecran();
    afficher_banniere();
    if (fichier_charger(&sys, &invalides)) {
        msg_succes("Sauvegarde precedente chargee automatiquement.");
        if (invalides > 0)
            msg_attention("%d ligne(s) invalide(s) ignoree(s).", invalides);
    } else {
        msg_info("Aucune sauvegarde : demarrage a vide (option 6 = donnees d'exemple).");
    }
    pause_ecran();

    do {
        entete_ecran(&sys, "MENU PRINCIPAL");
        printf("  1. Gestion de la file d'attente des processus\n");
        printf("  2. Gestion de la memoire (allocation des ressources)\n");
        printf("  3. Ordonnancement et temps d'attente moyen\n");
        printf("  4. Sauvegarder les donnees\n");
        printf("  5. Charger les donnees\n");
        printf("  6. Charger un jeu de donnees d'exemple\n");
        printf("  0. Quitter\n\n");
        choix = lire_entier("Votre choix", 0, 6);
        printf("\n");

        switch (choix) {
        case 1: menu_file(&sys); break;
        case 2: menu_memoire(&sys); break;
        case 3: menu_ordonnancement(&sys); break;
        case 4: action_sauvegarder(&sys); pause_ecran(); break;
        case 5: action_charger(&sys); pause_ecran(); break;
        case 6: action_exemple(&sys); pause_ecran(); break;
        case 0:
            if (sys.modifie && confirmer("Sauvegarder avant de quitter"))
                action_sauvegarder(&sys);
            break;
        }
    } while (choix != 0);

    systeme_liberer(&sys);
    printf("\n  Au revoir !\n");
    return EXIT_SUCCESS;
}
