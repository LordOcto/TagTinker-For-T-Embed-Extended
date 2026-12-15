/*
 * Moteur d'envoi : prepare l'image (BMP -> plans -> charge utile) puis l'emet en IR.
 * Aucun affichage ici : la progression est rapportee par un rappel.
 */
#pragma once

#include <stddef.h>
#include <stdint.h>

#include "i18n.h"
#include "tagtinker_proto.h"

struct PreparedImage {
    TagTinkerImagePayload payload = {};
    uint16_t width = 0;
    uint16_t height = 0;
};

/* Libelle d'etape + avancement (trames envoyees / total). */
typedef void (*TxProgressFn)(StrId stage, size_t current, size_t total);

/*
 * Lit le BMP du dossier de depot et l'encode pour l'etiquette courante.
 * Retourne STR_NONE si tout va bien, sinon l'identifiant du message d'erreur.
 */
StrId txPrepare(const char* fileName, PreparedImage* out);
void txRelease(PreparedImage* image);

/* Emet l'image (reveil, parametres, donnees, rafraichissement). Retourne STR_NONE ou un message d'erreur. */
StrId txTransmit(const PreparedImage& image, uint8_t page, TxProgressFn progress);

/* Rappel d'arret pour ir_transmit : vrai si le bouton central est enfonce. */
bool txStopRequested();

/*
 * Rappel appele avant chaque rafale IR (entre deux rafales, jamais pendant). Sert a l'animation
 * LED. Doit etre tres rapide. NULL pour le retirer.
 */
void txSetTickHook(void (*hook)());

/* Remet a zero l'indicateur d'annulation (avant une emission hors txTransmit, ex. test LED IR). */
void txResetCancel();
