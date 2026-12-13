#include <3ds.h>
/* NDSP na libctru atual: o antigo <3ds/ndsp.h> NAO existe mais
 * (erro do build #30 do Save Editor, run 47559547237). A API foi
 * dividida em <3ds/ndsp/ndsp.h> (init, output, wavebuf) e
 * <3ds/ndsp/channel.h> (canal: formato, taxa, mix, wavebufs).
 * O <3ds.h> ja inclui os dois, mas o include explicito e o
 * correto aqui — mesmo padrao do audio.c do Save Editor. */
#include <3ds/ndsp/ndsp.h>
#include <3ds/ndsp/channel.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "audio.h"

/* ------------------------------------------------------------------ */
/* Configuracao.                                                       */
/* ------------------------------------------------------------------ */
#define BGM_CHN 0
#define BGM_NBUF 4              /* 1 tocando + 3 na fila: ~1,5 s de folga */
#define BGM_THREAD_STACK 16384  /* so fread: pilha pequena basta */
#define BGM_THREAD_PRIO 0x18    /* maior prioridade de usuario */
#define BGM_BUF_SAMPLES 8192    /* ~371 ms a 22050 Hz por buffer */
#define BGM_TAXA 22050.0f
#define BGM_VOLUME 0.6f         /* arquivo e alto (pico 0 dB): BGM de fundo */
#define BGM_ARQUIVO "romfs:/bgm.wav"

/* ------------------------------------------------------------------ */
/* Estado.                                                             */
/* ------------------------------------------------------------------ */
static FILE *g_arq = NULL;
static long g_dados_inicio = 0; /* offset do chunk "data" no WAV */
static long g_dados_bytes = 0;  /* tamanho do chunk "data" */
static long g_restante = 0;     /* bytes ate o fim do chunk "data" */
static ndspWaveBuf g_wave[BGM_NBUF];
static void *g_bufmem[BGM_NBUF];
static int g_ativo = 0;
static Thread g_thread = 0;
static volatile int g_parar = 0;

static u32 ler_u32le(const unsigned char *p) {
    return (u32)p[0] | ((u32)p[1] << 8) | ((u32)p[2] << 16) | ((u32)p[3] << 24);
}
static u16 ler_u16le(const unsigned char *p) {
    return (u16)((u16)p[0] | ((u16)p[1] << 8));
}

/* Abre o WAV e valida o formato (PCM 16 bits, mono, 22050 Hz).
 * Percorre os chunks RIFF de verdade (nao assume header de 44
 * bytes). Retorna 1 se o arquivo serve; 0 = sem musica. */
static int bgm_abrir(void) {
    unsigned char cab[12];
    int fmt_ok = 0;
    g_arq = fopen(BGM_ARQUIVO, "rb");
    if (g_arq == NULL) return 0;
    if (fread(cab, 1, sizeof(cab), g_arq) != sizeof(cab) ||
        memcmp(cab, "RIFF", 4) != 0 || memcmp(cab + 8, "WAVE", 4) != 0) {
        return 0;
    }
    for (;;) {
        unsigned char ch[8];
        u32 tam;
        long pos;
        if (fread(ch, 1, sizeof(ch), g_arq) != sizeof(ch)) return 0;
        tam = ler_u32le(ch + 4);
        pos = ftell(g_arq);
        if (pos < 0) return 0;
        if (memcmp(ch, "fmt ", 4) == 0) {
            unsigned char fmt[16];
            if (tam < sizeof(fmt) || fread(fmt, 1, sizeof(fmt), g_arq) != sizeof(fmt)) {
                return 0;
            }
            /* 1 = PCM, 1 canal, 22050 Hz, 16 bits — o formato do
             * romfs/bgm.wav gerado para este app. Outro formato
             * nao toca (silencio), em vez de tocar errado. */
            fmt_ok = (ler_u16le(fmt) == 1 && ler_u16le(fmt + 2) == 1 &&
                      ler_u32le(fmt + 4) == 22050 && ler_u16le(fmt + 14) == 16);
            if (!fmt_ok) return 0;
        } else if (memcmp(ch, "data", 4) == 0) {
            if (!fmt_ok || tam == 0) return 0;
            g_dados_inicio = pos;
            g_dados_bytes = (long)(tam & ~1u); /* amostras de 2 bytes */
            g_restante = g_dados_bytes;
            return 1;
        }
        /* Pula o chunk (chunks RIFF tem tamanho par: +1 se impar). */
        if (fseek(g_arq, pos + (long)tam + (long)(tam & 1u), SEEK_SET) != 0) {
            return 0;
        }
    }
}

/* Enche um buffer com BGM_BUF_SAMPLES amostras, voltando ao
 * inicio do chunk "data" quando ele acaba (loop sem corte: o
 * fim e o comeco da musica podem cair no mesmo buffer). */
static void bgm_encher(int i) {
    s16 *dst = (s16 *)g_bufmem[i];
    int faltam = BGM_BUF_SAMPLES;
    int voltas = 0;
    while (faltam > 0 && voltas < 4) {
        long ler = (long)faltam * 2;
        size_t lidos;
        if (ler > g_restante) ler = g_restante;
        if (ler <= 0) {
            /* Fim da musica: volta pro inicio (loop). */
            if (fseek(g_arq, g_dados_inicio, SEEK_SET) != 0) break;
            g_restante = g_dados_bytes;
            voltas++;
            continue;
        }
        lidos = fread(dst, 1, (size_t)ler, g_arq);
        if (lidos == 0) {
            /* Arquivo truncado: tenta o loop uma vez; se nem
             * assim ler, completa com silencio (nunca trava). */
            if (fseek(g_arq, g_dados_inicio, SEEK_SET) != 0) break;
            g_restante = g_dados_bytes;
            voltas++;
            continue;
        }
        dst += lidos / 2;
        faltam -= (int)(lidos / 2);
        g_restante -= (long)(lidos & ~(size_t)1);
        if ((lidos & 1u) != 0) g_restante = 0; /* byte solto: forca loop */
    }
    if (faltam > 0) memset(dst, 0, (size_t)faltam * sizeof(s16));
    g_wave[i].nsamples = BGM_BUF_SAMPLES;
    DSP_FlushDataCache(g_bufmem[i], BGM_BUF_SAMPLES * sizeof(s16));
    ndspChnWaveBufAdd(BGM_CHN, &g_wave[i]);
}

static void bgm_limpar(void) {
    int i;
    for (i = 0; i < BGM_NBUF; i++) {
        if (g_bufmem[i] != NULL) {
            linearFree(g_bufmem[i]);
            g_bufmem[i] = NULL;
        }
    }
    if (g_arq != NULL) {
        fclose(g_arq);
        g_arq = NULL;
    }
    g_ativo = 0;
}

static int dsp_disponivel(void) {
    /* Sem dspfirm.cdc no SD o NDSP pode crashar em titulo instalado
     * (o HBL fornece DSP, por isso no .3dsx funcionava). Sem o
     * arquivo: silencio, app segue normal. */
    FILE *f = fopen("sdmc:/3ds/dspfirm.cdc", "rb");
    if (!f) return 0;
    fclose(f);
    return 1;
}

/* Thread de BGM: reenche os buffers terminados fora do laco da UI.
 * Motivo (teste real 2026-12-12): a UI so desenha quando algo muda;
 * sem desenhar, gspWaitForVBlank retorna na hora e o laco principal
 * (prioridade 16 no RSF) gira sem ceder CPU, sufocando a thread
 * interna do NDSP — a musica so avancava ao apertar botao (desenho
 * sincronizado cedia CPU) e travava. A thread + o svcSleepThread
 * no laco principal resolvem os dois lados. */
static void bgm_thread(void *arg) {
    int i;
    (void)arg;
    while (!g_parar) {
        for (i = 0; i < BGM_NBUF; i++) {
            if (g_wave[i].status == NDSP_WBUF_DONE) bgm_encher(i);
        }
        svcSleepThread(10 * 1000 * 1000LL); /* 10 ms */
    }
}

void bgm_init(void) {
    int i;
    float mix[12] = {BGM_VOLUME, BGM_VOLUME, 0.0f, 0.0f, 0.0f, 0.0f,
                     0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
    if (g_ativo) return;
    if (!bgm_abrir()) {
        bgm_limpar();
        return; /* sem arquivo valido: silencioso */
    }
    if (!dsp_disponivel() || ndspInit() != 0) {
        bgm_limpar();
        return; /* DSP indisponivel: silencioso */
    }
    ndspSetOutputMode(NDSP_OUTPUT_STEREO);
    ndspChnReset(BGM_CHN);
    ndspChnSetInterp(BGM_CHN, NDSP_INTERP_LINEAR);
    ndspChnSetRate(BGM_CHN, BGM_TAXA);
    ndspChnSetFormat(BGM_CHN, NDSP_FORMAT_MONO_PCM16);
    ndspChnSetMix(BGM_CHN, mix);
    for (i = 0; i < BGM_NBUF; i++) {
        g_bufmem[i] = linearAlloc(BGM_BUF_SAMPLES * sizeof(s16));
        if (g_bufmem[i] == NULL) {
            ndspExit();
            bgm_limpar();
            return;
        }
        memset(&g_wave[i], 0, sizeof(g_wave[i]));
        g_wave[i].data_vaddr = g_bufmem[i];
        g_wave[i].nsamples = 0;
        g_wave[i].status = NDSP_WBUF_FREE;
        g_wave[i].looping = false; /* loop e nosso (arquivo), nao do DSP */
    }
    g_ativo = 1;
    for (i = 0; i < BGM_NBUF; i++) bgm_encher(i);
    g_parar = 0;
    g_thread = threadCreate(bgm_thread, NULL, BGM_THREAD_STACK,
                            BGM_THREAD_PRIO, 0, false);
    /* Sem thread (falha rara): bgm_update() reenche no laco da UI. */
}

void bgm_update(void) {
    int i;
    if (!g_ativo || g_thread) return; /* thread cuida do refill */
    for (i = 0; i < BGM_NBUF; i++) {
        if (g_wave[i].status == NDSP_WBUF_DONE) bgm_encher(i);
    }
}

void bgm_exit(void) {
    if (!g_ativo) {
        bgm_limpar();
        return;
    }
    g_ativo = 0;
    g_parar = 1;
    if (g_thread) {
        threadJoin(g_thread, 5LL * 1000 * 1000 * 1000);
        threadFree(g_thread);
        g_thread = 0;
    }
    ndspChnWaveBufClear(BGM_CHN);
    ndspExit();
    bgm_limpar();
}

int bgm_tocando(void) {
    return g_ativo;
}
