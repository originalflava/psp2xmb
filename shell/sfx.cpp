/* PS3 XMB sound effects (WAVs in ur0:data/psp2xmb/sounds/, shipped in the
 * release from shell/sounds/).
 *
 * Never blocks a frame: sfx_play() only stores a request and signals a
 * semaphore. One audio thread (started after "theme done", rule 6) owns all
 * file I/O and sceAudioOut. Short sounds (<= 16 KB PCM) are loaded once into
 * the paf heap (~30 KB, nothing in the surface pool); longer ones stream from
 * the file one 256-frame grain at a time (1 KB buffer). The audio port is
 * opened per sound and released when it ends, so SceShell / apps keep every
 * port while the XMB is quiet. A new request cuts the playing sound off
 * (newest wins, as cursor sounds should). Format: 48 kHz 16-bit PCM, mono
 * or stereo. */
#include <psp2/audioout.h>
#include <psp2/io/fcntl.h>
#include <psp2/kernel/clib.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/kernel/processmgr.h>
#include <stdint.h>
#include <stddef.h>

extern "C" void xs_log(const char *fmt, ...);
extern "C" void *sce_paf_malloc(size_t size);

#define SFX_DIR "ur0:data/psp2xmb/sounds/"
#define GRAIN 256
#define RESIDENT_MAX (16 * 1024)

enum { SFX_CURSOR, SFX_DECIDE, SFX_CANCEL, SFX_OPTION, SFX_CATEGORY, SFX_OK, SFX_NG, SFX_N };
/* cursor, option and category are the PS3's decide sound (user: same file):
 * loaded once, aliased. No error sound (user removed it). */
static const char *const k_file[SFX_N] = {NULL, "snd_decide.wav", "snd_cancel.wav", NULL, NULL, "snd_system_ok.wav", NULL};
static int alias(int id) { return id == SFX_CURSOR || id == SFX_OPTION || id == SFX_CATEGORY ? SFX_DECIDE : id; }

struct Snd {
    int16_t *pcm; /* resident PCM, or NULL: stream from the file */
    uint32_t bytes, data_off;
    uint8_t ch, ok;
};
static Snd s_snd[SFX_N];
static volatile int s_req = -1, s_on = 1;
static SceUID s_sema = -1;

extern "C" void sfx_enable(int on) { s_on = on; }
static volatile int s_vol = SCE_AUDIO_VOLUME_0DB; /* XMB Settings "Sound volume" */
extern "C" void sfx_volume(int level) { /* 0 low, 1 mid, 2 high */
    static const int k[3] = {SCE_AUDIO_VOLUME_0DB * 30 / 100, SCE_AUDIO_VOLUME_0DB * 60 / 100, SCE_AUDIO_VOLUME_0DB};
    s_vol = k[level < 0 || level > 2 ? 2 : level];
}

extern "C" void sfx_play(int id) {
    if (id < 0 || id >= SFX_N) return;
    if (id == SFX_CURSOR) { /* fast scrolling: one click per 35 ms at most, under the 50 ms
                              * fastest key repeat, so every step clicks (60 ms dropped every other: uneven, user) */
        static SceUInt64 last;
        SceUInt64 t = sceKernelGetProcessTimeWide();
        if (t - last < 35000) return;
        last = t;
    }
    id = alias(id);
    if (!s_on || s_sema < 0 || !s_snd[id].ok) return;
    s_req = id;
    sceKernelSignalSema(s_sema, 1);
}

static uint32_t le32(const uint8_t *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }

/* reads the header, keeps short sounds; 1 = playable */
static int snd_load(int id) {
    if (!k_file[id]) return 0;
    char path[64];
    sceClibSnprintf(path, sizeof path, SFX_DIR "%s", k_file[id]);
    SceUID fd = sceIoOpen(path, SCE_O_RDONLY, 0);
    if (fd < 0) return 0;
    uint8_t h[128];
    int n = sceIoRead(fd, h, sizeof h), ok = 0;
    Snd &s = s_snd[id];
    if (n >= 44 && !sceClibMemcmp(h, "RIFF", 4) && !sceClibMemcmp(h + 8, "WAVE", 4)) {
        int fmt_ok = 0;
        for (int i = 12; i + 8 <= n;) {
            uint32_t sz = le32(h + i + 4);
            if (!sceClibMemcmp(h + i, "fmt ", 4) && i + 24 <= n) {
                int tag = h[i + 8] | h[i + 9] << 8, ch = h[i + 10], bits = h[i + 22];
                fmt_ok = tag == 1 && (ch == 1 || ch == 2) && bits == 16 && le32(h + i + 12) == 48000;
                s.ch = (uint8_t)ch;
            } else if (!sceClibMemcmp(h + i, "data", 4)) {
                s.data_off = i + 8, s.bytes = sz;
                ok = fmt_ok && sz > 0;
                break;
            }
            i += 8 + sz + (sz & 1);
        }
    }
    if (ok && s.bytes <= RESIDENT_MAX && (s.pcm = (int16_t *)sce_paf_malloc(s.bytes))) {
        sceIoLseek(fd, s.data_off, SCE_SEEK_SET);
        if (sceIoRead(fd, s.pcm, s.bytes) != (int)s.bytes) ok = 0; /* (a short file: nothing played) */
    }
    sceIoClose(fd);
    s.ok = (uint8_t)ok;
    return ok;
}

static int sfx_thread(SceSize, void *) {
    int16_t *buf = (int16_t *)sce_paf_malloc(GRAIN * 4); /* one stereo grain */
    int found = 0, files = 0, resident = 0;
    for (int i = 0; i < SFX_N; i++)
        files += k_file[i] != NULL, found += snd_load(i), resident += s_snd[i].pcm ? (int)s_snd[i].bytes : 0;
    xs_log("sfx: %d/%d sounds (%d KB resident), %s", found, files, resident / 1024, buf ? "ready" : "no buffer");
    if (!buf) return 0;
    for (;;) {
        sceKernelWaitSema(s_sema, 1, NULL);
        int id = s_req;
        s_req = -1;
        if (id < 0) continue;
        int port = sceAudioOutOpenPort(SCE_AUDIO_OUT_PORT_TYPE_MAIN, GRAIN, 48000, SCE_AUDIO_OUT_MODE_STEREO);
        int main_err = port;
        if (port < 0) /* SceShell may hold the main port: a voice port mixes the same */
            port = sceAudioOutOpenPort(SCE_AUDIO_OUT_PORT_TYPE_VOICE, GRAIN, 48000, SCE_AUDIO_OUT_MODE_STEREO);
        static int plays;
        if (plays++ < 4) xs_log("sfx: play %s, main port 0x%08X, port 0x%08X, vol %d", k_file[id], main_err, port, s_vol);
        if (port < 0) {
            static int warned;
            if (!warned++) xs_log("sfx: no audio port 0x%08X", port);
            continue;
        }
        /* user (long lists sounded wrong): the port stays open while sounds
         * follow each other (300 ms after the last), instead of an open and
         * a release around every 39 ms click, which made the clicks uneven */
        static int kept_logged;
        if (!kept_logged++) xs_log("sfx: port kept 300 ms between sounds, clicks every 35 ms at most");
        for (;;) {
        int vol[2] = {s_vol, s_vol};
        sceAudioOutSetVolume(port, (SceAudioOutChannelFlag)(SCE_AUDIO_VOLUME_FLAG_L_CH | SCE_AUDIO_VOLUME_FLAG_R_CH), vol);
        while (id >= 0) {
            Snd &s = s_snd[id];
            SceUID fd = -1;
            if (!s.pcm) { /* stream */
                char path[64];
                sceClibSnprintf(path, sizeof path, SFX_DIR "%s", k_file[id]);
                fd = sceIoOpen(path, SCE_O_RDONLY, 0);
                if (fd >= 0) sceIoLseek(fd, s.data_off, SCE_SEEK_SET);
            }
            uint32_t frame_bytes = s.ch * 2u, frames = s.bytes / frame_bytes, pos = 0;
            int next = -1, fading = 0;
            int16_t tmp[GRAIN * 2]; /* one streamed grain (1 KB, on the thread's stack) */
            while (pos < frames) {
                uint32_t k = frames - pos < GRAIN ? frames - pos : GRAIN;
                const int16_t *src = s.pcm ? s.pcm + pos * s.ch : tmp;
                if (!s.pcm && (fd < 0 || sceIoRead(fd, tmp, k * frame_bytes) != (int)(k * frame_bytes))) break;
                for (uint32_t f = 0; f < GRAIN; f++) { /* to stereo, zero-padded to a full grain */
                    int16_t l = 0, r = 0;
                    if (f < k) l = src[f * s.ch], r = src[f * s.ch + (s.ch - 1)];
                    if (fading) { /* cut by a new sound: ~5 ms ramp to 0, no click, no overlap */
                        int g = GRAIN - (int)f;
                        l = (int16_t)(l * g / GRAIN), r = (int16_t)(r * g / GRAIN);
                    }
                    buf[f * 2] = l, buf[f * 2 + 1] = r;
                }
                int out = sceAudioOutOutput(port, buf); /* blocks this thread only */
                if (out < 0 && plays <= 4) xs_log("sfx: output 0x%08X", out);
                pos += k;
                if (fading) break;
                if (s_req >= 0) { /* newest wins: this one fades out over one grain first */
                    next = s_req, s_req = -1;
                    fading = 1;
                }
            }
            if (fd >= 0) sceIoClose(fd);
            id = next;
        }
        sceAudioOutOutput(port, NULL); /* wait for the last grain */
        SceUInt wait_us = 300000;
        if (sceKernelWaitSema(s_sema, 1, &wait_us) < 0) break; /* quiet 300 ms: give the port back */
        id = s_req;
        s_req = -1;
        if (id < 0) break;
        }
        sceAudioOutReleasePort(port);
    }
    return 0;
}

extern "C" void sfx_start(void) {
    if (s_sema >= 0) return;
    s_sema = sceKernelCreateSema("psp2xmb_sfx", 0, 0, 1, NULL);
    SceUID t = s_sema >= 0 ? sceKernelCreateThread("psp2xmb_sfx", sfx_thread, 0x40, 0x2000, 0, 0, NULL) : -1;
    if (t < 0 || sceKernelStartThread(t, 0, NULL) < 0) xs_log("sfx: thread failed 0x%08X", t);
}
