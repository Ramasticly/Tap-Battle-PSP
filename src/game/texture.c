/* texture.c - cria texturas a partir das imagens dos .pac.
 *   - PTX1/PTX2 (gerado pelo conversor de assets, tools/converter): dados ja no layout do GU, sem
 *     decodificar. PTX2 guarda so a area nao transparente (recorte); o UV e corrigido no gfx.
 *   - PNG: decodificado com stb_image (para testar com .pac originais no PC). */
#include "texture.h"
#include "../platform/gfx.h"
#include "../platform/plat.h"

#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_NO_STDIO
#include "stb_image.h"

static uint32_t u16le(const uint8_t *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8; }
static uint32_t u32le(const uint8_t *p) {
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

#define PTX_HEADER 32
#define PTX2_HEADER 40   /* PTX2 = PTX1 + recorte (cx, cy, cw, ch) */

/* Ver TextureEncoder.java para o layout. */
static int load_ptx(const uint8_t *d, int32_t size, bool linear) {
    if (size < PTX_HEADER) return 0;
    bool crop = d[3] == '2';
    uint32_t hdr = crop ? PTX2_HEADER : PTX_HEADER;
    if ((uint32_t)size < hdr) return 0;
    int w = (int)u16le(d + 4), h = (int)u16le(d + 6);
    int sw = (int)u16le(d + 8), sh = (int)u16le(d + 10);
    int pw = (int)u16le(d + 12), ph = (int)u16le(d + 14);
    int fmt = d[16];
    bool swz = d[17] != 0;
    uint32_t dsize = u32le(d + 20), clut_off = u32le(d + 24), colors = u32le(d + 28);
    if ((uint64_t)hdr + dsize > (uint64_t)size) return 0;
    const uint32_t *clut = NULL;
    uint32_t clut_buf[256];
    if (colors) {
        if (colors > 256 || (uint64_t)clut_off + colors * 4 > (uint64_t)size) return 0;
        for (uint32_t i = 0; i < colors; i++) clut_buf[i] = u32le(d + clut_off + i * 4);
        clut = clut_buf;
    }
    int id = gfx_tex_create_raw(w, h, sw, sh, pw, ph, fmt, swz, d + hdr, dsize, clut, (int)colors, linear);
    if (!id) LOGI("Texture", "PTX invalido (%dx%d fmt %d buffer %dx%d)", w, h, fmt, pw, ph);
    else if (crop)
        gfx_tex_set_crop(id, (int)u16le(d + 32), (int)u16le(d + 34), (int)u16le(d + 36), (int)u16le(d + 38));
    return id;
}

/* Android: BitmapFactory gera Bitmap premultiplicado e GLUtils.texImage2D envia assim; o jogo
 * depende disso (drawMode 3 = GL_ONE, GL_ONE_MINUS_SRC_ALPHA). Formula do Skia (SkMulDiv255Round),
 * a mesma de TextureEncoder.java no conversor. */
static void premultiply_rgba(uint8_t *p, size_t pixels) {
    for (size_t i = 0; i < pixels; i++, p += 4) {
        unsigned a = p[3];
        if (a == 255) continue;
        for (int k = 0; k < 3; k++) {
            unsigned t = p[k] * a + 128;
            p[k] = (uint8_t)((t + (t >> 8)) >> 8);
        }
    }
}

int Texture_loadEncoded(const uint8_t *data, int32_t size, bool linear) {
    if (!data || size <= 0) return 0;
    if (size >= 4 && data[0] == 'P' && data[1] == 'T' && data[2] == 'X' && (data[3] == '1' || data[3] == '2'))
        return load_ptx(data, size, linear);
    int w, h, n;
    uint8_t *px = stbi_load_from_memory(data, size, &w, &h, &n, 4);
    if (!px) { LOGI("Texture", "falha ao decodificar imagem (%d bytes)", (int)size); return 0; }
    premultiply_rgba(px, (size_t)w * h);
    int id = gfx_tex_create_rgba(w, h, px, linear);
    stbi_image_free(px);
    return id;
}

void Texture_dispose(int id) { gfx_tex_delete(id); }
