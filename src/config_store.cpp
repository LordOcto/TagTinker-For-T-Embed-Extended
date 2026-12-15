#include "config_store.h"

#include <SD.h>
#include <stdlib.h>
#include <string.h>

#include "app_config.h"
#include "display.h"
#include "i18n.h"
#include "leds.h"
#include "profiles.h"
#include "sdcard.h"
#include "settings.h"

ConfigIo configExport() {
    if(!sdInit()) return ConfigIo::NoSd;

    char* buf = (char*)malloc(kConfigSerializeBuffer);
    if(!buf) return ConfigIo::NoMemory;

    const size_t len = configSerialize(settings(), i18nLanguage(), profiles(), TAGTINKER_VERSION, buf,
                                       kConfigSerializeBuffer);
    ConfigIo status = ConfigIo::WriteFailed;
    if(len > 0) {
        File f = SD.open(CONFIG_PATH, FILE_WRITE); /* "w" : remplace le fichier existant */
        if(f) {
            const size_t written = f.write((const uint8_t*)buf, len);
            f.close();
            if(written == len) status = ConfigIo::Ok;
        }
    }
    free(buf);
    return status;
}

ConfigIo configImport(ConfigResult* result) {
    if(!sdInit()) return ConfigIo::NoSd;

    File f = SD.open(CONFIG_PATH, FILE_READ);
    if(!f) return ConfigIo::NotFound;
    const size_t size = f.size();
    if(size == 0 || size > kConfigMaxBytes) {
        f.close();
        return size == 0 ? ConfigIo::NotConfig : ConfigIo::TooBig;
    }

    char* buf = (char*)malloc(size + 1);
    if(!buf) {
        f.close();
        return ConfigIo::NoMemory;
    }
    const size_t got = f.read((uint8_t*)buf, size);
    f.close();
    buf[got] = '\0';

    /* On travaille sur des copies : rien n'est modifie si le fichier n'est pas reconnu. */
    Settings s = settings();
    Lang lang = i18nLanguage();
    ProfileList list = profiles();
    const ConfigResult r = configParse(buf, got, &s, &lang, &list);
    free(buf);
    if(result) *result = r;
    if(!r.recognized) return ConfigIo::NotConfig;

    settings() = s;
    i18nSetLanguage(lang);
    settingsSave();
    if(r.profilesReplaced) {
        profiles() = list;
        profilesSave();
        labelRefresh();
    }

    /* Applique tout de suite ce qui est visible. */
    displayApplyRotation();
    displayApplyBrightness();
    ledsUpdate(true);
    return ConfigIo::Ok;
}
