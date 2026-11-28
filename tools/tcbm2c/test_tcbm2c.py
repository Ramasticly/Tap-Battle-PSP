#!/usr/bin/env python3
"""Testes de regressao do tcbm2c: cada caso traduz um trecho Java e confere o C gerado.
Uso: python3 tools/tcbm2c/test_tcbm2c.py"""
import os
import re
import shutil
import sys
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import tcbm2c  # noqa: E402

ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
EXT = ('TCB.java', 'ObjReq.java', 'GlobalWork.java', 'GameData.java', 'KeyData.java')


def translate(body, fields=''):
    d = tempfile.mkdtemp()
    try:
        for f in EXT:
            shutil.copy(os.path.join(ROOT, 'original', 'java', f), d)
        src = 'public final class TCBManajer {\n%s\n void f(GlobalWork var1, int a, int b, float fl, byte[] arr) {\n%s\n }\n}\n' % (fields, body)
        path = os.path.join(d, 'TCBManajer.java')
        open(path, 'w').write(src)
        tr = tcbm2c.Translator(path, os.path.join(d, 'nada'))
        out = os.path.join(d, 'out')
        ok = tr.write(out, check_patches=False)
        if not ok:
            return None, tr.errors
        code = open(os.path.join(out, 'tcbm_gen.c')).read()
        m = re.search(r'void TCBManajer_f\(.*?\n\}\n', code, re.S)
        return re.sub(r'\s*/\* J\d+ \*/', '', m.group(0)), tr.errors
    finally:
        shutil.rmtree(d)


class T(unittest.TestCase):
    def has(self, body, *expect, fields=''):
        c, errs = translate(body, fields)
        self.assertIsNotNone(c, errs)
        flat = re.sub(r'\s+', ' ', c)
        for e in expect:
            self.assertIn(re.sub(r'\s+', ' ', e), flat, '\n' + c)
        return c

    def test_unario_entre_parenteses(self):
        self.has('short s = (short)(-a); int c = (-a) * 2; int d = (a++);',
                 '((int16_t)((-a)))', '((-a)) * 2', '((a++))')

    def test_char_literal(self):
        self.has("int m = a & '\\uff00'; char c = 'A';", '(a & 65280)', 'uint16_t c = 65')

    def test_divisao_e_deslocamento(self):
        self.has('int q = a / b; int r = a % b; int s = a << b; int t = a >> 33; long u = 5L / b; int v = a / 1000; int w = a % 7;',
                 'JDIV32(a, b)', 'JMOD32(a, b)', 'JSHL32(a, b)', 'JSHR32(a, 33)', 'JDIV64(INT64_C(5), b)',
                 'int32_t v = (a / 1000)', 'int32_t w = (a % 7)')

    def test_float_para_int(self):
        self.has('int i = (int)fl; byte k = (byte)fl; a += fl;',
                 'JF2I(fl)', '((int8_t)JF2I(fl))', 'a = JF2I((a + fl))')

    def test_literal_hex_grande(self):
        self.has('int m = 0xFFFFFFFF;', '((int32_t)0xFFFFFFFFu)')

    def test_rotulos(self):
        c = self.has('label1: { if (a > 0) { break label1; } b = 1; } a = 2;', 'goto L1_label1_brk;', 'L1_label1_brk: ;')
        self.assertIn('L1_label1_brk: ;', c)

    def test_continue_rotulado_em_laco_interno(self):
        self.has('outer: for (int i = 0; i < 3; ++i) { while (true) { continue outer; } }',
                 'goto L1_outer_cont;', 'L1_outer_cont: ;')

    def test_switch_com_declaracao(self):
        self.has('switch (a) { case 1: int z = 3; b = z; break; default: b = 0; }',
                 'case 1: ;', 'int32_t z = 3;', 'default: ;')

    def test_try_catch_com_break_e_return(self):
        c = self.has('lb: { try { if (a == 0) { break lb; } arr[a] = 1; return; } catch (Exception e) { b = 1; } }',
                     'JTRY_BEGIN(_jt1)', 'JTRY_POP(_jt1); goto L1_lb_brk;', 'JTRY_POP(_jt1); return;',
                     'JAT(arr, a)', 'JTRY_CATCH(_jt1)', 'JTRY_END(_jt1)')
        self.assertIn('volatile', c)        # locais/parametros sobrevivem ao longjmp

    def test_acesso_fora_do_try_nao_checado_por_padrao(self):
        self.has('arr[a] = 2;', 'JAX(arr, a)')

    def test_campos_e_estaticos(self):
        self.has('this.x = A[1]; var1.iLocale = 0;', 'self->x = JAX(TCBM_A, 1)', 'JNX(var1)->iLocale = 0',
                 fields='static int[] A = new int[4]; int x;')

    def test_string_concat_e_api(self):
        self.has('String s = "se_" + Utility.InttoString(2, a);', 'JStr_concat("se_", Utility_InttoString(2, a))')

    def test_patch_substitui_so_o_case(self):
        old = dict(tcbm2c.patches.PATCHES)
        tcbm2c.patches.PATCHES.clear()
        tcbm2c.patches.PATCHES[('f', 2)] = ('teste', 'b = 99;\nbreak;')
        try:
            c = self.has('switch (a) { case 1: b = 1; break; case 2: b = 2; break; case 3: b = 3; break; }',
                         'case 1: ; b = 1; break;', 'case 2: ; /* PATCH', 'b = 99; break;', 'case 3: ; b = 3;')
            self.assertNotIn('b = 2;', c)
        finally:
            tcbm2c.patches.PATCHES.clear()
            tcbm2c.patches.PATCHES.update(old)

    def test_construcao_desconhecida_falha(self):
        c, errs = translate('Object o = new java.util.Random();')
        self.assertIsNone(c)
        self.assertTrue(errs)


if __name__ == '__main__':
    unittest.main(verbosity=1)
