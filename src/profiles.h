/*
 * Profils d'etiquettes : liste en memoire + persistance NVS + etiquette courante decodee.
 */
#pragma once

#include "i18n.h"
#include "profile_list.h"
#include "tagtinker_proto.h"

/* Liste unique des profils (chargee par profilesLoad()). */
ProfileList& profiles();

/* Charge depuis la NVS (avec migration de l'ancien code-barres unique "bc"). */
void profilesLoad();

/* Ecrit la liste, le profil actif et la cle historique "bc" dans la NVS. */
void profilesSave();

/* Etiquette decodee a partir du profil actif. */
struct CurrentLabel {
    bool valid = false;               /* un profil existe et son code-barres est decodable */
    TagTinkerTagProfile profile = {}; /* modele, taille, couleurs */
    uint8_t plid[4] = {0, 0, 0, 0};
};

const CurrentLabel& currentLabel();

/* A rappeler apres tout changement de profil actif. */
void labelRefresh();

/* true si on sait envoyer une image a ce modele ; sinon why = texte d'explication. */
bool labelSendable(const TagTinkerTagProfile& profile, StrId* why);

/* Texte "noir/blanc/..." correspondant a la couleur de l'etiquette. */
StrId labelColorText(TagTinkerTagColor color);
