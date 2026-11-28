#!/usr/bin/env python3
"""tcbm2c.py - tradutor do TCBManajer.java (decompilado) para C, especifico para este port.

    python3 tools/tcbm2c/tcbm2c.py [--java original/java/TCBManajer.java] [--out src/game/tcbm]

Principios:
  * Falha alto: construcao que nao conhece = erro com a linha do Java (nada de TODO silencioso).
    Todos os erros sao listados de uma vez no fim; com erro, o codigo NAO e gravado.
  * Semantica do Java onde o C difere: divisao/resto (JDIV/JMOD), deslocamentos (& 31), conversao
    float->int saturada (JF2I), literais int > 0x7FFFFFFF, char/byte/short.
  * try/catch -> JTRY (setjmp/longjmp, src/game/jexc.h). Acesso a array/objeto dentro de try e
    checado (JAT/JNN -> lanca excecao); fora, macros JAX/JNX so checam com TCBM_CHECKED_ALL.
  * Chamadas externas so pela tabela api_map.py.
  * Metodos em tools/tcbm2c/overrides/<Classe>_<metodo>.c substituem o gerado.
  * Tabelas $d2j$hex sao decodificadas na traducao.
"""
import argparse
import os
import re
import sys

import javalang
from javalang import tree as T
from javalang import parser as JP
from javalang.tokenizer import Operator

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import api_map  # noqa: E402
import patches  # noqa: E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))


# ---------------------------------------------------------------------------
# Correcao do javalang: em "(expr)" os operadores prefixo/posfixo e seletores aplicados ao
# parenteses eram gravados no no interno, sobrescrevendo os dele: (short)(-y) virava (short)y,
# (i++) perdia o ++. Aqui a expressao entre parenteses vira um no proprio (Parenthesized).
# ---------------------------------------------------------------------------
class Parenthesized(T.Primary):
    attrs = ('expression',)


def _patch_javalang():
    if getattr(JP.Parser, '_tcbm_paren', False):
        return
    orig_primary = JP.Parser.parse_primary

    def parse_primary(self):
        if self.tokens.look().value == '(':
            inner = self.parse_par_expression()
            return Parenthesized(expression=inner)
        return orig_primary(self)

    JP.Parser.parse_primary = parse_primary
    JP.Parser._tcbm_paren = True


_patch_javalang()


class TrError(Exception):
    pass


def line_of(node):
    pos = getattr(node, 'position', None) or getattr(node, '_position', None)
    return pos.line if pos else 0


# ---------------------------------------------------------------------------
# Tipos
# ---------------------------------------------------------------------------
PRIMS = {'int', 'short', 'byte', 'char', 'long', 'float', 'double', 'boolean'}
INTEGRAL = {'int', 'short', 'byte', 'char', 'long'}


def jt_name(t):
    """javalang Type -> 'int', 'int[]', 'GameData.SpriteData'..."""
    if t is None:
        return 'void'
    name = t.name
    sub = getattr(t, 'sub_type', None)
    while sub is not None:
        name += '.' + sub.name
        sub = getattr(sub, 'sub_type', None)
    if name == 'GameData.SpriteData':
        name = 'SpriteData'
    return name + '[]' * len(t.dimensions or [])


def base_jt(jt):
    return jt.split('@')[0] if jt else jt


def fixed_len(jt):
    return int(jt.split('@')[1]) if jt and '@' in jt else None


def elem_jt(jt):
    b = base_jt(jt)
    if not b.endswith('[]'):
        raise TrError('indexacao de nao-array (%s)' % jt)
    return b[:-2]


def ctype(jt):
    b = base_jt(jt)
    if b.endswith('[]'):
        inner = ctype(b[:-2])
        return inner + ('*' if inner.endswith('*') else ' *')
    if b in api_map.CTYPES:
        return api_map.CTYPES[b]
    raise TrError('tipo sem mapeamento: %s' % jt)


def numeric_rank(jt):
    return {'byte': 1, 'short': 1, 'char': 1, 'int': 1, 'long': 2, 'float': 3, 'double': 4}.get(base_jt(jt), 0)


def promote(a, b):
    ra, rb = numeric_rank(a), numeric_rank(b)
    r = max(ra, rb)
    return {1: 'int', 2: 'long', 3: 'float', 4: 'double'}.get(r, a)


def cid(name):
    return name.replace('$', '_S_')


# ---------------------------------------------------------------------------
# Literais
# ---------------------------------------------------------------------------
def java_unescape(s):
    """Conteudo de literal Java (sem aspas) -> str Python."""
    out, i = [], 0
    while i < len(s):
        ch = s[i]
        if ch == '\\' and i + 1 < len(s):
            n = s[i + 1]
            if n == 'u':
                j = i + 1
                while j < len(s) and s[j] == 'u':
                    j += 1
                out.append(chr(int(s[j:j + 4], 16)))
                i = j + 4
                continue
            m = {'n': '\n', 't': '\t', 'r': '\r', 'b': '\b', 'f': '\f', '0': '\0', '\\': '\\', "'": "'", '"': '"'}
            if n in '01234567':
                j = i + 1
                while j < len(s) and j < i + 4 and s[j] in '01234567':
                    j += 1
                out.append(chr(int(s[i + 1:j], 8)))
                i = j
                continue
            out.append(m.get(n, n))
            i += 2
            continue
        out.append(ch)
        i += 1
    return ''.join(out)


def c_string(py):
    b = py.encode('utf-8')
    parts = []
    for x in b:
        c = chr(x)
        if c == '"':
            parts.append('\\"')
        elif c == '\\':
            parts.append('\\\\')
        elif 32 <= x < 127:
            parts.append(c)
        else:
            parts.append('\\%03o' % x)
    return '"' + ''.join(parts) + '"'


def literal(v, node):
    if v in ('true', 'false'):
        return v, 'boolean'
    if v == 'null':
        return 'NULL', 'null'
    if v.startswith('"'):
        return c_string(java_unescape(v[1:-1])), 'String'
    if v.startswith("'"):
        s = java_unescape(v[1:-1])
        if len(s) != 1:
            raise TrError('literal char invalido %s' % v)
        return str(ord(s)), 'char'
    s = v.replace('_', '')
    low = s.lower()
    if low.endswith('l'):
        return 'INT64_C(%s)' % s[:-1], 'long'
    is_hex = low.startswith('0x')
    if not is_hex and (low.endswith('f')):
        num = s[:-1]
        if not any(c in num for c in '.eE'):
            num += '.0'
        return num + 'f', 'float'
    if not is_hex and (low.endswith('d') or '.' in s or 'e' in low):
        num = s[:-1] if low.endswith('d') else s
        if not any(c in num for c in '.eE'):
            num += '.0'
        return num, 'double'
    val = int(s, 16) if is_hex else (int(s, 8) if len(s) > 1 and s.startswith('0') else int(s))
    if val > 0x7FFFFFFF:
        if val > 0xFFFFFFFF:
            raise TrError('literal int fora da faixa: %s' % v)
        return '((int32_t)0x%Xu)' % val, 'int'
    return s if not (len(s) > 1 and s.startswith('0') and not is_hex) else str(val), 'int'


# ---------------------------------------------------------------------------
# Informacao de classes externas (campos), lida dos .java originais
# ---------------------------------------------------------------------------
def load_ext_fields(java_dir):
    fields = {}
    for cls, fname in (('TCB', 'TCB.java'), ('ObjReq', 'ObjReq.java'), ('GlobalWork', 'GlobalWork.java'),
                       ('GameData', 'GameData.java'), ('KeyData', 'KeyData.java')):
        src = open(os.path.join(java_dir, fname), encoding='utf-8', errors='replace').read()
        t = javalang.parse.parse(src)
        for typ in t.types:
            for f in typ.fields:
                for d in f.declarators:
                    jt = jt_name(f.type) + '[]' * len(d.dimensions or [])
                    fields[(cls, d.name)] = jt
            for inner in typ.body:
                if isinstance(inner, T.ClassDeclaration) and inner.name == 'SpriteData':
                    for f in inner.fields:
                        for d in f.declarators:
                            fields[('SpriteData', d.name)] = jt_name(f.type)
    for (cls, name), n in api_map.FIXED_ARRAYS.items():
        if (cls, name) in fields:
            fields[(cls, name)] = fields[(cls, name)] + '@%d' % n
    return fields


# ---------------------------------------------------------------------------
# Modelo da classe traduzida
# ---------------------------------------------------------------------------
class ClassModel:
    def __init__(self, node, cname, outer=None):
        self.node = node
        self.name = node.name
        self.cname = cname
        self.outer = outer
        self.fields = {}     # nome -> (jt, static, declarator, field_node)
        self.methods = {}    # nome -> MethodDeclaration
        for f in node.fields:
            static = 'static' in f.modifiers
            for d in f.declarators:
                jt = jt_name(f.type) + '[]' * len(d.dimensions or [])
                self.fields[d.name] = (jt, static, d, f)
        for m in node.methods:
            if m.name in self.methods:
                raise TrError('sobrecarga nao suportada: %s.%s' % (self.name, m.name))
            self.methods[m.name] = m
        self.ctor = node.constructors[0] if node.constructors else None

    def field_c(self, name, self_expr='self'):
        jt, static, _, _ = self.fields[name]
        if static:
            return '%s_%s' % ('TCBM' if self.outer is None else self.cname, cid(name))
        return '%s->%s' % (self_expr, cid(name))


HEX_DECODERS = {
    '$d2j$hex$83b9c161$decode_S': ('short', 2),
    '$d2j$hex$83b9c161$decode_I': ('int', 4),
    '$d2j$hex$83b9c161$decode_J': ('long', 8),
    '$d2j$hex$83b9c161$decode_B': ('byte', 1),
}


# ---------------------------------------------------------------------------
# Tradutor
# ---------------------------------------------------------------------------
class Translator:
    def __init__(self, java_path, overrides_dir):
        self.src = open(java_path, encoding='utf-8').read()
        self.tree = javalang.parse.parse(self.src)
        top = self.tree.types[0]
        self.main = ClassModel(top, 'TCBManajer')
        inner = [b for b in top.body if isinstance(b, T.ClassDeclaration)]
        self.inner = {c.name: ClassModel(c, c.name, outer=self.main) for c in inner}
        self.ext_fields = load_ext_fields(os.path.dirname(java_path))
        self.errors = []
        self.warnings = []
        self.consts = []          # tabelas hex decodificadas
        self.overrides = {}
        if os.path.isdir(overrides_dir):
            for fn in sorted(os.listdir(overrides_dir)):
                if fn.endswith('.c'):
                    self.overrides[fn[:-2]] = open(os.path.join(overrides_dir, fn), encoding='utf-8').read()
        self.report = {'sleep': [], 'alloc': [], 'try': 0, 'concat': []}
        self.patch_hits = {}

    # ---- erros ----
    def err(self, node, msg):
        self.errors.append('linha %d: %s' % (line_of(node), msg))

    # ---- contexto por metodo ----
    def begin_method(self, cls, ret_jt, params):
        self.cls = cls
        self.ret_jt = ret_jt
        self.scopes = [dict(params)]
        self.frames = []          # ('loop'|'switch'|'block'|'try', label, extra)
        self.try_seq = 0
        self.label_seq = 0
        self.try_depth = 0
        self.cur_method = None
        self.volatile = False        # metodo com try: locais volatile (sobrevivem ao longjmp)

    def push_scope(self):
        self.scopes.append({})

    def pop_scope(self):
        self.scopes.pop()

    def vtype(self, jt):
        """Tipo C de variavel local; volatile em metodos com try (valor apos longjmp)."""
        return ctype(jt) + (' volatile' if self.volatile else '')

    def declare(self, name, jt):
        self.scopes[-1][name] = jt

    def lookup_local(self, name):
        for s in reversed(self.scopes):
            if name in s:
                return s[name]
        return None

    # ---- acesso checado ----
    def idx(self, arr, arr_jt, i):
        n = fixed_len(arr_jt)
        if self.try_depth > 0:
            return ('JATN(%s, %s, %d)' % (arr, i, n)) if n else ('JAT(%s, %s)' % (arr, i))
        return ('JAXN(%s, %s, %d)' % (arr, i, n)) if n else ('JAX(%s, %s)' % (arr, i))

    def nn(self, p):
        if p == 'self':           # this nunca e nulo
            return p
        return ('JNN(%s)' if self.try_depth > 0 else 'JNX(%s)') % p

    # ------------------------------------------------------------------
    # Expressoes: retornam (codigo C, tipo java)
    # ------------------------------------------------------------------
    def expr(self, e):
        try:
            code, jt = self._expr(e)
        except TrError as ex:
            self.err(e, str(ex))
            return '0 /*ERRO*/', 'int'
        return self.apply_ops(e, code, jt)

    def apply_ops(self, e, code, jt):
        pre = list(getattr(e, 'prefix_operators', None) or [])
        post = list(getattr(e, 'postfix_operators', None) or [])
        for op in post:
            code = '(%s%s)' % (code, op)
        for op in reversed(pre):
            if op in ('++', '--'):
                code = '(%s%s)' % (op, code)
            elif op == '!':
                code = '(!%s)' % code
                jt = 'boolean'
            elif op == '~':
                code = '(~%s)' % code
                jt = promote(jt, 'int')
            elif op in ('-', '+'):
                code = '(%s%s)' % (op, code)
                jt = promote(jt, 'int')
            else:
                raise TrError('operador prefixo %s' % op)
        return code, jt

    def _expr(self, e):
        if isinstance(e, Parenthesized):
            c, jt = self.expr(e.expression)
            return self.chain('(%s)' % c, jt, e.selectors or [], e)
        if isinstance(e, T.Literal):
            c, jt = literal(e.value, e)
            return self.chain(c, jt, e.selectors or [], e)
        if isinstance(e, T.MemberReference):
            return self.member_ref(e)
        if isinstance(e, T.MethodInvocation):
            return self.method_inv(e)
        if isinstance(e, T.This):
            return self.chain('self', self.cls.name, e.selectors or [], e)
        if isinstance(e, T.BinaryOperation):
            return self.binop(e)
        if isinstance(e, T.Assignment):
            return self.assignment(e)
        if isinstance(e, T.Cast):
            return self.cast(e)
        if isinstance(e, T.TernaryExpression):
            c, _ = self.expr(e.condition)
            a, ja = self.expr(e.if_true)
            b, jb = self.expr(e.if_false)
            jt = promote(ja, jb) if numeric_rank(ja) and numeric_rank(jb) else (ja if ja != 'null' else jb)
            return '(%s ? %s : %s)' % (c, a, b), jt
        if isinstance(e, T.ArrayCreator):
            return self.array_creator(e)
        if isinstance(e, T.ClassCreator):
            return self.class_creator(e)
        raise TrError('expressao nao suportada: %s' % type(e).__name__)

    # ---- nomes e campos ----
    def resolve_name(self, name, node):
        jt = self.lookup_local(name)
        if jt is not None:
            return cid(name), jt
        cls = self.cls
        if name in cls.fields:
            return cls.field_c(name), cls.fields[name][0]
        if cls.outer is not None and name in cls.outer.fields:
            jt, static, _, _ = cls.outer.fields[name]
            if static:
                return cls.outer.field_c(name), jt
            return cls.outer.field_c(name, 'self->this_S_0'), jt
        return None, None

    def field_access(self, obj, jt, name, node):
        b = base_jt(jt)
        if b.endswith('[]') and name == 'length':
            n = fixed_len(jt)
            return (str(n) if n else 'JLEN(%s)' % obj), 'int'
        if b.startswith('CLASS:') and (b[6:], name) in api_map.EXT_STATIC_FIELDS:
            return api_map.EXT_STATIC_FIELDS[(b[6:], name)]
        if (b, name) in api_map.EXT_FIELDS:
            tpl, fjt = api_map.EXT_FIELDS[(b, name)]
            return tpl.format(obj=obj), fjt
        if b == self.main.name and name in self.main.fields:
            return self.main.field_c(name, self.nn(obj)), self.main.fields[name][0]
        if b in self.inner and name in self.inner[b].fields:
            return self.inner[b].field_c(name, self.nn(obj)), self.inner[b].fields[name][0]
        if (b, name) in self.ext_fields:
            fjt = self.ext_fields[(b, name)]
            return '%s->%s' % (self.nn(obj), cid(name)), fjt
        raise TrError('campo desconhecido %s.%s' % (b, name))

    def member_ref(self, e):
        q = e.qualifier or ''
        if q:
            code, jt = self.qualifier(q, e)
            code, jt = self.field_access(code, jt, e.member, e)
        else:
            code, jt = self.resolve_name(e.member, e)
            if code is None:
                raise TrError('nome desconhecido: %s' % e.member)
        return self.chain(code, jt, e.selectors or [], e)

    def qualifier(self, q, node):
        parts = q.split('.')
        first = parts[0]
        code, jt = self.resolve_name(first, node)
        if code is None:
            if first == self.main.name:
                code, jt = 'TCBM_CLASS', 'TCBManajer@class'
            else:
                code, jt = first, 'CLASS:' + first
        for p in parts[1:]:
            if jt == 'TCBManajer@class':
                if p not in self.main.fields or not self.main.fields[p][1]:
                    raise TrError('campo estatico desconhecido TCBManajer.%s' % p)
                code, jt = self.main.field_c(p), self.main.fields[p][0]
                continue
            code, jt = self.field_access(code, jt, p, node)
        return code, jt

    def chain(self, code, jt, selectors, node):
        for s in selectors:
            if isinstance(s, T.ArraySelector):
                i, ijt = self.expr(s.index)
                code, jt = self.idx(code, jt, i), elem_jt(jt)
            elif isinstance(s, T.MemberReference):
                code, jt = self.field_access(code, jt, s.member, s)
                code, jt = self.chain(code, jt, s.selectors or [], s) if s.selectors else (code, jt)
                code, jt = self.apply_ops(s, code, jt)
            elif isinstance(s, T.MethodInvocation):
                code, jt = self.call_on(code, jt, s)
                code, jt = self.chain(code, jt, s.selectors or [], s) if s.selectors else (code, jt)
            else:
                raise TrError('seletor nao suportado: %s' % type(s).__name__)
        return code, jt

    # ---- chamadas ----
    def args(self, arguments):
        return [self.expr(a) for a in (arguments or [])]

    def method_inv(self, e):
        q = e.qualifier or ''
        m = e.member
        if m in HEX_DECODERS:
            return self.chain(self.hex_table(e), HEX_DECODERS[m][0] + '[]', e.selectors or [], e)
        if not q:
            code, jt = self.own_call(self.cls, 'self', m, e)
            return self.chain(code, jt, e.selectors or [], e)
        first = q.split('.')[0]
        local_code, _ = self.resolve_name(first, e)
        if local_code is None and '.' not in q and (q, m, len(e.arguments or [])) in api_map.STATIC:
            code, jt = self.static_call(q, m, e)
            return self.chain(code, jt, e.selectors or [], e)
        if q == self.main.name and m in self.main.methods:
            code, jt = self.own_call(self.main, 'self', m, e)
            return self.chain(code, jt, e.selectors or [], e)
        obj, ojt = self.qualifier(q, e)
        code, jt = self.call_on(obj, ojt, e)
        return self.chain(code, jt, e.selectors or [], e)

    def static_call(self, cls, m, e):
        a = self.args(e.arguments)
        if (cls, m) == ('String', 'valueOf') and len(a) == 1 and base_jt(a[0][1]) == 'String':
            return a[0][0], 'String'
        tpl, rjt = api_map.STATIC[(cls, m, len(a))]
        if rjt is None:
            rjt = a[0][1] if a else 'int'
        if (cls, m) == ('Thread', 'sleep'):
            self.report['sleep'].append('%s (linha %d)' % (self.cur_method, line_of(e)))
        return tpl.format(*[c for c, _ in a]), rjt

    def own_call(self, cls, self_expr, m, e):
        model = cls
        if m not in model.methods and cls.outer is not None and m in cls.outer.methods:
            model, self_expr = cls.outer, 'self->this_S_0'
        if m not in model.methods:
            raise TrError('metodo desconhecido: %s' % m)
        md = model.methods[m]
        a = self.args(e.arguments)
        if len(a) != len(md.parameters):
            raise TrError('aridade errada em %s' % m)
        args = []
        for (c, ajt), p in zip(a, md.parameters):
            args.append(c)
        fn = '%s_%s' % (model.cname, cid(m))
        if 'static' in md.modifiers:
            return '%s(%s)' % (fn, ', '.join(args)), jt_name(md.return_type)
        return '%s(%s)' % (fn, ', '.join([self_expr] + args)), jt_name(md.return_type)

    def call_on(self, obj, ojt, s):
        b = base_jt(ojt)
        m = s.member
        if b == self.main.name or b in self.inner:
            model = self.main if b == self.main.name else self.inner[b]
            code, jt = self.own_call(model, obj, m, s)
            return code, jt
        if b.startswith('CLASS:'):
            cls = b[6:]
            if (cls, m, len(s.arguments or [])) in api_map.STATIC:
                return self.static_call(cls, m, s)
            raise TrError('chamada estatica desconhecida %s.%s/%d' % (cls, m, len(s.arguments or [])))
        a = self.args(s.arguments)
        key = (b, m, len(a))
        if key not in api_map.METHODS:
            raise TrError('metodo externo desconhecido %s.%s/%d' % key)
        tpl, rjt = api_map.METHODS[key]
        if b == 'String' and m == 'split':
            self.report['alloc'].append('%s: split (linha %d)' % (self.cur_method, line_of(s)))
        return tpl.format(*[c for c, _ in a], obj=self.nn(obj) if '{obj}' in tpl else obj), rjt

    # ---- tabelas hex do d2j ----
    def hex_table(self, e):
        m = e.member
        if len(e.arguments) != 1 or not isinstance(e.arguments[0], T.Literal):
            raise TrError('decode hex sem literal')
        jt, size = HEX_DECODERS[m]
        hexs = e.arguments[0].value[1:-1]
        data = bytes.fromhex(hexs)
        n = len(data) // size
        vals = [int.from_bytes(data[i * size:(i + 1) * size], 'little', signed=True) for i in range(n)]
        name = 'tcbm_hex_%d' % len(self.consts)
        self.consts.append((name, ctype(jt), vals))
        return 'jarr_from(sizeof(%s), %d, %s)' % (ctype(jt), n, name)

    # ---- operadores ----
    def binop(self, e):
        op = e.operator
        l, lt = self.expr(e.operandl)
        r, rt = self.expr(e.operandr)
        bl, br = base_jt(lt), base_jt(rt)
        if op in ('&&', '||'):
            return '(%s %s %s)' % (l, op, r), 'boolean'
        if op == '+' and (bl == 'String' or br == 'String'):
            self.report['concat'].append('%s (linha %d)' % (self.cur_method, line_of(e)))
            return 'JStr_concat(%s, %s)' % (self.to_str(l, bl), self.to_str(r, br)), 'String'
        if op in ('==', '!=', '<', '>', '<=', '>='):
            return '(%s %s %s)' % (l, op, r), 'boolean'
        if op in ('<<', '>>', '>>>'):
            jt = 'long' if bl == 'long' else 'int'
            fn = {'<<': 'JSHL', '>>': 'JSHR', '>>>': 'JUSHR'}[op] + ('64' if jt == 'long' else '32')
            return '%s(%s, %s)' % (fn, l, r), jt
        if bl == 'boolean' and br == 'boolean' and op in ('&', '|', '^'):
            return '(%s %s %s)' % (l, op, r), 'boolean'
        jt = promote(lt, rt)
        if op in ('/', '%') and jt in ('int', 'long') and re.fullmatch(r'[1-9][0-9]*', r):
            return '(%s %s %s)' % (l, op, r), jt     # divisor constante > 0: sem zero nem INT_MIN/-1
        if op in ('/', '%') and jt in ('int', 'long'):
            fn = ('JDIV' if op == '/' else 'JMOD') + ('64' if jt == 'long' else '32')
            return '%s(%s, %s)' % (fn, l, r), jt
        if op in ('+', '-', '*', '/', '%', '&', '|', '^'):
            return '(%s %s %s)' % (l, op, r), jt
        raise TrError('operador binario %s' % op)

    def to_str(self, code, jt):
        if jt == 'String':
            return code
        if jt in ('int', 'short', 'byte', 'long'):
            return 'JStr_fromLong(%s)' % code
        if jt == 'char':
            return 'JStr_fromChar(%s)' % code
        if jt == 'boolean':
            return '((%s) ? "true" : "false")' % code
        if jt in ('float', 'double'):
            return 'JStr_fromDouble(%s)' % code
        if jt == 'null':
            return '"null"'
        raise TrError('concatenacao com tipo %s' % jt)

    def assignment(self, e):
        lhs, lt = self.expr(e.expressionl)
        rhs, rt = self.expr(e.value)
        op = e.type
        bl = base_jt(lt)
        if op == '=':
            if bl in INTEGRAL and base_jt(rt) in ('float', 'double'):
                rhs = self.f2i(rhs, bl)
            return '(%s = %s)' % (lhs, rhs), lt
        bop = op[:-1]
        if bop == '+' and bl == 'String':
            return '(%s = JStr_concat(%s, %s))' % (lhs, lhs, self.to_str(rhs, base_jt(rt))), lt
        if bop in ('<<', '>>', '>>>', '/', '%') or (bl in INTEGRAL and base_jt(rt) in ('float', 'double')):
            fake = T.BinaryOperation(operator=bop, operandl=e.expressionl, operandr=e.value)
            v, vjt = self.binop(fake)
            if bl in INTEGRAL and base_jt(vjt) in ('float', 'double'):
                v = self.f2i(v, bl)
            return '(%s = %s)' % (lhs, v), lt
        return '(%s %s %s)' % (lhs, op, rhs), lt

    def f2i(self, code, target):
        if target == 'long':
            return 'JF2L(%s)' % code
        if target == 'int':
            return 'JF2I(%s)' % code
        return '((%s)JF2I(%s))' % (ctype(target), code)

    def cast(self, e):
        target = jt_name(e.type)
        c, jt = self.expr(e.expression)
        bt = base_jt(jt)
        if target in INTEGRAL and bt in ('float', 'double'):
            return self.f2i(c, target), target
        if target in PRIMS:
            return '((%s)%s)' % (ctype(target), c), target
        return c, target        # cast de referencia: nada a fazer

    def array_creator(self, e):
        jt = jt_name(e.type)
        dims = e.dimensions or []
        if e.initializer is not None:
            return self.array_init(e.initializer, jt + '[]' * len(dims))
        sized = [d for d in dims if d is not None]
        full = jt + '[]' * len(dims)
        self.report['alloc'].append('%s: new %s (linha %d)' % (self.cur_method, full, line_of(e)))
        if len(sized) == 1:
            n, _ = self.expr(sized[0])
            return 'JNEW(%s, %s)' % (ctype(full[:-2]), n), full
        if len(sized) == 2 and len(dims) == 2:
            a, _ = self.expr(sized[0])
            b, _ = self.expr(sized[1])
            return '((%s)jarr_new2(sizeof(%s), %s, %s))' % (ctype(full), ctype(jt), a, b), full
        raise TrError('array com %d dimensoes' % len(dims))

    def array_init(self, init, jt):
        et = elem_jt(jt)
        vals = []
        for v in init.initializers:
            if isinstance(v, T.ArrayInitializer):
                c, _ = self.array_init(v, et)
            else:
                c, _ = self.expr(v)
            vals.append(c)
        if not vals:
            return 'JNEW(%s, 0)' % ctype(et), jt
        return 'jarr_from(sizeof(%s), %d, (const %s[]){%s})' % (ctype(et), len(vals), ctype(et), ', '.join(vals)), jt

    def class_creator(self, e):
        name = jt_name(e.type)
        a = self.args(e.arguments)
        if name in self.inner:
            return '%s_new(self)' % name, name
        key = (name, len(a))
        if key not in api_map.NEW:
            raise TrError('new %s/%d sem mapeamento' % key)
        tpl, jt = api_map.NEW[key]
        self.report['alloc'].append('%s: new %s (linha %d)' % (self.cur_method, name, line_of(e)))
        return self.chain(tpl.format(*[c for c, _ in a]), jt, e.selectors or [], e)

    # ------------------------------------------------------------------
    # Comandos
    # ------------------------------------------------------------------
    def stmt(self, s, out, ind):
        ln = line_of(s)
        if ln and not isinstance(s, (T.BlockStatement,)):
            out.append('%s/* J%d */' % (ind, ln))
        try:
            self._stmt(s, out, ind)
        except TrError as ex:
            self.err(s, str(ex))
            out.append(ind + '/* ERRO */')

    def emit_cond(self, c):
        c = c.strip()
        if c.startswith('(') and c.endswith(')') and self._balanced(c[1:-1]):
            return c
        return '(%s)' % c

    @staticmethod
    def _balanced(s):
        d = 0
        for ch in s:
            d += ch == '('
            d -= ch == ')'
            if d < 0:
                return False
        return d == 0

    def body(self, s, out, ind):
        """Corpo de if/while/for sempre entre chaves."""
        if isinstance(s, T.BlockStatement) and not s.label:
            self.push_scope()
            for x in s.statements:
                self.stmt(x, out, ind + '    ')
            self.pop_scope()
        else:
            self.push_scope()
            self.stmt(s, out, ind + '    ')
            self.pop_scope()

    def new_label(self, base):
        self.label_seq += 1
        return 'L%d_%s' % (self.label_seq, base)

    def exits(self, target_index):
        """Linhas JTRY_POP para sair de todos os try entre o topo e o frame alvo."""
        pops = []
        for f in reversed(self.frames[target_index + 1:]):
            if f[0] == 'try':
                pops.append('JTRY_POP(%s);' % f[2])
        return pops

    def _stmt(self, s, out, ind):
        label = getattr(s, 'label', None)
        if isinstance(s, T.LocalVariableDeclaration):
            jt0 = jt_name(s.type)
            for d in s.declarators:
                jt = jt0 + '[]' * len(d.dimensions or [])
                init = ''
                if d.initializer is not None:
                    if isinstance(d.initializer, T.ArrayInitializer):
                        c, _ = self.array_init(d.initializer, jt)
                    else:
                        c, ijt = self.expr(d.initializer)
                        if base_jt(jt) in INTEGRAL and base_jt(ijt) in ('float', 'double'):
                            c = self.f2i(c, base_jt(jt))
                    init = ' = ' + c
                self.declare(d.name, jt)
                out.append('%s%s %s%s;' % (ind, self.vtype(jt), cid(d.name), init))
            return
        if isinstance(s, T.StatementExpression):
            e = s.expression
            # (new Thread(this)).start() dentro do AutoCardTask -> execucao sincrona
            if self.is_thread_start(e):
                out.append(ind + '%s_run(self);   /* era new Thread(this).start() */' % self.cls.cname)
                return
            c, _ = self.expr(e)
            if c.startswith('(') and c.endswith(')') and self._balanced(c[1:-1]):
                c = c[1:-1]
            if isinstance(e, T.MethodInvocation) and not c.startswith('TCBManajer_') and not c.startswith('AutoCardTask_'):
                c = '(void)' + c          # ex.: "Math.abs(x);" solto no decompilado
            out.append(ind + c + ';')
            return
        if isinstance(s, T.BlockStatement):
            if label:
                lb = self.new_label(label)
                self.frames.append(('block', label, lb))
                out.append(ind + '{')
                self.push_scope()
                for x in s.statements:
                    self.stmt(x, out, ind + '    ')
                self.pop_scope()
                out.append(ind + '}')
                out.append(ind + '%s_brk: ;' % lb)
                self.frames.pop()
                return
            out.append(ind + '{')
            self.push_scope()
            for x in s.statements:
                self.stmt(x, out, ind + '    ')
            self.pop_scope()
            out.append(ind + '}')
            return
        if isinstance(s, T.IfStatement):
            c, _ = self.expr(s.condition)
            out.append(ind + 'if %s {' % self.emit_cond(c))
            self.body(s.then_statement, out, ind)
            st = s.else_statement
            while st is not None:
                if isinstance(st, T.IfStatement) and not getattr(st, 'label', None):
                    c, _ = self.expr(st.condition)
                    out.append(ind + '} else if %s {' % self.emit_cond(c))
                    self.body(st.then_statement, out, ind)
                    st = st.else_statement
                else:
                    out.append(ind + '} else {')
                    self.body(st, out, ind)
                    st = None
            out.append(ind + '}')
            return
        if isinstance(s, (T.WhileStatement, T.DoStatement, T.ForStatement)):
            self.loop(s, out, ind, label)
            return
        if isinstance(s, T.SwitchStatement):
            self.switch(s, out, ind, label)
            return
        if isinstance(s, T.BreakStatement):
            out.extend(ind + x for x in self.jump(s, 'break'))
            return
        if isinstance(s, T.ContinueStatement):
            out.extend(ind + x for x in self.jump(s, 'continue'))
            return
        if isinstance(s, T.ReturnStatement):
            pops = self.exits(-1)
            if s.expression is not None:
                c, jt = self.expr(s.expression)
                if base_jt(self.ret_jt) in INTEGRAL and base_jt(jt) in ('float', 'double'):
                    c = self.f2i(c, base_jt(self.ret_jt))
                if pops:
                    out.append(ind + '{ %s _rv = %s; %s return _rv; }' % (ctype(self.ret_jt), c, ' '.join(pops)))
                else:
                    out.append(ind + 'return %s;' % c)
            else:
                out.append(ind + ' '.join(pops + ['return;']))
            return
        if isinstance(s, T.ThrowStatement):
            out.append(ind + 'jthrow("throw no TCBManajer");')
            return
        if isinstance(s, T.TryStatement):
            self.try_stmt(s, out, ind)
            return
        if type(s) is T.Statement:      # ';' vazio
            out.append(ind + ';')
            return
        raise TrError('comando nao suportado: %s' % type(s).__name__)

    def is_thread_start(self, e):
        if not isinstance(e, Parenthesized):
            return False
        sel = e.selectors or []
        inner = e.expression
        return (isinstance(inner, T.ClassCreator) and jt_name(inner.type) == 'Thread' and len(sel) == 1
                and isinstance(sel[0], T.MethodInvocation) and sel[0].member == 'start')

    def jump(self, s, kind):
        target = s.goto
        for i in range(len(self.frames) - 1, -1, -1):
            f = self.frames[i]
            if target is None:
                if kind == 'break' and f[0] in ('loop', 'switch'):
                    break
                if kind == 'continue' and f[0] == 'loop':
                    break
            elif f[1] == target:
                break
        else:
            raise TrError('%s sem alvo (%s)' % (kind, target))
        pops = self.exits(i)
        f = self.frames[i]
        if target is None and not pops:
            return [kind + ';']
        if kind == 'break':
            if f[0] == 'block' or f[0] == 'switch' or f[0] == 'loop':
                lb = f[2]
                if target is None and f[0] in ('loop', 'switch') and not self.inner_breakable(i):
                    return pops + ['break;']
                return pops + ['goto %s_brk;' % lb]
        lb = f[2]
        if target is None and not self.inner_loop(i):
            return pops + ['continue;']
        return pops + ['goto %s_cont;' % lb]

    def inner_breakable(self, i):
        return any(f[0] in ('loop', 'switch') for f in self.frames[i + 1:])

    def inner_loop(self, i):
        return any(f[0] == 'loop' for f in self.frames[i + 1:])

    def loop(self, s, out, ind, label):
        lb = self.new_label(label or 'loop')
        self.frames.append(('loop', label, lb))
        self.push_scope()
        if isinstance(s, T.WhileStatement):
            c, _ = self.expr(s.condition)
            out.append(ind + 'while %s {' % self.emit_cond(c))
            self.body(s.body, out, ind)
            out.append(ind + '    %s_cont: ;' % lb)
            out.append(ind + '}')
        elif isinstance(s, T.DoStatement):
            out.append(ind + 'do {')
            self.body(s.body, out, ind)
            out.append(ind + '    %s_cont: ;' % lb)
            c, _ = self.expr(s.condition)
            out.append(ind + '} while %s;' % self.emit_cond(c))
        else:
            ctl = s.control
            if isinstance(ctl, T.EnhancedForControl):
                raise TrError('for-each nao suportado')
            init = ''
            if isinstance(ctl.init, T.VariableDeclaration):
                jt0 = jt_name(ctl.init.type)
                decls = []
                for d in ctl.init.declarators:
                    c, _ = self.expr(d.initializer) if d.initializer is not None else ('', None)
                    self.declare(d.name, jt0)
                    decls.append('%s%s' % (cid(d.name), (' = ' + c) if c else ''))
                init = '%s %s' % (self.vtype(jt0), ', '.join(decls))
            elif ctl.init:
                inits = ctl.init if isinstance(ctl.init, list) else [ctl.init]
                init = ', '.join(self.strip_paren(self.expr(x)[0]) for x in inits)
            cond = self.strip_paren(self.expr(ctl.condition)[0]) if ctl.condition is not None else ''
            upd = ', '.join(self.strip_paren(self.expr(x)[0]) for x in (ctl.update or []))
            out.append(ind + 'for (%s; %s; %s) {' % (init, cond, upd))
            self.body(s.body, out, ind)
            out.append(ind + '    %s_cont: ;' % lb)
            out.append(ind + '}')
        out.append(ind + '%s_brk: ;' % lb)
        self.pop_scope()
        self.frames.pop()

    def strip_paren(self, c):
        if c.startswith('(') and c.endswith(')') and self._balanced(c[1:-1]):
            return c[1:-1]
        return c

    def switch(self, s, out, ind, label):
        lb = self.new_label(label or 'sw')
        self.frames.append(('switch', label, lb))
        c, _ = self.expr(s.expression)
        out.append(ind + 'switch %s {' % self.emit_cond(c))
        self.push_scope()
        for cs in s.cases:
            labels = cs.case or []
            if not labels:
                out.append(ind + 'default: ;')
            patch = None
            for lab in labels:
                if isinstance(lab, str) and lab == 'default':
                    out.append(ind + 'default: ;')
                    continue
                v, _ = self.expr(lab)
                out.append(ind + 'case %s: ;' % v)
                key = (self.cur_method.split('.')[-1], int(v) if re.fullmatch(r'-?\d+', v) else v)
                if key in patches.PATCHES:
                    patch = key
            if patch is not None:
                why, code = patches.PATCHES[patch]
                self.patch_hits[patch] = self.patch_hits.get(patch, 0) + 1
                out.append(ind + '    /* PATCH (tools/tcbm2c/patches.py): %s */' % why)
                out.extend(ind + '    ' + l for l in code.split('\n'))
                continue
            for x in cs.statements:
                self.stmt(x, out, ind + '    ')
        self.pop_scope()
        out.append(ind + '}')
        out.append(ind + '%s_brk: ;' % lb)
        self.frames.pop()

    def try_stmt(self, s, out, ind):
        if s.resources:
            raise TrError('try-with-resources')
        self.report['try'] += 1
        self.try_seq += 1
        tv = '_jt%d' % self.try_seq
        self.frames.append(('try', None, tv))
        out.append(ind + 'JTRY_BEGIN(%s)' % tv)
        self.try_depth += 1
        self.push_scope()
        for x in s.block:
            self.stmt(x, out, ind + '    ')
        self.pop_scope()
        self.try_depth -= 1
        self.frames.pop()
        out.append(ind + 'JTRY_CATCH(%s)' % tv)
        if s.catches:
            if len(s.catches) > 1:
                raise TrError('varios catch')
            cc = s.catches[0]
            self.push_scope()
            self.declare(cc.parameter.name, 'Exception')
            out.append(ind + '    (void)0; /* catch %s */' % '|'.join(cc.parameter.types))
            for x in cc.block:
                self.stmt(x, out, ind + '    ')
            self.pop_scope()
        out.append(ind + 'JTRY_END(%s)' % tv)
        if s.finally_block:
            raise TrError('finally nao suportado')

    # ------------------------------------------------------------------
    # Metodos e saida
    # ------------------------------------------------------------------
    def method(self, cls, md):
        name = '%s_%s' % (cls.cname, cid(md.name))
        ret = jt_name(md.return_type)
        params = [(p.name, jt_name(p.type) + '[]' * len(getattr(p, 'dimensions', []) or [])) for p in md.parameters]
        static = 'static' in md.modifiers
        cparams = ([] if static else ['%s *self' % cls.cname]) + ['%s %s' % (ctype(jt), cid(n)) for n, jt in params]
        sig = '%s %s(%s)' % (ctype(ret), name, ', '.join(cparams) or 'void')
        key = name
        if key in self.overrides:
            return sig, self.overrides[key].rstrip() + '\n'
        self.begin_method(cls, ret, params)
        self.cur_method = '%s.%s' % (cls.name, md.name)
        self.volatile = any(True for _ in md.filter(T.TryStatement))
        dsig = sig
        if self.volatile:      # parametros tambem sao locais (qualificador nao muda o prototipo)
            vparams = ([] if static else ['%s *self' % cls.cname]) + \
                      ['%s volatile %s' % (ctype(jt), cid(n)) for n, jt in params]
            dsig = '%s %s(%s)' % (ctype(ret), name, ', '.join(vparams) or 'void')
        out = [dsig + ' {']
        if not static:
            out.append('    (void)self;')
        for x in md.body or []:
            self.stmt(x, out, '    ')
        out.append('}')
        return sig, self.drop_unused_labels(out)

    @staticmethod
    def drop_unused_labels(lines):
        text = '\n'.join(lines)
        used = set(re.findall(r'goto (L\d+_\w+);', text))
        keep = [l for l in lines if not (re.match(r'^\s*(L\d+_\w+): ;$', l) and re.match(r'^\s*(L\d+_\w+)', l).group(1) not in used)]
        return '\n'.join(keep) + '\n'

    def ctor(self, cls):
        """Construtor: inicializadores de campos de instancia + corpo do construtor Java."""
        name = '%s_ctor' % cls.cname
        params = []
        if cls.ctor is not None:
            params = [(p.name, jt_name(p.type)) for p in cls.ctor.parameters]
        cparams = ['%s *self' % cls.cname] + ['%s %s' % (ctype(jt), cid(n)) for n, jt in params]
        sig = 'void %s(%s)' % (name, ', '.join(cparams))
        if name in self.overrides:
            return sig, self.overrides[name].rstrip() + '\n'
        self.begin_method(cls, 'void', params)
        self.cur_method = '%s.<init>' % cls.name
        self.volatile = cls.ctor is not None and any(True for _ in cls.ctor.filter(T.TryStatement))
        out = [sig + ' {']
        for fname, (jt, static, d, _) in cls.fields.items():
            if static or d.initializer is None:
                continue
            c = self.init_value(d.initializer, jt)
            out.append('    self->%s = %s;' % (cid(fname), c))
        if cls.ctor is not None:
            for x in cls.ctor.body or []:
                self.stmt(x, out, '    ')
        out.append('}')
        return sig, '\n'.join(out) + '\n'

    def init_value(self, init, jt):
        if isinstance(init, T.ArrayInitializer):
            return self.array_init(init, jt)[0]
        c, ijt = self.expr(init)
        if base_jt(jt) in INTEGRAL and base_jt(ijt) in ('float', 'double'):
            c = self.f2i(c, base_jt(jt))
        return c

    def clinit(self):
        self.begin_method(self.main, 'void', [])
        self.cur_method = 'TCBManajer.<clinit>'
        out = ['void TCBManajer_clinit(void) {']
        for fname, (jt, static, d, _) in self.main.fields.items():
            if not static or d.initializer is None:
                continue
            out.append('    %s = %s;' % (self.main.field_c(fname), self.init_value(d.initializer, jt)))
        out.append('}')
        return '\n'.join(out) + '\n'

    def generate(self):
        funcs, protos = [], []
        classes = [self.main] + list(self.inner.values())
        for cls in classes:
            sig, code = self.ctor(cls)
            protos.append(sig + ';')
            funcs.append(code)
            for mname, md in cls.methods.items():
                if mname in HEX_DECODERS:
                    continue
                sig, code = self.method(cls, md)
                protos.append(sig + ';')
                funcs.append(code)
        clinit = self.clinit()
        return classes, protos, funcs, clinit

    def struct_def(self, cls):
        lines = ['struct %s {' % cls.cname]
        if cls.outer is not None:
            lines.append('    TCBManajer *this_S_0;')
        for fname, (jt, static, _, _) in cls.fields.items():
            if static or fname == 'this$0':
                continue
            lines.append('    %s %s;' % (ctype(jt), cid(fname)))
        lines.append('};')
        return '\n'.join(lines)

    def write(self, outdir, check_patches=True):
        classes, protos, funcs, clinit = self.generate()
        if check_patches:
            for key in patches.PATCHES:
                n = self.patch_hits.get(key, 0)
                if n != 1:
                    self.errors.append('patch %s casou %d vezes (precisa ser exatamente 1)' % (key, n))
        if self.errors:
            return False
        os.makedirs(outdir, exist_ok=True)
        hdr = ['/* tcbm_gen.h - GERADO por tools/tcbm2c/tcbm2c.py a partir de original/java/TCBManajer.java.',
               ' * Nao edite: corrija o tradutor (ou crie um override em tools/tcbm2c/overrides/). */',
               '#ifndef TCBM_GEN_H', '#define TCBM_GEN_H', '#include "tcbm_rt.h"', '']
        for cls in classes:
            hdr.append('typedef struct %s %s;' % (cls.cname, cls.cname))
        hdr.append('')
        for cls in classes:
            hdr.append(self.struct_def(cls))
            hdr.append('')
        for fname, (jt, static, _, _) in self.main.fields.items():
            if static:
                hdr.append('extern %s %s;' % (ctype(jt), self.main.field_c(fname)))
        for cls in self.inner.values():
            for fname, (jt, static, _, _) in cls.fields.items():
                if static:
                    hdr.append('extern %s %s;' % (ctype(jt), cls.field_c(fname)))
        hdr.append('')
        hdr.append('void TCBManajer_clinit(void);')
        hdr.extend(protos)
        for cls in self.inner.values():
            hdr.append('%s *%s_new(TCBManajer *outer);' % (cls.cname, cls.cname))
        hdr.append('#endif')
        src = ['/* tcbm_gen.c - GERADO por tools/tcbm2c/tcbm2c.py. Nao edite. */',
               '#include "tcbm_gen.h"',
               '/* Artefatos do codigo decompilado (variaveis atribuidas e nunca lidas, fall-through de',
               ' * switch que o Java tambem faz): nao sao erros de traducao. */',
               '#pragma GCC diagnostic ignored "-Wunused-variable"',
               '#pragma GCC diagnostic ignored "-Wunused-but-set-variable"',
               '#pragma GCC diagnostic ignored "-Wimplicit-fallthrough"',
               '/* Locais dos metodos com try sao volatile; o que sobra de -Wclobbered sao temporarios de',
               ' * funcoes inline (jarr_new etc.) que nao vivem alem do longjmp. */',
               '#pragma GCC diagnostic ignored "-Wclobbered"', '']
        for fname, (jt, static, _, _) in self.main.fields.items():
            if static:
                src.append('%s %s;' % (ctype(jt), self.main.field_c(fname)))
        for cls in self.inner.values():
            for fname, (jt, static, _, _) in cls.fields.items():
                if static:
                    src.append('%s %s;' % (ctype(jt), cls.field_c(fname)))
        src.append('')
        for name, ct, vals in self.consts:
            body = []
            for i in range(0, len(vals), 16):
                body.append('    ' + ', '.join(str(v) for v in vals[i:i + 16]) + ',')
            src.append('static const %s %s[%d] = {\n%s\n};' % (ct, name, len(vals), '\n'.join(body)))
        src.append('')
        for cls in self.inner.values():
            src.append('%s *%s_new(TCBManajer *outer) {' % (cls.cname, cls.cname))
            src.append('    %s *o = (%s *)calloc(1, sizeof(%s));' % (cls.cname, cls.cname, cls.cname))
            src.append('    o->this_S_0 = outer;')
            src.append('    %s_ctor(o%s);' % (cls.cname, ', outer' if cls.ctor and cls.ctor.parameters else ''))
            src.append('    return o;')
            src.append('}')
            src.append('')
        src.append(clinit)
        src.extend(funcs)
        with open(os.path.join(outdir, 'tcbm_gen.h'), 'w', encoding='utf-8') as f:
            f.write('\n'.join(hdr) + '\n')
        with open(os.path.join(outdir, 'tcbm_gen.c'), 'w', encoding='utf-8') as f:
            f.write('\n'.join(src) + '\n')
        return True


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--java', default=os.path.join(ROOT, 'original', 'java', 'TCBManajer.java'))
    ap.add_argument('--out', default=os.path.join(ROOT, 'src', 'game', 'tcbm'))
    ap.add_argument('--overrides', default=os.path.join(os.path.dirname(os.path.abspath(__file__)), 'overrides'))
    ap.add_argument('--report', default=None, help='grava relatorio (sleep, alocacoes, concatenacoes)')
    a = ap.parse_args()
    tr = Translator(a.java, a.overrides)
    ok = tr.write(a.out)
    if not ok:
        from collections import Counter
        kinds = Counter(re.sub(r'linha \d+: ', '', x) for x in tr.errors)
        print('%d erros de traducao (%d tipos):' % (len(tr.errors), len(kinds)))
        for k, v in kinds.most_common():
            print('  %5d  %s' % (v, k))
        print('primeiros:')
        for x in tr.errors[:15]:
            print('   ', x)
        sys.exit(1)
    rep = tr.report
    print('ok: %s (try: %d, Thread.sleep: %d, alocacoes: %d, concatenacoes: %d)' % (
        a.out, rep['try'], len(rep['sleep']), len(rep['alloc']), len(rep['concat'])))
    if a.report:
        with open(a.report, 'w', encoding='utf-8') as f:
            for k in ('sleep', 'alloc', 'concat'):
                f.write('== %s ==\n' % k)
                for x in rep[k]:
                    f.write('  %s\n' % x)


if __name__ == '__main__':
    main()
