#include "texts.h"

namespace {
const char* const TABLE[(int)S::Count][(int)Lang::Count] = {
#define FF_X(id, en, es) {en, es},
    FF_STRINGS(FF_X)
#undef FF_X
};
Lang g_lang = Lang::EN; 
} 

void setLanguage(Lang l) { g_lang = l; }
Lang language() { return g_lang; }
const char* trLang(S id, Lang l) { return TABLE[(int)id][(int)l]; }
const char* tr(S id) { return TABLE[(int)id][(int)g_lang]; }
