/* Application screens. Each function is a loop that returns when the user leaves. */
#pragma once

void screenWarning();
void screenAbout();
void screenCreateContent();
void screenTagManagement();
void screenSend();
void screenSettings();

/* Developer tools (Settings > Advanced, visible in Dev Mode only) */
void screenPngPreview();
void screenFontTest();

/* Main menu: one iteration (called repeatedly by loop()). */
void runMainMenu();
