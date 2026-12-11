//	###################################################################
/*
🐹 Hamster_Png.h — Gravador de PNG RGBA (single-header, sem dependências)
═══════════════════════════════════════════════════════════════════════
Roadmap 3D, itens 5 e 9 (foto). Só escreve o arquivo: quem lê os pixels da GPU
é o módulo Vulkan (vkCmdCopyImageToBuffer, ainda a fazer).

• Entrada: pixels RGBA de 8 bits por canal, linhas de cima para baixo.
• Compressão: NENHUMA (blocos "stored" do zlib). O PNG é válido em qualquer
  leitor, mas grande (1920x1080 ≈ 8 MB). Para arquivos menores, troque por
  stb_image_write.h ou pela crate png — a API aqui pode continuar a mesma.
• Se a GPU devolver BGRA (comum em swapchain), use hw_png_bgra_to_rgba antes.

Uso (em UM .c do projeto):
    #define HAMSTER_PNG_IMPLEMENTATION
    #include "Hamster_Png.h"
Nos outros arquivos, inclua sem o #define.

    hw_png_write_rgba("foto.png", 1920, 1080, pixels, 0);   // 0 = linhas coladas
═══════════════════════════════════════════════════════════════════════
*/
//	###################################################################

#ifndef HAMSTER_PNG_H
#define HAMSTER_PNG_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Escreve um PNG RGBA 8 bits. stride_bytes = bytes entre o início de duas linhas
   (0 = largura*4). Retorna true em sucesso. */
bool hw_png_write_rgba(const char *path, uint32_t width, uint32_t height,
                       const uint8_t *rgba, size_t stride_bytes);

/* Troca B e R em place (BGRA ↔ RGBA) para count pixels. */
void hw_png_bgra_to_rgba(uint8_t *pixels, size_t pixel_count);

#ifdef __cplusplus
}
#endif

#endif /* HAMSTER_PNG_H */

/* ===================================================================
IMPLEMENTAÇÃO
=================================================================== */
#ifdef HAMSTER_PNG_IMPLEMENTATION
#ifndef HAMSTER_PNG_IMPLEMENTATION_DONE
#define HAMSTER_PNG_IMPLEMENTATION_DONE

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint32_t hw_png_crc_table_[256];
static bool     hw_png_crc_ready_ = false;

static void hw_png_crc_init_(void) {
    for (uint32_t n = 0; n < 256; ++n) {
        uint32_t c = n;
        for (int k = 0; k < 8; ++k) c = (c & 1u) ? (0xEDB88320u ^ (c >> 1)) : (c >> 1);
        hw_png_crc_table_[n] = c;
    }
    hw_png_crc_ready_ = true;
}

static uint32_t hw_png_crc_update_(uint32_t crc, const uint8_t *buf, size_t len) {
    uint32_t c = crc;
    for (size_t i = 0; i < len; ++i) c = hw_png_crc_table_[(c ^ buf[i]) & 0xFFu] ^ (c >> 8);
    return c;
}

static void hw_png_be32_(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)(v >> 24); p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8);  p[3] = (uint8_t)v;
}

/* Escreve um chunk: tamanho, tipo, dados, CRC(tipo+dados). */
static bool hw_png_chunk_(FILE *f, const char type[4], const uint8_t *data, uint32_t len) {
    uint8_t hdr[8];
    hw_png_be32_(hdr, len);
    memcpy(hdr + 4, type, 4);
    if (fwrite(hdr, 1, 8, f) != 8) return false;
    if (len && fwrite(data, 1, len, f) != len) return false;
    uint32_t crc = 0xFFFFFFFFu;
    crc = hw_png_crc_update_(crc, (const uint8_t *)type, 4);
    if (len) crc = hw_png_crc_update_(crc, data, len);
    crc ^= 0xFFFFFFFFu;
    uint8_t tail[4];
    hw_png_be32_(tail, crc);
    return fwrite(tail, 1, 4, f) == 4;
}

void hw_png_bgra_to_rgba(uint8_t *pixels, size_t pixel_count) {
    if (!pixels) return;
    for (size_t i = 0; i < pixel_count; ++i) {
        uint8_t t = pixels[i * 4];
        pixels[i * 4] = pixels[i * 4 + 2];
        pixels[i * 4 + 2] = t;
    }
}

bool hw_png_write_rgba(const char *path, uint32_t width, uint32_t height,
                       const uint8_t *rgba, size_t stride_bytes) {
    if (!path || !rgba || width == 0 || height == 0) return false;
    if (width > 0x7FFFFFFFu || height > 0x7FFFFFFFu) return false;
    if (!hw_png_crc_ready_) hw_png_crc_init_();

    size_t row_bytes = (size_t)width * 4u;
    if (stride_bytes == 0) stride_bytes = row_bytes;
    if (stride_bytes < row_bytes) return false;

    /* Dados "crus": para cada linha, 1 byte de filtro (0 = nenhum) + pixels. */
    size_t raw_size = (size_t)height * (row_bytes + 1u);
    if (raw_size / ((size_t)height) != (row_bytes + 1u)) return false;   /* overflow */
    uint8_t *raw = (uint8_t *)malloc(raw_size);
    if (!raw) return false;
    for (uint32_t y = 0; y < height; ++y) {
        uint8_t *dst = raw + (size_t)y * (row_bytes + 1u);
        dst[0] = 0;
        memcpy(dst + 1, rgba + (size_t)y * stride_bytes, row_bytes);
    }

    /* Fluxo zlib: cabeçalho + blocos stored (até 65535 bytes) + Adler-32. */
    size_t blocks = (raw_size + 65534u) / 65535u;
    size_t z_size = 2u + raw_size + blocks * 5u + 4u;
    uint8_t *z = (uint8_t *)malloc(z_size);
    if (!z) { free(raw); return false; }
    size_t zp = 0;
    z[zp++] = 0x78; z[zp++] = 0x01;
    uint32_t a = 1, b = 0;
    size_t pos = 0;
    while (pos < raw_size) {
        size_t n = raw_size - pos;
        if (n > 65535u) n = 65535u;
        bool last = (pos + n == raw_size);
        z[zp++] = last ? 1 : 0;
        z[zp++] = (uint8_t)(n & 0xFFu);
        z[zp++] = (uint8_t)((n >> 8) & 0xFFu);
        z[zp++] = (uint8_t)(~n & 0xFFu);
        z[zp++] = (uint8_t)((~n >> 8) & 0xFFu);
        memcpy(z + zp, raw + pos, n);
        for (size_t i = 0; i < n; ++i) { a = (a + raw[pos + i]) % 65521u; b = (b + a) % 65521u; }
        zp += n;
        pos += n;
    }
    hw_png_be32_(z + zp, (b << 16) | a);
    zp += 4;
    free(raw);

    FILE *f = fopen(path, "wb");
    if (!f) { free(z); return false; }
    static const uint8_t sig[8] = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
    uint8_t ihdr[13];
    hw_png_be32_(ihdr, width);
    hw_png_be32_(ihdr + 4, height);
    ihdr[8] = 8;    /* 8 bits por canal */
    ihdr[9] = 6;    /* RGBA */
    ihdr[10] = 0; ihdr[11] = 0; ihdr[12] = 0;
    bool ok = fwrite(sig, 1, 8, f) == 8
           && hw_png_chunk_(f, "IHDR", ihdr, 13)
           && hw_png_chunk_(f, "IDAT", z, (uint32_t)zp)
           && hw_png_chunk_(f, "IEND", NULL, 0);
    free(z);
    if (fclose(f) != 0) ok = false;
    return ok;
}

#endif /* HAMSTER_PNG_IMPLEMENTATION_DONE */
#endif /* HAMSTER_PNG_IMPLEMENTATION */
