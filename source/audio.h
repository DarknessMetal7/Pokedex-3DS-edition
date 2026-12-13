#pragma once

/* Musica de fundo (BGM) da Pokedex 3DS Edition.
 *
 * Toca em loop desde a tela principal (e continua nas outras
 * telas, sem reiniciar), via NDSP (libctru), a partir do arquivo
 * embutido romfs:/bgm.wav (22050 Hz, mono, PCM 16 bits — leve
 * para o Old 3DS).
 *
 * PCM inteiro na memoria linear e um unico wavebuf com
 * looping=true: o DSP repete sozinho, sem thread e sem refill
 * (mesmo padrao de Comparador/Cloner/Tomodachi/Terraria). O
 * streaming anterior travava no 3DS real mesmo com thread
 * dedicada (teste 2026-12-12). bgm_update() virou no-op. Se
 * qualquer coisa falhar (sem romfs, arquivo ausente/corrompido,
 * NDSP indisponivel), o app continua normal, em silencio, sem
 * erro na tela.
 *
 * O som do banner (banner.wav, menu do 3DS) e outra coisa e nao
 * e afetado por este modulo.
 *
 * ASCII: sem acentos em nenhuma string. */

void bgm_init(void);   /* carrega romfs:/bgm.wav e comeca o loop; nunca falha fatal */
void bgm_update(void); /* no-op (loop e do DSP); mantida p/ o main.c */
void bgm_exit(void);   /* para o canal e libera tudo */
int bgm_tocando(void); /* 1 = BGM ativa, 0 = silenciosa (falha ou nao iniciada) */
