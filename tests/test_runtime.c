/* test_runtime.c - testes do runtime no PC (sem graficos na tela).
 * Uso: TB_ASSETS=<saida do conversor> TB_DATA=<pasta vazia> build/host/test_runtime
 * Espera nos assets: save.bin, loading.ptx (de loading.png) e test.pac convertido. */
#include "platform/plat.h"
#include "platform/gfx.h"
#include "game/utility.h"
#include "game/gamedata.h"
#include "game/texture.h"
#include "game/jrt.h"
#include "game/jstring.h"
#include "sjis_vectors.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

static int fails;
#define CHECK(c) do { if (!(c)) { printf("FALHOU %s:%d: %s\n", __FILE__, __LINE__, #c); fails++; } } while (0)

int main(void) {
    plat_init();
    gfx_init();

    /* save.bin: copiado dos assets para data na primeira leitura, depois lido de data */
    CHECK(!plat_file_exists(plat_path(plat_data_dir(), "save.bin")));
    int8_t *s = Utility_readDataFile("save.bin");
    CHECK(s && JLEN(s) == 12906);
    CHECK(plat_file_exists(plat_path(plat_data_dir(), "save.bin")));
    if (s) {
        s[100] = 42;
        CHECK(Utility_writeDataFileAt("save.bin", s, 100, 1, 100));
        jarr_free(s);
        s = Utility_readDataFile("save.bin");
        CHECK(s && s[100] == 42);   /* agora vem da area gravavel */
        jarr_free(s);
    }

    /* loading.png -> loading.ptx */
    int8_t *ld = Utility_readDataRaw("loading.png");
    CHECK(ld && JLEN(ld) > 32 && memcmp(ld, "PTX", 3) == 0);
    if (ld) {
        int id = Texture_loadEncoded((const uint8_t *)ld, JLEN(ld), true);
        CHECK(id != 0 && gfx_tex_width(id) == 200 && gfx_tex_height(id) == 120);
        Texture_dispose(id);
        jarr_free(ld);
    }
    CHECK(Utility_checkFile("loading.png"));
    CHECK(!Utility_checkFile("nao_existe.png"));

    /* InttoString */
    CHECK(strcmp(Utility_InttoString(2, 7), "07") == 0);
    CHECK(strcmp(Utility_InttoString(3, 255), "255") == 0);
    CHECK(strcmp(Utility_InttoString(4, 12), "0012") == 0);

    /* .pac convertido: texturas PTX + sprite + bin */
    GlobalWork gw;
    GlobalWork_New(&gw);
    GameData gd;
    GameData_New(&gd);
    CHECK(GameData_InitFile(&gd, &gw, "test", -1, 0));
    CHECK(gd.imageCount == 11);
    CHECK(GameData_getImageWidth(&gd, 2) == 700 && GameData_getImageHeight(&gd, 2) == 300);
    CHECK(gd.sprite && gd.sprite->imageCount == 1 && JLEN(gd.sprite->pData) == 2);
    CHECK(GameData_getSoundCount(&gd) == 1);
    int8_t *bin = GameData_getData(&gd, GAMEDATA_TYPE_BIN);
    CHECK(bin && JLEN(bin) == 16 && bin[15] == 15);
    /* filtro de imagens (loadFilter & 1) */
    GameData_Dispose(&gd, &gw);
    CHECK(GameData_InitFile(&gd, &gw, "test", -1, 1));
    CHECK(gd.imageCount == 0);
    GameData_Dispose(&gd, &gw);

    /* PTX corrompido nao cria textura */
    uint8_t bad[40] = { 'P', 'T', 'X', '1', 10, 0, 10, 0, 10, 0, 10, 0, 16, 0, 16, 0, 0, 1 };
    bad[20] = 0xFF; bad[21] = 0xFF;   /* tamanho dos dados maior que o bloco */
    CHECK(Texture_loadEncoded(bad, sizeof bad, true) == 0);

    /* new String(bytes, charset): resultado identico ao do Java (vetores gerados pelo Java) */
    int sj_fail = 0;
    for (int i = 0; i < SJIS_VECTOR_COUNT; i++) {
        const SjisVector *v = &g_sjis_vectors[i];
        char *u = JStr_fromBytes((const int8_t *)v->in, 0, v->len, v->charset);
        if (!u || strcmp(u, v->utf8) != 0) {
            if (sj_fail++ < 5) printf("FALHOU vetor %d (%s, %d bytes): '%s' != '%s'\n", i, v->charset, v->len, u ? u : "(null)", v->utf8);
        }
        free(u);
    }
    CHECK(sj_fail == 0);
    {   /* offset/len e charset desconhecido */
        int8_t abc[] = { 'x', 'A', 'B', 'C', 'y' };
        char *u = JStr_fromBytes(abc, 1, 3, "Shift_JIS");
        CHECK(u && strcmp(u, "ABC") == 0);
        free(u);
        CHECK(JStr_fromBytes(abc, 0, 5, "EUC-JP") == NULL);
        /* desvio proposital: UTF-8 valido pedido como Shift_JIS (charf do mod) sai como UTF-8 */
        const char *utf = "\xe6\x9c\xac\xe6\xb0\x97\xe3\x81\xa7\xe3\x81\x93\xe3\x81\x84\xe3\x82\x88";
        int8_t pad[24] = {0};
        memcpy(pad, utf, strlen(utf));
        u = JStr_fromBytes(pad, 0, (int32_t)strlen(utf), "Shift_JIS");
        CHECK(u && strcmp(u, utf) == 0);
        free(u);
        /* Shift_JIS de verdade continua Shift_JIS: "ab" + 0x82A0 (hiragana a) */
        int8_t sj[] = { 'a', 'b', (int8_t)0x82, (int8_t)0xA0 };
        u = JStr_fromBytes(sj, 0, 4, "Shift_JIS");
        CHECK(u && strcmp(u, "ab\xe3\x81\x82") == 0);
        free(u);
    }

    printf(fails ? "%d falha(s)\n" : "OK: todos os testes passaram\n", fails);
    return fails ? 1 : 0;
}
