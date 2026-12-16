/*
 * Format of the tagtinkerconfig.conf configuration file (pure logic, testable on PC).
 *
 * Readable text, one "key=value" line per setting, comments start with '#'. Keys are stable
 * names (not index numbers): the file stays valid from one version to the next, even if the
 * order of colors or effects changes. Unknown keys and invalid values are ignored (and
 * counted); a missing key leaves the current setting unchanged.
 */
#pragma once

#include <stddef.h>
#include <stdint.h>

#include "i18n.h"
#include "profile_list.h"
#include "settings.h"

constexpr int kConfigFormatVersion = 1;
constexpr size_t kConfigMaxBytes = 4096;       /* maximum size accepted when reading */
constexpr size_t kConfigSerializeBuffer = 2048; /* buffer large enough for writing */

struct ConfigResult {
    bool recognized = false;       /* at least one known key: this really is a TagTinker file */
    int formatVersion = 0;         /* value of config_version in the file (0 if absent) */
    uint16_t applied = 0;          /* settings applied */
    uint16_t missing = 0;          /* known setting keys MISSING from the file (file written by an older version) */
    uint16_t ignored = 0;          /* unknown or malformed lines, or invalid values */
    uint8_t profiles = 0;          /* valid profiles read */
    bool profilesReplaced = false; /* the profile list was replaced */
};

/*
 * Writes the configuration into out (NUL-terminated). Returns the written length,
 * or 0 if cap is too small.
 */
size_t configSerialize(const Settings& settings, Lang language, const ProfileList& profiles,
                       const char* firmwareVersion, char* out, size_t cap);

/*
 * Parses text (len bytes, no NUL needed) and applies what is valid to
 * settings / language / profiles, which must hold the CURRENT values.
 * The profile list is replaced only if the file holds at least one valid profile.
 */
ConfigResult configParse(const char* text, size_t len, Settings* settings, Lang* language,
                         ProfileList* profiles);

/*
 * Startup synchronisation decision (pure, testable) from the analysis of the file found on
 * the SD card, its CRC and the last known CRC (written or read by us).
 */
struct SyncPlan {
    bool unreadable = false;  /* not a TagTinker file: do nothing, do not touch the file */
    bool lockFile = false;    /* written by a newer version: never overwrite it */
    bool apply = false;       /* modified since the last sync: apply its values */
    bool rewrite = false;     /* known keys are missing: rewrite a complete file */
    bool rememberCrc = false; /* remember the CRC that was read (no rewrite, which would change it) */
};

SyncPlan configPlanSync(const ConfigResult& result, uint32_t fileCrc, uint32_t storedCrc);

/* CRC-32 (IEEE 802.3): detects that a file was modified since the last synchronisation. */
uint32_t configCrc32(const uint8_t* data, size_t len);
