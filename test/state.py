"""state_t of src/rules/rules.h, read from the header, for the tests."""
import ctypes as C
import os
import re

TOP = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
u8, u16, s8 = C.c_uint8, C.c_uint16, C.c_int8


def struct(name, text, known):
    body = re.search(r'typedef struct \{((?:(?!typedef).)*?)\} %s;' % name, text, re.S).group(1)
    body = re.sub(r'/\*.*?\*/', '', body, flags=re.S)
    fields = []
    for kind, names in re.findall(r'(\w+) ([^;]+);', body):
        for n in names.split(','):
            m = re.match(r'\s*(\w+)(?:\[([^\]]+)\])?', n)
            t = known[kind]
            fields.append((m[1], t * eval(m[2], dict(THINGS=5, SLOTS=4)) if m[2] else t))
    return type(name, (C.Structure,), {'_pack_': 1, '_layout_': 'ms', '_fields_': fields})


HEAD = open(os.path.join(TOP, 'src', 'rules', 'rules.h')).read()
KNOWN = {'uint8_t': u8, 'uint16_t': u16, 'int8_t': s8}
Thing = struct('thing_t', HEAD, KNOWN)
State = struct('state_t', HEAD, {**KNOWN, 'thing_t': Thing})
