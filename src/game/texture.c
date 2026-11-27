/* texture.c - decodificacao de PNG com stb_image (fase 1, antes do conversor de assets). */
#include "texture.h"
#include "../platform/gfx.h"
#include "../platform/plat.h"

#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_NO_STDIO
#include "stb_image.h"

int Texture_loadEncoded(const uint8_t *data, int32_t size, bool linear) {
    int w, h, n;
    uint8_t *px = stbi_load_from_memory(data, size, &w, &h, &n, 4);
    if (!px) { LOGI("Texture", "falha ao decodificar imagem (%d bytes)", (int)size); return 0; }
    int id = gfx_tex_create_rgba(w, h, px, linear);
    stbi_image_free(px);
    return id;
}

void Texture_dispose(int id) { gfx_tex_delete(id); }
