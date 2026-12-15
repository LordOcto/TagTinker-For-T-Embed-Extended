/*
 * Format du fichier de configuration tagtinkerconfig.conf (logique pure, testable sur PC).
 *
 * Texte lisible, une ligne "cle=valeur", commentaires avec '#'. Les cles sont des noms stables
 * (pas des numeros d'index) : le fichier reste valable d'une version a l'autre, meme si l'ordre
 * des couleurs ou des effets change. Les cles inconnues et les valeurs invalides sont ignorees
 * (et comptees) ; une cle absente laisse le reglage actuel inchange.
 */
#pragma once

#include <stddef.h>
#include <stdint.h>

#include "i18n.h"
#include "profile_list.h"
#include "settings.h"

constexpr int kConfigFormatVersion = 1;
constexpr size_t kConfigMaxBytes = 4096;       /* taille maximale acceptee a l'import */
constexpr size_t kConfigSerializeBuffer = 2048; /* tampon suffisant pour l'export */

struct ConfigResult {
    bool recognized = false;       /* au moins une cle connue : c'est bien un fichier TagTinker */
    uint16_t applied = 0;          /* reglages appliques */
    uint16_t ignored = 0;          /* lignes inconnues, mal formees ou valeurs invalides */
    uint8_t profiles = 0;          /* profils valides lus */
    bool profilesReplaced = false; /* la liste de profils a ete remplacee */
};

/*
 * Ecrit la configuration dans out (terminee par NUL). Retourne la longueur ecrite,
 * ou 0 si cap est trop petit.
 */
size_t configSerialize(const Settings& settings, Lang language, const ProfileList& profiles,
                       const char* firmwareVersion, char* out, size_t cap);

/*
 * Analyse text (len octets, pas besoin de NUL) et applique ce qui est valide sur
 * settings / language / profiles, qui doivent contenir les valeurs ACTUELLES.
 * La liste de profils n'est remplacee que si le fichier contient au moins un profil valide.
 */
ConfigResult configParse(const char* text, size_t len, Settings* settings, Lang* language,
                         ProfileList* profiles);
