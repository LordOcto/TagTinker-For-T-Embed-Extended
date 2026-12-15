#include "config_store.h"

#include <SD.h>
#include <stdlib.h>
#include <string.h>

#include "app_config.h"
#include "display.h"
#include "i18n.h"
#include "leds.h"
#include "nvs_store.h"
#include "profiles.h"
#include "sdcard.h"
#include "settings.h"

namespace {

bool g_syncing = false; /* pendant la synchro : les enregistrements ne reecrivent pas le fichier */
bool g_locked = false;  /* fichier d'une version plus recente : ne jamais l'ecraser */

const char* const kCrcKey = "cfgcrc"; /* CRC du fichier tel que nous l'avons ecrit ou lu */

/* Ecrit l'etat actuel dans le fichier et memorise son CRC. */
bool writeFile() {
    char* buf = (char*)malloc(kConfigSerializeBuffer);
    if(!buf) return false;
    const size_t len = configSerialize(settings(), i18nLanguage(), profiles(), TAGTINKER_VERSION, buf,
                                       kConfigSerializeBuffer);
    bool ok = false;
    if(len > 0) {
        File f = SD.open(CONFIG_PATH, FILE_WRITE); /* "w" : remplace le fichier existant */
        if(f) {
            ok = (f.write((const uint8_t*)buf, len) == len);
            f.close();
        }
    }
    if(ok) nvs().putUInt(kCrcKey, configCrc32((const uint8_t*)buf, len));
    free(buf);
    return ok;
}

/* Applique les valeurs lues du fichier a l'etat courant et a l'ecran / aux LED. */
void applyFromFile(const Settings& s, Lang lang, const ProfileList& list, bool replaceProfiles) {
    settings() = s;
    i18nSetLanguage(lang);
    settingsSave();
    if(replaceProfiles) {
        profiles() = list;
        profilesSave();
        labelRefresh();
    }
    displayApplyRotation();
    displayApplyBrightness();
    ledsUpdate(true);
}

ConfigSync runBootSync() {
    File f = SD.open(CONFIG_PATH, FILE_READ);
    if(!f) return writeFile() ? ConfigSync::Created : ConfigSync::Unreadable;

    const size_t size = f.size();
    if(size == 0) {
        f.close();
        return writeFile() ? ConfigSync::Created : ConfigSync::Unreadable;
    }
    if(size > kConfigMaxBytes) {
        f.close();
        return ConfigSync::Unreadable;
    }
    char* buf = (char*)malloc(size + 1);
    if(!buf) {
        f.close();
        return ConfigSync::Unreadable;
    }
    const size_t got = f.read((uint8_t*)buf, size);
    f.close();
    buf[got] = '\0';

    const uint32_t crc = configCrc32((const uint8_t*)buf, got);
    Settings s = settings();
    Lang lang = i18nLanguage();
    ProfileList list = profiles();
    const ConfigResult r = configParse(buf, got, &s, &lang, &list);
    free(buf);

    const SyncPlan plan = configPlanSync(r, crc, nvs().getUInt(kCrcKey, 0));
    if(plan.unreadable) return ConfigSync::Unreadable; /* pas notre fichier : on n'y touche pas */
    g_locked = plan.lockFile;

    if(plan.apply) applyFromFile(s, lang, list, r.profilesReplaced);
    if(plan.rewrite) return writeFile() ? ConfigSync::Upgraded : ConfigSync::Unreadable;
    if(plan.rememberCrc) nvs().putUInt(kCrcKey, crc);

    if(plan.lockFile) return ConfigSync::KeptNewer;
    return plan.apply ? ConfigSync::Applied : ConfigSync::Unchanged;
}

}  // namespace

ConfigSync configSyncAtBoot() {
    if(!sdInit()) return ConfigSync::NoSd;
    g_syncing = true;
    const ConfigSync result = runBootSync();
    g_syncing = false;
    return result;
}

void configMirror() {
    if(g_syncing || g_locked || !sdReady()) return;
    writeFile();
}
