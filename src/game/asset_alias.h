/* asset_alias.h - substitutos de asset para testes (desligado por padrao).
 * Se a pasta de assets tiver "placeholders.txt", cada arquivo ausente que casar com uma regra
 * e trocado pelo exemplar da familia. Uma regra por linha: "<padrao> <exemplar>", com '#' = digito:
 *     card###.pac card007.pac
 *     se_##.ogg   se_00.ogg
 * Vale para leitura e para Utility_checkFile (o jogo lista personagens/cartas pela existencia). */
#ifndef ASSET_ALIAS_H
#define ASSET_ALIAS_H

#include <stdbool.h>

/* O asset existe (ou tem substituto)? Mesmo criterio de asset_resolve, sem abrir arquivo:
 * a pasta de assets e listada uma vez e consultada em memoria. */
bool asset_exists(const char *name);
bool asset_available(const char *name);

/* Caminho do asset 'name' na pasta de assets, ja com o substituto aplicado se for o caso. */
const char *asset_resolve(const char *name);

#endif
