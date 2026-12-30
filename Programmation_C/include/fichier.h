/*
 * fichier.h - Persistance des donnees (fichiers texte) et journal
 */
#ifndef FICHIER_H
#define FICHIER_H

#include "systeme.h"

#define FICHIER_PROCESSUS  "processus.txt"
#define FICHIER_HISTORIQUE "historique.txt"
#define FICHIER_MEMOIRE    "memoire.txt"
#define FICHIER_JOURNAL    "journal.log"

/* Sauvegarde file, historique et memoire. Renvoie 1 si tout est ecrit. */
int fichier_sauvegarder(Systeme *s);

/* Recharge les donnees. Renvoie 1 si charge, 0 si aucune sauvegarde.
 * *lignes_invalides recoit le nombre de lignes ignorees car corrompues. */
int fichier_charger(Systeme *s, int *lignes_invalides);

/* Ajoute une ligne horodatee dans le journal des operations */
void journal(const char *fmt, ...);

#endif
