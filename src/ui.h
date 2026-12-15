/*
 * Widgets d'interface reutilisables : liste a defilement, message, reglage par barre.
 * Tous les textes passes en parametre sont deja traduits (tr()).
 */
#pragma once

#include <stddef.h>
#include <stdint.h>

/* Ecrit dans out le libelle de la ligne idx. */
typedef void (*LabelFn)(int idx, char* out, size_t n);

/* Rappel appele a chaque changement de ligne selectionnee, y compris la ligne de depart. */
typedef void (*SelectFn)(int idx);

/*
 * Liste a defilement. Retourne l'index choisi, ou -1 sur appui long. footer NULL = pied par defaut.
 * onSelect (optionnel) permet un apercu en direct pendant que l'on se deplace dans la liste.
 */
int runList(const char* title, LabelFn label, int count, int start, const char* footer = nullptr,
            SelectFn onSelect = nullptr);

/* Message de 1 a 4 lignes (la premiere en couleur). Attend un clic. */
void showMessage(const char* title, uint16_t color, const char* l1, const char* l2 = nullptr,
                 const char* l3 = nullptr, const char* l4 = nullptr);

/* Ecran de reglage d'une valeur avec barre de progression. */
struct AdjustSpec {
    const char* title;
    const char* label;
    const char* footer;
    uint8_t* value;
    uint8_t min, max, step;
    const char* suffix; /* unite affichee apres la valeur, ex. "%" ; NULL = aucune */
    uint16_t barColor;
    void (*onChange)(); /* appele a chaque modification (apercu en direct), peut etre NULL */
};

/* Retourne a l'appui long ; les reglages sont enregistres (settingsSave) a la sortie. */
void runAdjust(const AdjustSpec& spec);
