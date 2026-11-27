/* texture.h - carrega imagens de dentro dos .pac para texturas gfx (substitui AndroidGLTexture +
 * BitmapFactory). Retorna id de textura (0 em falha). */
#ifndef TEXTURE_H
#define TEXTURE_H
#include <stdint.h>
#include <stdbool.h>

int  Texture_loadEncoded(const uint8_t *data, int32_t size, bool linear);
void Texture_dispose(int id);

#endif
