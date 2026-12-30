/*
 * fichier.c - Sauvegarde / chargement en fichiers texte et journal
 *
 * Format (une ligne par element, champs separes par ';') :
 *   processus.txt / historique.txt :
 *       PROCHAIN_PID;n
 *       pid;nom;priorite;arrivee;duree;memoire;bloc;etat
 *   memoire.txt :
 *       STRATEGIE;s
 *       id;taille;pid;utilise
 * Les lignes commencant par '#' sont des commentaires.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <time.h>
#include "fichier.h"

#define TAILLE_LIGNE 256

void journal(const char *fmt, ...)
{
    FILE *f = fopen(FICHIER_JOURNAL, "a");
    time_t maintenant;
    char date[32];
    va_list ap;

    if (f == NULL)
        return;   /* le journal est optionnel : on n'interrompt pas le programme */
    maintenant = time(NULL);
    strftime(date, sizeof date, "%Y-%m-%d %H:%M:%S", localtime(&maintenant));
    fprintf(f, "[%s] ", date);
    va_start(ap, fmt);
    vfprintf(f, fmt, ap);
    va_end(ap);
    fputc('\n', f);
    fclose(f);
}

/* ------------------------------------------------------------------ */
/*  Sauvegarde                                                         */
/* ------------------------------------------------------------------ */

static int ecrire_file(const char *chemin, const FileAttente *f, int prochain_pid)
{
    const Noeud *n;
    int ok;
    FILE *fp = fopen(chemin, "w");
    if (fp == NULL)
        return 0;

    fprintf(fp, "# pid;nom;priorite;arrivee;duree;memoire;bloc;etat\n");
    fprintf(fp, "PROCHAIN_PID;%d\n", prochain_pid);
    for (n = f->tete; n != NULL; n = n->suivant) {
        const Processus *p = &n->proc;
        fprintf(fp, "%d;%s;%d;%d;%d;%d;%d;%d\n", p->pid, p->nom, p->priorite,
                p->arrivee, p->duree, p->memoire, p->bloc_id, (int)p->etat);
    }
    ok = !ferror(fp);
    if (fclose(fp) != 0)
        ok = 0;
    return ok;
}

static int ecrire_memoire(const char *chemin, const Memoire *m, Strategie s)
{
    int i, ok;
    FILE *fp = fopen(chemin, "w");
    if (fp == NULL)
        return 0;

    fprintf(fp, "# id;taille;pid;utilise   (pid = -1 : bloc libre)\n");
    fprintf(fp, "STRATEGIE;%d\n", (int)s);
    for (i = 0; i < m->nb; i++)
        fprintf(fp, "%d;%d;%d;%d\n", m->blocs[i].id, m->blocs[i].taille,
                m->blocs[i].pid, m->blocs[i].utilise);
    ok = !ferror(fp);
    if (fclose(fp) != 0)
        ok = 0;
    return ok;
}

int fichier_sauvegarder(Systeme *s)
{
    int ok = ecrire_file(FICHIER_PROCESSUS, &s->file, s->prochain_pid)
          && ecrire_file(FICHIER_HISTORIQUE, &s->termines, s->prochain_pid)
          && ecrire_memoire(FICHIER_MEMOIRE, &s->memoire, s->strategie);
    if (ok) {
        s->modifie = 0;
        journal("SAUVEGARDE %d processus, %d termines, %d blocs",
                s->file.taille, s->termines.taille, s->memoire.nb);
    }
    return ok;
}

/* ------------------------------------------------------------------ */
/*  Chargement                                                         */
/* ------------------------------------------------------------------ */

static int ligne_ignorable(const char *ligne)
{
    return ligne[0] == '#' || ligne[0] == '\n' || ligne[0] == '\r' || ligne[0] == '\0';
}

/* Lit un fichier de processus. Renvoie le nombre de lignes invalides,
 * ou -1 si le fichier n'existe pas. */
static int lire_file(const char *chemin, FileAttente *f, int *prochain_pid)
{
    char ligne[TAILLE_LIGNE];
    int invalides = 0;
    FILE *fp = fopen(chemin, "r");
    if (fp == NULL)
        return -1;

    while (fgets(ligne, sizeof ligne, fp) != NULL) {
        Processus p;
        int etat, val;

        if (ligne_ignorable(ligne))
            continue;
        if (sscanf(ligne, "PROCHAIN_PID;%d", &val) == 1) {
            if (val > *prochain_pid)
                *prochain_pid = val;
            continue;
        }
        memset(&p, 0, sizeof p);
        if (sscanf(ligne, "%d;%20[^;];%d;%d;%d;%d;%d;%d", &p.pid, p.nom, &p.priorite,
                   &p.arrivee, &p.duree, &p.memoire, &p.bloc_id, &etat) != 8
            || p.pid <= 0
            || p.priorite < PRIO_MIN || p.priorite > PRIO_MAX
            || p.arrivee < 0 || p.arrivee > ARRIVEE_MAX
            || p.duree < 1 || p.duree > DUREE_MAX
            || p.memoire < 1 || p.memoire > TAILLE_BLOC_MAX
            || etat < ETAT_PRET || etat > ETAT_TERMINE
            || file_chercher_pid(f, p.pid) != NULL) {
            invalides++;
            continue;
        }
        p.etat = (EtatProcessus)etat;
        if (!file_enfiler(f, p))
            invalides++;
    }
    fclose(fp);
    return invalides;
}

static int lire_memoire(const char *chemin, Memoire *m, Strategie *strat)
{
    char ligne[TAILLE_LIGNE];
    int invalides = 0;
    FILE *fp = fopen(chemin, "r");
    if (fp == NULL)
        return -1;

    while (fgets(ligne, sizeof ligne, fp) != NULL) {
        int id, taille, pid, utilise, s;

        if (ligne_ignorable(ligne))
            continue;
        if (sscanf(ligne, "STRATEGIE;%d", &s) == 1) {
            if (s >= STRAT_FIRST_FIT && s <= STRAT_WORST_FIT)
                *strat = (Strategie)s;
            else
                invalides++;
            continue;
        }
        if (sscanf(ligne, "%d;%d;%d;%d", &id, &taille, &pid, &utilise) != 4
            || id <= 0 || taille < 1 || taille > TAILLE_BLOC_MAX
            || pid < -1 || utilise < 0 || utilise > taille
            || memoire_chercher_bloc(m, id) != NULL) {
            invalides++;
            continue;
        }
        if (memoire_ajouter_bloc_complet(m, id, taille, pid, utilise) < 0)
            invalides++;
    }
    fclose(fp);
    return invalides;
}

/* Remet en coherence processus et blocs apres un chargement
 * (fichiers modifies a la main, sauvegarde partielle...). */
static void verifier_coherence(Systeme *s)
{
    Noeud *n;
    int i, max;

    for (n = s->file.tete; n != NULL; n = n->suivant) {
        Processus *p = &n->proc;
        Bloc *b = (p->bloc_id >= 0) ? memoire_chercher_bloc(&s->memoire, p->bloc_id) : NULL;
        if (b != NULL && b->pid == p->pid && b->taille >= p->memoire) {
            p->etat = ETAT_PRET;
        } else {
            p->bloc_id = -1;
            p->etat = ETAT_BLOQUE;
        }
    }
    for (i = 0; i < s->memoire.nb; i++) {
        Bloc *b = &s->memoire.blocs[i];
        if (b->pid != -1) {
            Processus *p = file_chercher_pid(&s->file, b->pid);
            if (p == NULL || p->bloc_id != b->id) {
                b->pid = -1;
                b->utilise = 0;
            }
        }
    }
    for (n = s->termines.tete; n != NULL; n = n->suivant) {
        n->proc.etat = ETAT_TERMINE;
        n->proc.bloc_id = -1;
    }

    max = file_pid_max(&s->file);
    if (file_pid_max(&s->termines) > max)
        max = file_pid_max(&s->termines);
    if (s->prochain_pid <= max)
        s->prochain_pid = max + 1;
}

int fichier_charger(Systeme *s, int *lignes_invalides)
{
    Systeme tmp;
    int r_proc, r_mem, r_hist;

    *lignes_invalides = 0;
    systeme_init(&tmp);

    r_mem  = lire_memoire(FICHIER_MEMOIRE, &tmp.memoire, &tmp.strategie);
    r_proc = lire_file(FICHIER_PROCESSUS, &tmp.file, &tmp.prochain_pid);
    r_hist = lire_file(FICHIER_HISTORIQUE, &tmp.termines, &tmp.prochain_pid);

    if (r_mem < 0 && r_proc < 0) {
        systeme_liberer(&tmp);
        return 0;   /* aucune sauvegarde : on garde les donnees actuelles */
    }
    if (r_mem > 0)  *lignes_invalides += r_mem;
    if (r_proc > 0) *lignes_invalides += r_proc;
    if (r_hist > 0) *lignes_invalides += r_hist;

    verifier_coherence(&tmp);

    /* Le chargement a reussi : on remplace l'etat courant */
    systeme_liberer(s);
    *s = tmp;
    s->modifie = 0;
    journal("CHARGEMENT %d processus, %d termines, %d blocs (%d lignes ignorees)",
            s->file.taille, s->termines.taille, s->memoire.nb, *lignes_invalides);
    return 1;
}
