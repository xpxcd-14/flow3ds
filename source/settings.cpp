#include "settings.h"

#include <cstdio>
#include <cstring>

void Settings::load(const char* path) {
    FILE* f = fopen(path, "r");
    if (!f) return;
    char key[32];
    int v;
    while (fscanf(f, "%31s %d", key, &v) == 2) {
        if (strcmp(key, "sound") == 0) sound = (v != 0);
        else if (strcmp(key, "language") == 0 && v >= 0 && v < LANGUAGE_COUNT) language = v;
        else if (strcmp(key, "palette") == 0 && v >= 0 && v < PALETTE_COUNT) palette = v;
        else if (strcmp(key, "bg") == 0) bg = (v != 0);
        else if (strcmp(key, "labels") == 0) labels = (v != 0);
    }
    fclose(f);
}

bool Settings::save(const char* path) const {
    FILE* f = fopen(path, "w");
    if (!f) return false;
    fprintf(f, "sound %d\nlanguage %d\npalette %d\nbg %d\nlabels %d\n", sound ? 1 : 0, language, palette, bg ? 1 : 0, labels ? 1 : 0);
    fclose(f);
    return true;
}
