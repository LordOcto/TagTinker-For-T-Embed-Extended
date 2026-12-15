/* Acces partage a la memoire non volatile (espace de noms "tagtinker"). */
#pragma once

#include <Preferences.h>

/* Ouvre l'espace de noms au premier appel. */
Preferences& nvs();
