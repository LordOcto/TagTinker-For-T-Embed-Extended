/* Constantes de l'application. */
#pragma once

/* La version est definie une seule fois, dans platformio.ini (custom_version),
 * puis injectee par version_define.py. "dev" = compilation hors PlatformIO. */
#ifndef TAGTINKER_VERSION
#define TAGTINKER_VERSION "dev"
#endif

/* Titre du menu principal (non traduit, police reduite pour tenir sur 320 px). */
#define TAGTINKER_MAIN_TITLE "TagTinker - T-Embed CC1101 V " TAGTINKER_VERSION
