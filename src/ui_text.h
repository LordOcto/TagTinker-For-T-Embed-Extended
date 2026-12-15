#pragma once
#include <string.h>

/* Centralised UI strings. English is the first-boot default. */
enum UiLanguage : uint8_t { UI_EN = 0, UI_FR = 1 };
static UiLanguage g_language = UI_EN;

struct UiTranslation { const char* fr; const char* en; };
static const UiTranslation UI_TEXT[] = {
 {"Tourner: choisir  Clic: valider  Appui long: retour", "Turn: select  Click: confirm  Hold: back"},
 {"Clic: continuer", "Click: continue"},
 {"Tourner: choisir   Clic: valider", "Turn: select   Click: confirm"},
 {"Tourner: valeur  Clic: suivant  Appui long: precedent/annuler", "Turn: change  Click: next  Hold: previous/cancel"},
 {"Tourner: page 0-7  Clic: valider  Appui long: annuler", "Turn: page 0-7  Click: confirm  Hold: cancel"},
 {"Appuyez sur le bouton pour annuler", "Press button to cancel"},
 {"Clic: changer / lancer   Appui long: retour", "Click: change / launch   Hold: back"},
 {"Clic: changer   Appui long: retour", "Click: change   Hold: back"},
 {"Tourner: luminosite  Appui long: retour", "Turn: brightness  Hold: back"},
 {"Code-barres de l'etiquette", "Label barcode"}, {"VALIDER", "CONFIRM"},
 {"Envoi en cours", "Sending"}, {"Reveil de l'etiquette...", "Waking label..."},
 {"Envoi des parametres...", "Sending parameters..."}, {"Envoi de l'image...", "Sending image..."},
 {"Rafraichissement...", "Refreshing..."}, {"trames", "frames"},
 {"Type d'etiquette inconnu", "Unknown label type"},
 {"SmartTag Color 2.6 non porte", "SmartTag Color 2.6 is not supported"},
 {"Tag a segments: pas d'image", "Segment display: images not supported"},
 {"Ouverture du fichier impossible", "Unable to open file"},
 {"BMP invalide (1 ou 2 bits requis)", "Invalid BMP (1 or 2 bits required)"},
 {"Memoire insuffisante", "Not enough memory"}, {"Lecture du BMP echouee", "BMP read failed"},
 {"Encodage impossible (memoire)", "Encoding failed (memory)"},
 {"Image trop lourde pour ce protocole", "Image too large for this protocol"},
 {"Init IR (RMT) echouee", "IR initialization (RMT) failed"},
 {"Envoi annule", "Transmission cancelled"}, {"Echec de l'envoi IR", "IR transmission failed"},
 {"noir/blanc/rouge", "black/white/red"}, {"noir/blanc/jaune", "black/white/yellow"}, {"noir/blanc", "black/white"},
 {"Code-barres", "Barcode"}, {"Code-barres invalide.", "Invalid barcode."},
 {"Etiquette non reconnue", "Unrecognised label"}, {"Aucun profil pour ce type.", "No profile for this type."},
 {"Verifiez le code-barres.", "Check the barcode."}, {"Etiquette detectee", "Label detected"},
 {"Ecran a segments", "Segment display"}, {"Pret pour l'envoi d'image.", "Ready to send an image."},
 {"Page de l'etiquette", "Label page"}, {"Envoyer une image", "Send image"},
 {"Saisissez d'abord un", "Enter a label"}, {"code-barres d'etiquette.", "barcode first."},
 {"Etiquette non prise en charge:", "Unsupported label:"}, {"Carte SD", "SD card"},
 {"Carte SD introuvable.", "SD card not found."}, {"Utilisez une SD FAT32", "Use a FAT32 SD card"},
 {"(SanDisk 32 Go max conseille).", "(SanDisk 32 GB max recommended)."},
 {"Aucun BMP", "No BMP files"}, {"Copiez vos images BMP dans:", "Copy BMP images to:"},
 {"puis reessayez.", "then try again."}, {"Choisir une image BMP", "Select a BMP image"},
 {"Confirmer l'envoi", "Confirm transmission"}, {"Clic = ENVOYER", "Click = SEND"},
 {"Appui long = annuler", "Hold = cancel"}, {"Envoi", "Transmission"},
 {"Envoi termine", "Transmission complete"}, {"Image envoyee.", "Image sent."},
 {"L'ecran e-ink se rafraichit", "The e-paper display will refresh"},
 {"dans quelques secondes.", "in a few seconds."},
 {"Repetition donnees", "Data repeats"}, {"Compression", "Compression"},
 {"Sens encodeur", "Encoder direction"}, {"inverse", "reversed"}, {"normal", "normal"},
 {"Orientation ecran", "Screen rotation"}, {"Test LED IR (camera telephone)", "IR LED test (phone camera)"},
 {"Retour", "Back"}, {"Test LED IR", "IR LED test"},
 {"Filmez la LED IR avec un", "Point a camera at the IR LED"},
 {"telephone: elle doit apparaitre", "with your phone: it should appear"},
 {"allumee (lueur blanche/violette).", "lit (white/purple glow)."},
 {"Appuyez sur le bouton pour arreter", "Press the button to stop"},
 {"Test termine.", "Test complete."}, {"Si la LED reste eteinte sur", "If the LED remains invisible"},
 {"la camera, voir le README.", "on camera, see the README."},
 {"Reglages", "Settings"}, {"Reglages transmission", "Transmission settings"},
 {"Avance", "Advanced"}, {"Langue", "Language"}, {"English", "English"}, {"Francais", "French"},
 {"A propos", "About"}, {"TagTinker T-Embed (GPL-3.0)", "TagTinker T-Embed (GPL-3.0)"},
 {"Base: i12bp8/TagTinker", "Based on: i12bp8/TagTinker"},
 {"Protocole: recherches de furrtek", "Protocol: research by furrtek"},
 {"Usage: vos propres etiquettes", "Use: your own labels"},
 {"Avertissement", "Warning"}, {"Recherche / etiquettes que vous", "Research / labels that you"},
 {"possedez uniquement. Ne modifiez", "own only. Do not modify"},
 {"pas les etiquettes d'un magasin.", "store labels."},
 {"Piles retirees = tag inutilisable.", "Removing batteries makes the tag unusable."},
 {"Gestion des etiquettes", "Label management"}, {"Saisir le code-barres", "Enter barcode"},
 {"Envoyer une image BMP", "Send a BMP image"}, {"Creer un contenu", "Create content"},
 {"A propos", "About"}, {"Fonction pas encore disponible.", "Feature not available yet."},
 {"Luminosite ecran", "Screen brightness"}, {"Options LED", "LED options"}
};
static inline const char* uiText(const char* text) {
    if(!text || g_language == UI_FR) return text;
    for(size_t i = 0; i < sizeof(UI_TEXT) / sizeof(UI_TEXT[0]); ++i)
        if(strcmp(text, UI_TEXT[i].fr) == 0) return UI_TEXT[i].en;
    return text;
}
