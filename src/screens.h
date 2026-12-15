/* Ecrans de l'application. Chaque fonction est une boucle qui rend la main quand l'utilisateur quitte. */
#pragma once

void screenWarning();
void screenAbout();
void screenCreateContent();
void screenLabelManagement();
void screenSend();
void screenSettings();

/* Menu principal : une iteration (appelee en boucle par loop()). */
void runMainMenu();
