/*
 * Export / import de la configuration vers la carte SD : /tagtinker/tagtinkerconfig.conf
 * Le format est dans config_file.h. Ici : acces SD et application des valeurs importees.
 */
#pragma once

#include "config_file.h"

#define CONFIG_PATH "/tagtinker/tagtinkerconfig.conf"

enum class ConfigIo : uint8_t { Ok, NoSd, NotFound, TooBig, NotConfig, WriteFailed, NoMemory };

/* Ecrit reglages + langue + profils (remplace le fichier existant). */
ConfigIo configExport();

/*
 * Lit le fichier, applique ce qui est valide, enregistre en NVS et met a jour l'ecran et les LED.
 * result (optionnel) recoit les compteurs.
 */
ConfigIo configImport(ConfigResult* result);
