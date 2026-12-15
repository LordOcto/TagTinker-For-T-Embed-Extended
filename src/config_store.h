/*
 * Fichier de configuration a la racine de la carte SD : /tagtinkerconfig.conf
 *
 *  - Cree au premier demarrage avec la carte SD (reglages, langue, profils).
 *  - Relu a CHAQUE demarrage : si le fichier a ete modifie (CRC different du dernier connu),
 *    ses valeurs sont appliquees.
 *  - Mis a jour automatiquement a chaque changement fait dans les menus (le fichier reflete
 *    toujours l'etat reel).
 *  - Si une nouvelle version du firmware ajoute des parametres, le fichier est reecrit avec les
 *    nouvelles cles, en conservant les valeurs de l'utilisateur.
 *  - Un fichier ecrit par une version PLUS RECENTE n'est jamais ecrase (ses valeurs connues sont
 *    appliquees, le reste est ignore).
 * Le format est decrit dans config_file.h.
 */
#pragma once

#include "config_file.h"

#define CONFIG_PATH "/tagtinkerconfig.conf"

enum class ConfigSync : uint8_t {
    NoSd,       /* pas de carte : rien a faire */
    Created,    /* fichier absent ou vide : cree */
    Unchanged,  /* fichier identique a la derniere synchronisation */
    Applied,    /* modifie depuis un PC : valeurs appliquees */
    Upgraded,   /* nouvelles cles ajoutees par cette version (valeurs conservees) */
    KeptNewer,  /* fichier d'une version plus recente : non modifie */
    Unreadable, /* fichier non reconnu ou trop gros : laisse tel quel */
};

/* A appeler une fois au demarrage, apres settingsLoad(), profilesLoad() et displayInit(). */
ConfigSync configSyncAtBoot();

/* Reecrit le fichier avec l'etat actuel (appele apres chaque enregistrement NVS). Sans effet
 * si la carte n'est pas prete ou si le fichier appartient a une version plus recente. */
void configMirror();
