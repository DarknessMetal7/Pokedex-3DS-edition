#pragma once

/* Musica de fundo (BGM) da Pokedex 3DS Edition.
 *
 * Toca em loop desde a tela principal (e continua nas outras
 * telas, sem reiniciar), via NDSP (libctru), a partir do arquivo
 * embutido romfs:/bgm.wav (22050 Hz, mono, PCM 16 bits — leve
 * para o Old 3DS; convertido de ~/workspace/sons/
 * pokedex-musica-fundo.wav, que era 44100 Hz).
 *
 * Thread dedicada reenche 4 buffers de 8192 amostras (~371 ms
 * cada, ~1,5 s na fila), independente da UI (que so desenha
 * quando algo muda). bgm_update() e so reserva se a thread nao
 * criar. O laco principal tambem cede CPU (svcSleepThread). Se qualquer coisa falhar (sem romfs,
 * arquivo ausente/corrompido, NDSP indisponivel), o app continua
 * normal, em silencio, sem erro na tela.
 *
 * O som do banner (banner.wav, menu do 3DS) e outra coisa e nao
 * e afetado por este modulo.
 *
 * ASCII: sem acentos em nenhuma string. */

void bgm_init(void);   /* abre romfs:/bgm.wav e comeca o loop; nunca falha fatal */
void bgm_update(void); /* reenche os buffers que o DSP terminou; chamar 1x/frame */
void bgm_exit(void);   /* para o canal e libera tudo */
int bgm_tocando(void); /* 1 = BGM ativa, 0 = silenciosa (falha ou nao iniciada) */
