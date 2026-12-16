/* Application constants. */
#pragma once

/* The version is defined once, in platformio.ini (custom_version),
 * then injected by version_define.py. "dev" = build outside PlatformIO. */
#ifndef TAGTINKER_VERSION
#define TAGTINKER_VERSION "dev"
#endif

/* Main menu title (not translated, reduced font to fit in 320 px). */
#define TAGTINKER_MAIN_TITLE "TagTinker - T-Embed CC1101 V " TAGTINKER_VERSION
