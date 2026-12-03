#pragma once

#define FF_STRINGS(X)                                                                                  \
    X(NoPacks, "No level packs found", "No se encontraron paquetes de niveles")                        \
    X(NoPacksHint, "(romfs/packs folder)", "(carpeta romfs/packs)")                                    \
    X(MenuUpDown, "Up/Down: select", "Arriba/Abajo: elegir")                                           \
    X(MenuOpen, "A: open", "A: abrir")                                                                 \
    X(MenuSettings, "SELECT: settings", "SELECT: opciones")                                            \
    X(MenuFreePlay, "free play", "juego libre")                                                        \
    X(MenuDaily, "daily puzzles", "puzzles diarios")                                                   \
    X(MenuTimeTrial, "time trial", "contrarreloj")                                                     \
    X(TitleLevels, "levels", "niveles")                                                                \
    X(TtSeconds, "%d seconds", "%d segundos")                                                          \
    X(TtMinute, "1 minute", "1 minuto")                                                                \
    X(TtMinutes, "%d minutes", "%d minutos")                                                           \
    X(TtSolved, "solved: %d", "resueltos: %d")                                                         \
    X(TtTimesUp, "Time's up!", "¡Se acabó el tiempo!")                                                 \
    X(TtResult, "%d solved", "%d resueltos")                                                           \
    X(TtRecord, "New record!", "¡Nuevo récord!")                                                       \
    X(DailyPlay, "daily puzzle", "puzzle diario")                                                      \
    X(DailyEarned, "+1 hint!", "¡+1 pista!")                                                           \
    X(DailyStreak, "Current streak: %d days", "Racha actual: %d días")                                 \
    X(DailyStreak1, "Current streak: %d day", "Racha actual: %d día")                                  \
    X(DailyBest, "Longest streak: %d days", "Racha más larga: %d días")                                \
    X(DailyBest1, "Longest streak: %d day", "Racha más larga: %d día")                                 \
    X(DailyDays, "Days played: %d", "Días jugados: %d")                                                \
    X(MenuWeekly, "weekly puzzles", "puzzles semanales")                                               \
    X(WeeklyPlay, "weekly puzzle", "puzzle semanal")                                                   \
    X(WeeklyEarned, "+5 hints!", "¡+5 pistas!")                                                        \
    X(WeeklyStreak, "Current streak: %d weeks", "Racha actual: %d semanas")                            \
    X(WeeklyStreak1, "Current streak: %d week", "Racha actual: %d semana")                             \
    X(WeeklyBest, "Longest streak: %d weeks", "Racha más larga: %d semanas")                           \
    X(WeeklyBest1, "Longest streak: %d week", "Racha más larga: %d semana")                            \
    X(WeeklyWeeks, "Weeks played: %d", "Semanas jugadas: %d")                                          \
    X(WeeklyDaysLeft, "days remaining:", "días restantes:")                                            \
    X(WeeklyDayLeft, "day remaining:", "día restante:")                                                \
    X(LvPage, "page %d/%d  -  %dx%d", "página %d/%d  -  %dx%d")                                        \
    X(LvTotals, "completed %d/%d    stars %d/%d", "completados %d/%d    estrellas %d/%d")             \
    X(LvName, "level %d", "nivel %d")                                                                  \
    X(LvInfo, "%dx%d  -  %d flows", "%dx%d  -  %d flujos")                                             \
    X(LvBest, "best: %d moves", "mejor: %d movimientos")                                               \
    X(LvHint, "D-Pad/Circle Pad: move   L/R: page   A: play   B: back", "Cruceta/Boton deslizante: mover   L/R: página   A: jugar   B: atrás") \
    X(PlayLevel, "level %d", "nivel %d")                                                               \
    X(HudFlows, "flows: %d/%d", "flujos: %d/%d")                                                       \
    X(HudMoves, "moves: %d", "movs: %d")                                                        \
    X(HudBest, "best: %s", "mejor: %s")                                                                \
    X(HudPipe, "pipe: %d%%", "tubería: %d%%")                                                          \
    X(HintCount, "%d x", "%d x")                                                                       \
    X(WinTitle, "Level complete!", "¡Nivel completado!")                                               \
    X(SetTitle, "settings", "opciones")                                                                \
    X(SetSound, "Sound", "Sonido")                                                                     \
    X(SetLanguage, "Language", "Idioma")                                                               \
    X(SetColors, "Theme", "Tema")                                                                      \
    X(SetLabels, "Color labels", "Etiquetas de color")                                                 \
    X(SetBackground, "Anim. BG", "Fondo anim.")                                                                  \
    X(SetOn, "On", "Sí")                                                                               \
    X(SetOff, "Off", "No")                                                                             \
    X(SetUnavailable, "Unavailable", "No disponible")                                                  \
    X(SetPalette0, "Classic", "Clásica")                                                               \
    X(SetPalette1, "Color-blind", "Daltonismo")                                                        \
    X(SetPalette2, "Dark Matter", "Materia oscura")                                                    \
    X(SetPalette3, "Honeycomb", "Panal")                                                               \
    X(SetPalette4, "Pretty Pink", "Rosa bonito")                                                       \
    X(SetPalette5, "Holiday Gift", "Regalo festivo")                                                       \
    X(SetPalette6, "Blue tones", "Tonos azules")                                                       \
    X(SetPalette7, "Red tones", "Tonos rojos")                                                         \
    X(SetPalette8, "Green tones", "Tonos verdes")                                                      \
    X(SetPalette9, "Pastel", "Pastel")                                                        \
    X(SetHint, "Up/Down: select   A: change   B: back", "Arriba/Abajo: elegir   A: cambiar   B: volver") \
    X(SndNoFirm, "dspfirm.cdc not found in SD:/3ds/", "falta dspfirm.cdc en SD:/3ds/")                 \
    X(SndFail, "DSP error 0x%08X", "error del DSP 0x%08X")                                             \
    X(SndPartial, "only %d of %d sounds loaded", "solo se cargaron %d de %d sonidos")

enum class Lang { EN = 0, ES = 1, Count };

enum class S {
#define FF_X(id, en, es) id,
    FF_STRINGS(FF_X)
#undef FF_X
    Count
};

void setLanguage(Lang l);
Lang language();
const char* tr(S id);
const char* trLang(S id, Lang l); 
