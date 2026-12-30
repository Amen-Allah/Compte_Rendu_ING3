/*
 * ordonnancement.c - Simulation pas a pas (une unite de temps par tour)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ordonnancement.h"
#include "saisie.h"

const char *algo_texte(Algorithme a)
{
    switch (a) {
    case ALGO_FCFS:    return "FCFS (premier arrive)";
    case ALGO_SJF:     return "SJF (plus court d'abord)";
    case ALGO_PRIO_NP: return "Priorite non preemptive";
    case ALGO_PRIO_P:  return "Priorite preemptive";
    case ALGO_RR:      return "Round Robin";
    }
    return "?";
}

/* Ajoute une unite de temps au Gantt (fusion avec la tranche precedente). */
static int ajouter_tranche(Simulation *sim, int pid, int debut, int fin)
{
    if (sim->nb_tranches > 0) {
        Tranche *d = &sim->gantt[sim->nb_tranches - 1];
        if (d->pid == pid && d->fin == debut) {
            d->fin = fin;
            return 1;
        }
    }
    if (sim->nb_tranches == sim->cap_tranches) {
        int nc = sim->cap_tranches ? sim->cap_tranches * 2 : 16;
        Tranche *t = realloc(sim->gantt, nc * sizeof *t);
        if (t == NULL)
            return 0;
        sim->gantt = t;
        sim->cap_tranches = nc;
    }
    sim->gantt[sim->nb_tranches].pid = pid;
    sim->gantt[sim->nb_tranches].debut = debut;
    sim->gantt[sim->nb_tranches].fin = fin;
    sim->nb_tranches++;
    return 1;
}

/* Renvoie 1 si a doit passer avant b pour l'algorithme donne. */
static int passe_avant(const Processus *a, const Processus *b, Algorithme algo)
{
    int ka = 0, kb = 0;
    if (algo == ALGO_SJF) {
        ka = a->duree;
        kb = b->duree;
    } else if (algo == ALGO_PRIO_NP || algo == ALGO_PRIO_P) {
        ka = a->priorite;
        kb = b->priorite;
    }
    if (ka != kb)
        return ka < kb;
    if (a->arrivee != b->arrivee)
        return a->arrivee < b->arrivee;
    return a->pid < b->pid;
}

/* Choisit le meilleur processus arrive et non termine (-1 si aucun). */
static int choisir(const Processus *tab, int n, const int *reste, int t, Algorithme algo)
{
    int i, meilleur = -1;
    for (i = 0; i < n; i++)
        if (tab[i].arrivee <= t && reste[i] > 0 &&
            (meilleur < 0 || passe_avant(&tab[i], &tab[meilleur], algo)))
            meilleur = i;
    return meilleur;
}

void simulation_liberer(Simulation *sim)
{
    free(sim->res);
    free(sim->gantt);
    sim->res = NULL;
    sim->gantt = NULL;
    sim->n = sim->nb_tranches = sim->cap_tranches = 0;
}

/* Lance la simulation. Renvoie 1 si succes, 0 si erreur (allocation). */
int simuler(const Processus *tab, int n, Algorithme algo, int quantum, Simulation *sim)
{
    int *reste, *debut, *fin, *file_rr, *ordre;
    char *arrive;
    int i, j, t = 0, termines = 0, courant = -1, q_utilise = 0;
    int rr_tete = 0, rr_nb = 0, ok = 1;
    double s_att = 0, s_rot = 0, s_rep = 0;

    memset(sim, 0, sizeof *sim);
    sim->algo = algo;
    sim->quantum = quantum;
    if (n <= 0)
        return 0;

    sim->res = calloc(n, sizeof *sim->res);
    reste   = malloc(n * sizeof *reste);
    debut   = malloc(n * sizeof *debut);
    fin     = malloc(n * sizeof *fin);
    file_rr = malloc(n * sizeof *file_rr);
    ordre   = malloc(n * sizeof *ordre);
    arrive  = calloc(n, 1);
    if (!sim->res || !reste || !debut || !fin || !file_rr || !ordre || !arrive) {
        ok = 0;
        goto nettoyage;
    }

    /* ordre des indices par (arrivee, pid) : pour le tourniquet */
    for (i = 0; i < n; i++) {
        reste[i] = tab[i].duree;
        debut[i] = -1;
        fin[i] = 0;
        ordre[i] = i;
    }
    for (i = 1; i < n; i++) {
        int x = ordre[i];
        for (j = i - 1; j >= 0 && passe_avant(&tab[x], &tab[ordre[j]], ALGO_FCFS); j--)
            ordre[j + 1] = ordre[j];
        ordre[j + 1] = x;
    }

    while (termines < n) {
        /* 1. Arrivees a l'instant t */
        for (j = 0; j < n; j++) {
            i = ordre[j];
            if (!arrive[i] && tab[i].arrivee <= t) {
                arrive[i] = 1;
                if (algo == ALGO_RR) {
                    file_rr[(rr_tete + rr_nb) % n] = i;
                    rr_nb++;
                }
            }
        }

        /* 2. Choix du processus a executer */
        if (algo == ALGO_RR) {
            if (courant != -1 && q_utilise >= quantum) {   /* quantum epuise */
                file_rr[(rr_tete + rr_nb) % n] = courant;
                rr_nb++;
                courant = -1;
            }
            if (courant == -1 && rr_nb > 0) {
                courant = file_rr[rr_tete];
                rr_tete = (rr_tete + 1) % n;
                rr_nb--;
                q_utilise = 0;
            }
        } else if (algo == ALGO_PRIO_P) {
            courant = choisir(tab, n, reste, t, algo);   /* re-choix a chaque unite */
        } else if (courant == -1) {
            courant = choisir(tab, n, reste, t, algo);   /* non preemptif */
        }

        /* 3. Execution d'une unite de temps (ou CPU inactif) */
        if (courant == -1) {
            if (!ajouter_tranche(sim, -1, t, t + 1)) { ok = 0; goto nettoyage; }
            t++;
            continue;
        }
        if (debut[courant] < 0)
            debut[courant] = t;
        if (!ajouter_tranche(sim, tab[courant].pid, t, t + 1)) { ok = 0; goto nettoyage; }
        reste[courant]--;
        q_utilise++;
        t++;
        sim->temps_actif++;
        if (reste[courant] == 0) {
            fin[courant] = t;
            termines++;
            courant = -1;
            q_utilise = 0;
        }
    }

    /* 4. Calcul des resultats */
    sim->n = n;
    sim->duree_totale = t;
    for (i = 0; i < n; i++) {
        ResultatProc *r = &sim->res[i];
        r->pid = tab[i].pid;
        strcpy(r->nom, tab[i].nom);
        r->priorite = tab[i].priorite;
        r->arrivee = tab[i].arrivee;
        r->duree = tab[i].duree;
        r->debut = debut[i];
        r->fin = fin[i];
        r->rotation = fin[i] - tab[i].arrivee;
        r->attente = r->rotation - tab[i].duree;
        r->reponse = debut[i] - tab[i].arrivee;
        s_att += r->attente;
        s_rot += r->rotation;
        s_rep += r->reponse;
    }
    sim->attente_moy = s_att / n;
    sim->rotation_moy = s_rot / n;
    sim->reponse_moy = s_rep / n;

nettoyage:
    free(reste);
    free(debut);
    free(fin);
    free(file_rr);
    free(ordre);
    free(arrive);
    if (!ok)
        simulation_liberer(sim);
    return ok;
}

/* ------------------------------------------------------------------ */
/*  Affichage                                                          */
/* ------------------------------------------------------------------ */

#define SEG_PAR_LIGNE 10

static void afficher_gantt(const Simulation *sim)
{
    int debut_l, k;

    printf("  %sDiagramme de Gantt%s\n", C_GRAS, C_RESET);
    for (debut_l = 0; debut_l < sim->nb_tranches; debut_l += SEG_PAR_LIGNE) {
        int fin_l = debut_l + SEG_PAR_LIGNE;
        if (fin_l > sim->nb_tranches)
            fin_l = sim->nb_tranches;

        printf("  +");
        for (k = debut_l; k < fin_l; k++)
            printf("-------+");
        printf("\n  |");
        for (k = debut_l; k < fin_l; k++) {
            char lib[12];
            if (sim->gantt[k].pid < 0)
                printf(" %s%-6s%s|", C_BLEU, "idle", C_RESET);
            else {
                snprintf(lib, sizeof lib, "P%d", sim->gantt[k].pid);
                printf(" %s%-6s%s|", C_JAUNE, lib, C_RESET);
            }
        }
        printf("\n  +");
        for (k = debut_l; k < fin_l; k++)
            printf("-------+");
        printf("\n  ");
        for (k = debut_l; k < fin_l; k++)
            printf("%-8d", sim->gantt[k].debut);
        printf("%d\n", sim->gantt[fin_l - 1].fin);
    }
}

/* Moyenne du temps d'attente pour chaque niveau de priorite */
static void attente_par_priorite(const Simulation *sim, double moy[], int nb[])
{
    double somme[PRIO_MAX + 1] = { 0 };
    int i, p;
    for (p = 0; p <= PRIO_MAX; p++)
        nb[p] = 0;
    for (i = 0; i < sim->n; i++) {
        somme[sim->res[i].priorite] += sim->res[i].attente;
        nb[sim->res[i].priorite]++;
    }
    for (p = PRIO_MIN; p <= PRIO_MAX; p++)
        moy[p] = nb[p] ? somme[p] / nb[p] : 0.0;
}

#define SEP_RES "  +------+----------------------+------+-----+-------+-------+-----+---------+----------+---------+\n"

void simulation_afficher(const Simulation *sim)
{
    double moy[PRIO_MAX + 1], max = 0;
    int nb[PRIO_MAX + 1];
    int i, p, k;

    printf("  Algorithme : %s%s%s", C_GRAS, algo_texte(sim->algo), C_RESET);
    if (sim->algo == ALGO_RR)
        printf(" (quantum = %d)", sim->quantum);
    printf("\n\n");

    afficher_gantt(sim);

    printf("\n" SEP_RES);
    printf("  | PID  | Nom                  | Prio | Arr | Duree | Debut | Fin | Attente | Rotation | Reponse |\n");
    printf(SEP_RES);
    for (i = 0; i < sim->n; i++) {
        const ResultatProc *r = &sim->res[i];
        printf("  | %-4d | %-20s | %-4d | %-3d | %-5d | %-5d | %-3d | %-7d | %-8d | %-7d |\n",
               r->pid, r->nom, r->priorite, r->arrivee, r->duree, r->debut, r->fin,
               r->attente, r->rotation, r->reponse);
    }
    printf(SEP_RES);

    printf("\n  Temps d'attente moyen   : %s%.2f%s\n", C_VERT, sim->attente_moy, C_RESET);
    printf("  Temps de rotation moyen : %.2f\n", sim->rotation_moy);
    printf("  Temps de reponse moyen  : %.2f\n", sim->reponse_moy);
    printf("  Duree totale            : %d   (utilisation CPU : %.1f %%)\n",
           sim->duree_totale,
           sim->duree_totale ? 100.0 * sim->temps_actif / sim->duree_totale : 0.0);

    /* Temps d'attente moyen en fonction de la priorite */
    attente_par_priorite(sim, moy, nb);
    for (p = PRIO_MIN; p <= PRIO_MAX; p++)
        if (nb[p] && moy[p] > max)
            max = moy[p];

    printf("\n  %sTemps d'attente moyen par priorite%s\n", C_GRAS, C_RESET);
    for (p = PRIO_MIN; p <= PRIO_MAX; p++) {
        int longueur;
        if (nb[p] == 0) {
            printf("  Priorite %d : aucun processus\n", p);
            continue;
        }
        longueur = (max > 0) ? (int)(moy[p] * 30 / max + 0.5) : 0;
        printf("  Priorite %d (%d proc.) : %6.2f  %s", p, nb[p], moy[p], C_JAUNE);
        for (k = 0; k < longueur; k++)
            putchar('#');
        printf("%s\n", C_RESET);
    }
}

#define SEP_CMP "  +-------------------------------+----------+----------+----------+--------+--------+--------+--------+--------+\n"

void comparer_algorithmes(const Processus *tab, int n, int quantum)
{
    Simulation sim;
    double moy[PRIO_MAX + 1];
    int nb[PRIO_MAX + 1];
    double meilleure = -1;
    int a, p, meilleur_algo = 0;

    printf(SEP_CMP);
    printf("  | Algorithme                    | Att. moy | Rot. moy | Rep. moy |");
    for (p = PRIO_MIN; p <= PRIO_MAX; p++)
        printf(" Att.P%d |", p);
    printf("\n" SEP_CMP);

    for (a = ALGO_FCFS; a <= ALGO_RR; a++) {
        char nom[40];
        if (!simuler(tab, n, (Algorithme)a, quantum, &sim)) {
            msg_erreur("Memoire insuffisante pour simuler %s.", algo_texte((Algorithme)a));
            continue;
        }
        if (a == ALGO_RR)
            snprintf(nom, sizeof nom, "Round Robin (q=%d)", quantum);
        else
            snprintf(nom, sizeof nom, "%s", algo_texte((Algorithme)a));

        attente_par_priorite(&sim, moy, nb);
        printf("  | %-29s | %8.2f | %8.2f | %8.2f |", nom,
               sim.attente_moy, sim.rotation_moy, sim.reponse_moy);
        for (p = PRIO_MIN; p <= PRIO_MAX; p++) {
            if (nb[p])
                printf(" %6.2f |", moy[p]);
            else
                printf("    -   |");
        }
        printf("\n");

        if (meilleure < 0 || sim.attente_moy < meilleure) {
            meilleure = sim.attente_moy;
            meilleur_algo = a;
        }
        simulation_liberer(&sim);
    }
    printf(SEP_CMP);
    if (meilleur_algo)
        printf("\n  Meilleur temps d'attente moyen : %s%s (%.2f)%s\n", C_VERT,
               algo_texte((Algorithme)meilleur_algo), meilleure, C_RESET);
    printf("  Remarque : avec les algorithmes a priorite, les priorites hautes (1)\n"
           "  attendent moins, au risque de faire attendre longtemps les basses (famine).\n");
}
