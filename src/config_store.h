/*
 * Configuration file at the root of the SD card: /tagtinkerconfig.conf
 *
 *  - Created at the first boot with the SD card (settings, language, profiles).
 *  - Read again at EVERY boot: if the file was modified (CRC different from the last known
 *    one), its values are applied.
 *  - Updated automatically after every change made in the menus (the file always reflects
 *    the real state).
 *  - If a new firmware version adds parameters, the file is rewritten with the new keys,
 *    keeping the user's values.
 *  - A file written by a NEWER version is never overwritten (its known values are applied,
 *    the rest is ignored).
 * The format is described in config_file.h.
 */
#pragma once

#include "config_file.h"

#define CONFIG_PATH "/tagtinkerconfig.conf"

enum class ConfigSync : uint8_t {
    NoSd,       /* no card: nothing to do */
    Created,    /* file missing or empty: created */
    Unchanged,  /* file identical to the last synchronisation */
    Applied,    /* modified from a PC: values applied */
    Upgraded,   /* new keys added by this version (values kept) */
    KeptNewer,  /* file from a newer version: not modified */
    Unreadable, /* unrecognised or too large file: left as is */
};

/* Call once at startup, after settingsLoad(), profilesLoad() and displayInit(). */
ConfigSync configSyncAtBoot();

/* Rewrites the file with the current state (called after every NVS save). No effect
 * if the card is not ready or if the file belongs to a newer version. */
void configMirror();
