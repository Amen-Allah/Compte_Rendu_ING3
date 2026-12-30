/*
 * memoire.c - Allocation de memoire par partitions (tableau dynamique)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "memoire.h"
#include "saisie.h"

const char *strategie_texte(Strategie s)
{
    switch (s) {
    case STRAT_FIRST_FIT: return "First-Fit";
    case STRAT_BEST_FIT:  return "Best-Fit";
    case STRAT_WORST_FIT: return "Worst-Fit";
    }
    return "?";
}

int memoire_init(Memoire *m, int capacite_initiale)
{
    if (capacite_initiale < 1)
        capacite_initiale = 4;
    m->blocs = malloc(capacite_initiale * sizeof *m->blocs);
    m->nb = 0;
    m->prochain_id = 1;
    if (m->blocs == NULL) {
        m->capacite = 0;
        return 0;
    }
    m->capacite = capacite_initiale;
    return 1;
}

void memoire_liberer(Memoire *m)
{
    free(m->blocs);
    m->blocs = NULL;
    m->nb = 0;
    m->capacite = 0;
    m->prochain_id = 1;
}

/* Double la capacite du tableau dynamique. */
static int agrandir(Memoire *m)
{
    int nouvelle = (m->capacite > 0) ? m->capacite * 2 : 4;
    Bloc *t = realloc(m->blocs, nouvelle * sizeof *t);
    if (t == NULL)
        return 0;
    m->blocs = t;
    m->capacite = nouvelle;
    return 1;
}

/* Ajoute un bloc avec tous ses champs (utilise par le chargement).
 * Renvoie l'id du bloc ou -1 en cas d'erreur memoire. */
int memoire_ajouter_bloc_complet(Memoire *m, int id, int taille, int pid, int utilise)
{
    Bloc *b;
    if (m->nb == m->capacite && !agrandir(m))
        return -1;
    b = &m->blocs[m->nb++];
    b->id = id;
    b->taille = taille;
    b->pid = pid;
    b->utilise = (pid >= 0) ? utilise : 0;
    if (id >= m->prochain_id)
        m->prochain_id = id + 1;
    return id;
}

int memoire_ajouter_bloc(Memoire *m, int taille)
{
    return memoire_ajouter_bloc_complet(m, m->prochain_id, taille, -1, 0);
}

static int indice_bloc(const Memoire *m, int id)
{
    int i;
    for (i = 0; i < m->nb; i++)
        if (m->blocs[i].id == id)
            return i;
    return -1;
}

Bloc *memoire_chercher_bloc(Memoire *m, int id)
{
    int i = indice_bloc(m, id);
    return (i >= 0) ? &m->blocs[i] : NULL;
}

/* Supprime un bloc libre.
 * Renvoie 1 si supprime, 0 si introuvable, -1 si le bloc est occupe. */
int memoire_supprimer_bloc(Memoire *m, int id)
{
    int i = indice_bloc(m, id);
    if (i < 0)
        return 0;
    if (m->blocs[i].pid != -1)
        return -1;
    memmove(&m->blocs[i], &m->blocs[i + 1], (m->nb - i - 1) * sizeof *m->blocs);
    m->nb--;
    return 1;
}

/* Cherche un bloc libre selon la strategie et l'attribue au processus.
 * Renvoie l'id du bloc alloue, ou -1 si aucun bloc ne convient. */
int memoire_allouer(Memoire *m, int pid, int besoin, Strategie s)
{
    int i, choisi = -1;

    for (i = 0; i < m->nb; i++) {
        const Bloc *b = &m->blocs[i];
        if (b->pid != -1 || b->taille < besoin)
            continue;
        if (s == STRAT_FIRST_FIT) {
            choisi = i;
            break;
        }
        if (choisi == -1 ||
            (s == STRAT_BEST_FIT  && b->taille < m->blocs[choisi].taille) ||
            (s == STRAT_WORST_FIT && b->taille > m->blocs[choisi].taille))
            choisi = i;
    }
    if (choisi == -1)
        return -1;

    m->blocs[choisi].pid = pid;
    m->blocs[choisi].utilise = besoin;
    return m->blocs[choisi].id;
}

/* Libere tous les blocs occupes par un processus. Renvoie leur nombre. */
int memoire_liberer_pid(Memoire *m, int pid)
{
    int i, nb = 0;
    for (i = 0; i < m->nb; i++) {
        if (m->blocs[i].pid == pid) {
            m->blocs[i].pid = -1;
            m->blocs[i].utilise = 0;
            nb++;
        }
    }
    return nb;
}

void memoire_tout_liberer(Memoire *m)
{
    int i;
    for (i = 0; i < m->nb; i++) {
        m->blocs[i].pid = -1;
        m->blocs[i].utilise = 0;
    }
}

int memoire_totale(const Memoire *m)
{
    int i, total = 0;
    for (i = 0; i < m->nb; i++)
        total += m->blocs[i].taille;
    return total;
}

int memoire_plus_grand_libre(const Memoire *m)
{
    int i, max = 0;
    for (i = 0; i < m->nb; i++)
        if (m->blocs[i].pid == -1 && m->blocs[i].taille > max)
            max = m->blocs[i].taille;
    return max;
}

/* ------------------------------------------------------------------ */
/*  Affichage                                                          */
/* ------------------------------------------------------------------ */

#define LARGEUR_BARRE 20
#define SEP_MEM "  +------+-----------+----------+-----------+-----------+----------------------+\n"

void memoire_afficher(const Memoire *m)
{
    int i, k;

    if (m->nb == 0) {
        printf("  Aucun bloc memoire. Ajoutez des blocs pour pouvoir allouer.\n");
        return;
    }
    printf(SEP_MEM);
    printf("  | Bloc | Taille Ko | Occupant | Utilise   | Frag. int | Occupation           |\n");
    printf(SEP_MEM);
    for (i = 0; i < m->nb; i++) {
        const Bloc *b = &m->blocs[i];
        int pleins = (b->taille > 0) ? (int)((long long)b->utilise * LARGEUR_BARRE / b->taille) : 0;
        char occupant[12];

        if (b->pid == -1)
            strcpy(occupant, "LIBRE");
        else
            snprintf(occupant, sizeof occupant, "P%d", b->pid);

        printf("  | B%-3d | %-9d | %s%-8s%s | %-9d | %-9d | ",
               b->id, b->taille, b->pid == -1 ? C_VERT : C_JAUNE, occupant, C_RESET,
               b->utilise, b->pid == -1 ? 0 : b->taille - b->utilise);
        printf("%s", C_JAUNE);
        for (k = 0; k < pleins; k++)
            putchar('#');
        printf("%s", C_RESET);
        for (k = pleins; k < LARGEUR_BARRE; k++)
            putchar('.');
        printf(" |\n");
    }
    printf(SEP_MEM);
}

void memoire_statistiques(const Memoire *m)
{
    int i, total = 0, occupe = 0, utilise = 0, nb_libres = 0;

    for (i = 0; i < m->nb; i++) {
        total += m->blocs[i].taille;
        if (m->blocs[i].pid == -1) {
            nb_libres++;
        } else {
            occupe += m->blocs[i].taille;
            utilise += m->blocs[i].utilise;
        }
    }
    printf("  Nombre de blocs              : %d (%d libres, %d occupes)\n",
           m->nb, nb_libres, m->nb - nb_libres);
    printf("  Capacite du tableau dynamique: %d cases\n", m->capacite);
    printf("  Memoire totale               : %d Ko\n", total);
    printf("  Memoire occupee (blocs)      : %d Ko\n", occupe);
    printf("  Memoire reellement utilisee  : %d Ko\n", utilise);
    printf("  Fragmentation interne        : %d Ko\n", occupe - utilise);
    printf("  Memoire libre                : %d Ko\n", total - occupe);
    printf("  Plus grand bloc libre        : %d Ko\n", memoire_plus_grand_libre(m));
    if (total > 0)
        printf("  Taux d'utilisation reel      : %.1f %%\n", 100.0 * utilise / total);
}
