/*
 * ordonnancement.h - Simulation d'algorithmes d'ordonnancement CPU
 *
 * Calcule pour chaque processus : debut, fin, temps d'attente,
 * temps de rotation (turnaround) et temps de reponse, puis le
 * temps d'attente moyen global et PAR PRIORITE.
 */
#ifndef ORDONNANCEMENT_H
#define ORDONNANCEMENT_H

#include "processus.h"

typedef enum {
    ALGO_FCFS = 1,   /* Premier arrive, premier servi           */
    ALGO_SJF,        /* Plus court d'abord (non preemptif)      */
    ALGO_PRIO_NP,    /* Priorite, non preemptif                 */
    ALGO_PRIO_P,     /* Priorite, preemptif                     */
    ALGO_RR          /* Tourniquet (Round Robin) avec quantum   */
} Algorithme;

#define NB_ALGOS 5

typedef struct {
    int pid;
    char nom[TAILLE_NOM];
    int priorite, arrivee, duree;
    int debut, fin;
    int attente;     /* fin - arrivee - duree */
    int rotation;    /* fin - arrivee         */
    int reponse;     /* debut - arrivee       */
} ResultatProc;

/* Une tranche du diagramme de Gantt (pid = -1 : CPU inactif) */
typedef struct {
    int pid;
    int debut, fin;
} Tranche;

typedef struct {
    Algorithme algo;
    int quantum;
    ResultatProc *res;     /* tableau dynamique de n resultats      */
    int n;
    Tranche *gantt;        /* tableau dynamique agrandi par realloc */
    int nb_tranches, cap_tranches;
    int duree_totale, temps_actif;
    double attente_moy, rotation_moy, reponse_moy;
} Simulation;

const char *algo_texte(Algorithme a);

int  simuler(const Processus *tab, int n, Algorithme algo, int quantum, Simulation *sim);
void simulation_afficher(const Simulation *sim);
void simulation_liberer(Simulation *sim);
void comparer_algorithmes(const Processus *tab, int n, int quantum);

#endif
