/*
 * saisie.c - Saisies securisees au clavier et affichage console
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <stdarg.h>
#include "saisie.h"

#ifdef _WIN32
#include <windows.h>
#endif

#define TAILLE_TAMPON 256

void console_init(void)
{
#ifdef _WIN32
    /* Active les sequences ANSI (couleurs) dans la console Windows */
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    if (h != INVALID_HANDLE_VALUE && GetConsoleMode(h, &mode))
        SetConsoleMode(h, mode | 0x0004 /* ENABLE_VIRTUAL_TERMINAL_PROCESSING */);
#endif
}

void effacer_ecran(void)
{
#ifdef _WIN32
    system("cls");
#else
    printf("\033[2J\033[H");
#endif
}

/* Lit une ligne complete. Si la ligne est trop longue, le reste est purge.
 * En fin de fichier (Ctrl+Z / entree fermee), le programme s'arrete proprement. */
static void lire_ligne(char *buf, int taille)
{
    size_t len;
    if (fgets(buf, taille, stdin) == NULL) {
        printf("\n\nFin de l'entree standard : arret du programme.\n");
        exit(EXIT_SUCCESS);
    }
    len = strlen(buf);
    if (len > 0 && buf[len - 1] == '\n') {
        buf[len - 1] = '\0';
    } else {
        int c;
        while ((c = getchar()) != '\n' && c != EOF)
            ;
    }
}

/* Supprime les espaces au debut et a la fin */
static void nettoyer(char *s)
{
    char *debut = s;
    size_t len;
    while (isspace((unsigned char)*debut))
        debut++;
    if (debut != s)
        memmove(s, debut, strlen(debut) + 1);
    len = strlen(s);
    while (len > 0 && isspace((unsigned char)s[len - 1]))
        s[--len] = '\0';
}

void pause_ecran(void)
{
    char buf[TAILLE_TAMPON];
    printf("\n  Appuyez sur Entree pour continuer...");
    fflush(stdout);
    lire_ligne(buf, sizeof buf);
}

static int lire_entier_interne(const char *invite, int min, int max,
                               int avec_defaut, int defaut)
{
    char buf[TAILLE_TAMPON];
    char *fin;
    long v;

    for (;;) {
        if (avec_defaut)
            printf("  %s [%d-%d] (Entree = %d) : ", invite, min, max, defaut);
        else
            printf("  %s [%d-%d] : ", invite, min, max);
        fflush(stdout);

        lire_ligne(buf, sizeof buf);
        nettoyer(buf);

        if (buf[0] == '\0') {
            if (avec_defaut)
                return defaut;
            msg_erreur("Saisie vide, veuillez entrer un nombre.");
            continue;
        }

        errno = 0;
        v = strtol(buf, &fin, 10);
        if (fin == buf || *fin != '\0' || errno == ERANGE) {
            msg_erreur("\"%s\" n'est pas un entier valide.", buf);
            continue;
        }
        if (v < min || v > max) {
            msg_erreur("Valeur hors limites : elle doit etre entre %d et %d.", min, max);
            continue;
        }
        return (int)v;
    }
}

int lire_entier(const char *invite, int min, int max)
{
    return lire_entier_interne(invite, min, max, 0, 0);
}

int lire_entier_defaut(const char *invite, int min, int max, int defaut)
{
    return lire_entier_interne(invite, min, max, 1, defaut);
}

static void lire_chaine_interne(const char *invite, char *dest, int taille,
                                const char *defaut)
{
    char buf[TAILLE_TAMPON];
    char *p;

    for (;;) {
        if (defaut)
            printf("  %s (Entree = %s) : ", invite, defaut);
        else
            printf("  %s : ", invite);
        fflush(stdout);

        lire_ligne(buf, sizeof buf);
        nettoyer(buf);

        if (buf[0] == '\0') {
            if (defaut) {
                strncpy(dest, defaut, taille - 1);
                dest[taille - 1] = '\0';
                return;
            }
            msg_erreur("Le texte ne peut pas etre vide.");
            continue;
        }
        if ((int)strlen(buf) >= taille) {
            msg_erreur("Texte trop long (maximum %d caracteres).", taille - 1);
            continue;
        }
        /* ';' est le separateur des fichiers de sauvegarde : on le remplace */
        for (p = buf; *p; p++)
            if (*p == ';')
                *p = '_';
        strcpy(dest, buf);
        return;
    }
}

void lire_chaine(const char *invite, char *dest, int taille)
{
    lire_chaine_interne(invite, dest, taille, NULL);
}

void lire_chaine_defaut(const char *invite, char *dest, int taille, const char *defaut)
{
    lire_chaine_interne(invite, dest, taille, defaut);
}

int confirmer(const char *question)
{
    char buf[TAILLE_TAMPON];
    for (;;) {
        printf("  %s (o/n) : ", question);
        fflush(stdout);
        lire_ligne(buf, sizeof buf);
        nettoyer(buf);
        if (strcmp(buf, "o") == 0 || strcmp(buf, "O") == 0 ||
            strcmp(buf, "oui") == 0 || strcmp(buf, "OUI") == 0)
            return 1;
        if (strcmp(buf, "n") == 0 || strcmp(buf, "N") == 0 ||
            strcmp(buf, "non") == 0 || strcmp(buf, "NON") == 0)
            return 0;
        msg_erreur("Repondez par 'o' (oui) ou 'n' (non).");
    }
}

static void message(const char *couleur, const char *prefixe, const char *fmt, va_list ap)
{
    printf("%s  %s", couleur, prefixe);
    vprintf(fmt, ap);
    printf("%s\n", C_RESET);
}

void msg_erreur(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    message(C_ROUGE, "[ERREUR] ", fmt, ap);
    va_end(ap);
}

void msg_succes(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    message(C_VERT, "[OK] ", fmt, ap);
    va_end(ap);
}

void msg_info(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    message(C_CYAN, "[INFO] ", fmt, ap);
    va_end(ap);
}

void msg_attention(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    message(C_JAUNE, "[ATTENTION] ", fmt, ap);
    va_end(ap);
}

void titre(const char *texte)
{
    printf("\n%s%s  === %s ===%s\n\n", C_GRAS, C_CYAN, texte, C_RESET);
}
