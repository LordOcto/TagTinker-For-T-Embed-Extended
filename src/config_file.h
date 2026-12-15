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
constexpr size_t kConfigMaxBytes = 4096;       /* taille maximale acceptee a la lecture */
constexpr size_t kConfigSerializeBuffer = 2048; /* tampon suffisant pour l'ecriture */

struct ConfigResult {
    bool recognized = false;       /* au moins une cle connue : c'est bien un fichier TagTinker */
    int formatVersion = 0;         /* valeur de config_version dans le fichier (0 si absente) */
    uint16_t applied = 0;          /* reglages appliques */
    uint16_t missing = 0;          /* cles de reglage connues ABSENTES du fichier (fichier d'une version plus ancienne) */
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

/*
 * Decision de synchronisation au demarrage (pure, testable) a partir de l'analyse du fichier
 * present sur la SD, de son CRC et du dernier CRC connu (ecrit ou lu par nous).
 */
struct SyncPlan {
    bool unreadable = false;  /* pas un fichier TagTinker : ne rien faire, ne pas toucher au fichier */
    bool lockFile = false;    /* ecrit par une version plus recente : ne jamais l'ecraser */
    bool apply = false;       /* modifie depuis la derniere synchro : appliquer ses valeurs */
    bool rewrite = false;     /* des cles connues manquent : reecrire un fichier complet */
    bool rememberCrc = false; /* memoriser le CRC lu (pas de reecriture qui le ferait) */
};

SyncPlan configPlanSync(const ConfigResult& result, uint32_t fileCrc, uint32_t storedCrc);

/* CRC-32 (IEEE 802.3) : detecte qu'un fichier a ete modifie depuis la derniere synchronisation. */
uint32_t configCrc32(const uint8_t* data, size_t len);
