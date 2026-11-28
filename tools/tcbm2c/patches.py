"""patches.py - substituicoes pontuais de um `case` de switch no TCBManajer traduzido.

PATCHES[(metodo_java, valor_do_case)] = (motivo, codigo C)

O corpo inteiro daquele case e trocado pelo codigo C (o rotulo `case N:` continua). O codigo deve
terminar o case (break/goto/return). O tradutor FALHA se a chave nao casar com exatamente um case,
para que uma mudanca no Java nao deixe o patch mudo.
Nomes disponiveis no codigo C: self, var1 (GlobalWork*), TCBM_<campo estatico>, TCBManajer_<metodo>.
"""

PATCHES = {
    # Boot offline. Original: caso 60 vai para 61 (baixar dados iniciais) ou 82 (consulta online,
    # DL_SetAPI); sem rede o 83 cai no 77 ("erro de rede"), que espera um toque e FECHA o jogo
    # (bThreadActive = false). No PSP nao ha servidor: marca os dados iniciais como presentes,
    # salva e vai direto para o titulo (693), como o caso 81 faz depois da consulta.
    ('Game9', 60): (
        'boot offline: pula download/consulta online e vai ao titulo',
        'TCBM_ConfigData[12533] = 1;\n'
        'TCBManajer__FILESave(self, var1);\n'
        'TCBM_tcbNow->md = 693;\n'
        'TCBM_tcbNow->lp = 0;\n'
        'break;'
    ),
}
