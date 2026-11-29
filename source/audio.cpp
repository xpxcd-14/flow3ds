#include "audio.h"

#include <3ds.h>

#include <cstdio>
#include <cstring>
#include <vector>

#include "wav.h"

namespace {

const char* const FIRM_PATH = "sdmc:/3ds/dspfirm.cdc";
const char* const LOG_PATH = "sdmc:/3ds/flowfree3ds/audio_log.txt";

struct Sound {
    void* data = nullptr;
    u32 nsamples = 0;
    float rate = 44100.f;
    u16 format = NDSP_FORMAT_MONO_PCM16;
    ndspWaveBuf buf;
    bool loaded = false;
};

Sound g_snd[(int)Sfx::Count];
bool g_ready = false;
bool g_enabled = true;
AudioInfo g_info;

const char* const FILE_NAMES[(int)Sfx::Count] = {"select", "pop1", "pop2", "pop3", "pop4", "winrst", "backmnu"};

void configureChannel(int ch, const Sound& s) {
    ndspChnReset(ch);
    ndspChnSetInterp(ch, NDSP_INTERP_LINEAR);
    ndspChnSetRate(ch, s.rate);
    ndspChnSetFormat(ch, s.format);
    float mix[12] = {0};
    mix[0] = 1.0f;  // l
    mix[1] = 1.0f;  // r
    ndspChnSetMix(ch, mix);
}

bool fileExists(const char* path) {
    FILE* f = fopen(path, "rb");
    if (!f) return false;
    fclose(f);
    return true;
}

const char* loadSound(int i) {
    char path[64];
    snprintf(path, sizeof path, "romfs:/sounds/%s.wav", FILE_NAMES[i]);
    FILE* f = fopen(path, "rb");
    if (!f) return "cant open file in romfs";
    fseek(f, 0, SEEK_END);
    const long size = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (size <= 0) { fclose(f); return "empty file"; }
    std::vector<u8> file((size_t)size);
    const size_t got = fread(file.data(), 1, file.size(), f);
    fclose(f);
    if (got != file.size()) return "read error";

    WavInfo wi;
    if (!parseWav(file.data(), file.size(), wi) || wi.pcmBytes == 0) return "invalid wav";

    Sound& s = g_snd[i];
    s.data = linearAlloc(wi.pcmBytes);
    if (!s.data) return "linearAlloc no memory";
    memcpy(s.data, wi.pcm, wi.pcmBytes);
    DSP_FlushDataCache(s.data, wi.pcmBytes);

    const bool stereo = (wi.channels == 2);
    s.format = stereo ? NDSP_FORMAT_STEREO_PCM16 : NDSP_FORMAT_MONO_PCM16;
    s.nsamples = (u32)(wi.pcmBytes / (stereo ? 4 : 2));
    s.rate = (float)wi.rate;
    memset(&s.buf, 0, sizeof s.buf);
    s.buf.data_vaddr = s.data;
    s.buf.nsamples = s.nsamples;
    s.buf.looping = false;
    configureChannel(i, s);
    s.loaded = true;
    return nullptr;
}

void writeLog(const std::string& text) {
    FILE* f = fopen(LOG_PATH, "w");
    if (!f) return;
    fwrite(text.data(), 1, text.size(), f);
    fclose(f);
}

}  // namespace

bool audio::init() {
    g_info = AudioInfo();
    g_info.total = (int)Sfx::Count;
    std::string log = "Flow Free 3DS - audio\n";
    char line[200];

    const bool firm = fileExists(FIRM_PATH);
    snprintf(line, sizeof line, "dspfirm.cdc in sdmc:/3ds/: %s\n", firm ? "found" : "NOT FOUND");
    log += line;

    const Result rc = ndspInit();
    snprintf(line, sizeof line, "ndspInit: reuslt 0x%08X (%s)\n", (unsigned)rc, R_FAILED(rc) ? "ERROR" : "ok");
    log += line;
    if (R_FAILED(rc)) {
        g_info.status = firm ? AudioStatus::InitFailed : AudioStatus::NoFirmware;
        g_info.result = (unsigned)rc;
        writeLog(log);
        return false;
    }

    ndspSetOutputMode(NDSP_OUTPUT_STEREO);
    g_ready = true;
    for (int i = 0; i < (int)Sfx::Count; ++i) {
        const char* err = loadSound(i);
        snprintf(line, sizeof line, "%s.wav: %s\n", FILE_NAMES[i], err ? err : "loaded");
        log += line;
        if (!err) ++g_info.loaded;
    }
    g_info.status = AudioStatus::Ok;
    writeLog(log);
    return true;
}

void audio::shutdown() {
    if (!g_ready) return;
    for (int i = 0; i < (int)Sfx::Count; ++i) {
        ndspChnReset(i);
        if (g_snd[i].data) linearFree(g_snd[i].data);
        g_snd[i].data = nullptr;
        g_snd[i].loaded = false;
    }
    ndspExit();
    g_ready = false;
}

void audio::play(Sfx id) {
    if (!g_ready || !g_enabled) return;
    const int ch = (int)id;
    Sound& s = g_snd[ch];
    if (!s.loaded) return;
    if (s.buf.status == NDSP_WBUF_QUEUED || s.buf.status == NDSP_WBUF_PLAYING) configureChannel(ch, s);
    ndspChnWaveBufAdd(ch, &s.buf);
}

void audio::setEnabled(bool on) { g_enabled = on; }
bool audio::enabled() { return g_enabled; }
const AudioInfo& audio::info() { return g_info; }
