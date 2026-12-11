//	###################################################################
/*
🐹 Hamster_Clock.h — Relógio de passo fixo (single-header, sem dependências)
═══════════════════════════════════════════════════════════════════════
Roadmap 3D, item 6. Dois modos:

1) TEMPO REAL (jogo/tela): hw_clock_advance(&c, dt_real_s) devolve quantos passos
   fixos de 1/fps rodar neste quadro (acumulador). Limita a HW_CLOCK_MAX_STEPS por
   chamada para não travar depois de uma pausa longa.

2) CAPTURA (foto/vídeo): hw_clock_capture_step(&c) avança EXATAMENTE 1 quadro,
   sem olhar o relógio. O tempo da animação é frame/fps (sem acumular erro),
   então o resultado é o mesmo em qualquer máquina.

Uso (captura):
    HwClock c; hw_clock_init(&c, 30);
    for (int i = 0; i < 90; ++i) {
        hw_clock_capture_step(&c);
        double t = hw_clock_time(&c);   // t = frame / fps
        // avaliar a animação em t, renderizar fora da tela, ler pixels, salvar
    }
═══════════════════════════════════════════════════════════════════════
*/
//	###################################################################

#ifndef HAMSTER_CLOCK_H
#define HAMSTER_CLOCK_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef HW_CLOCK_MAX_STEPS
#define HW_CLOCK_MAX_STEPS 5
#endif

typedef struct HwClock {
    uint32_t fps;        /* quadros por segundo (ex.: 24, 30, 60) */
    double   step_s;     /* 1.0 / fps */
    uint64_t frame;      /* quadros já avançados */
    double   acc_s;      /* acumulador (modo tempo real) */
} HwClock;

static inline void hw_clock_init(HwClock *c, uint32_t fps) {
    if (fps == 0) fps = 30;
    c->fps = fps;
    c->step_s = 1.0 / (double)fps;
    c->frame = 0;
    c->acc_s = 0.0;
}

static inline void hw_clock_reset(HwClock *c) {
    c->frame = 0;
    c->acc_s = 0.0;
}

/* Tempo da animação em segundos: frame / fps (exato, sem deriva). */
static inline double hw_clock_time(const HwClock *c) {
    return (double)c->frame / (double)c->fps;
}

/* Modo captura: avança exatamente 1 quadro. */
static inline void hw_clock_capture_step(HwClock *c) {
    c->frame++;
}

/* Modo tempo real: soma o tempo real e devolve quantos passos rodar (0..MAX).
   Cada passo também avança c->frame. dt_real_s negativo é ignorado. */
static inline int hw_clock_advance(HwClock *c, double dt_real_s) {
    if (dt_real_s > 0.0) c->acc_s += dt_real_s;
    int steps = 0;
    while (c->acc_s >= c->step_s && steps < HW_CLOCK_MAX_STEPS) {
        c->acc_s -= c->step_s;
        c->frame++;
        steps++;
    }
    if (steps == HW_CLOCK_MAX_STEPS && c->acc_s >= c->step_s)
        c->acc_s = 0.0;   /* descarta o atraso acumulado (pausa longa) */
    return steps;
}

#ifdef __cplusplus
}
#endif

#endif /* HAMSTER_CLOCK_H */
