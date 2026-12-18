"""Translate the project's position kernels for the independent CPU audit.

This is a narrow source adapter for the two accompanying GLSL files, not
a general GLSL compiler. Water displacement is included for floating leaves. Fail explicitly if an extraction boundary moves.
"""
from pathlib import Path
import re
import sys

out = Path(sys.argv[1])
shader = Path('final/assets/shaders')
plant = (shader/'plantVertex.glsl').read_text(encoding='utf-8')
scene = (shader/'westShape.glsl').read_text(encoding='utf-8')
inlet = (shader/'westWave.glsl').read_text(encoding='utf-8')
waves = (shader/'waterline.glsl').read_text(encoding='utf-8').replace('uniform ', '')
surface = scene[scene.index('vec3 waterline('):scene.index('#ifdef GARDEN\n#include "plantVertex.glsl"')]
if "value.x=clamp(value.x,-.042,.042);" not in waves:
    raise SystemExit("Water crest bound changed, update the near-plane test.")
for uniform in ('vec4 hull', 'float speed', 'vec4 ripples[8]', 'int rippleCount'):
    if uniform+';' not in waves:raise SystemExit(f'Water input changed: {uniform}')
    waves = waves.replace(uniform+';', uniform+'{};')
plant = plant[plant.index('vec3 botanicalTint'):]
plant = plant.replace('void plantVertex(', 'void mimicPlant(').replace('inout vec3 ', 'vec3& ')
body = scene[scene.index('void main()'):]
actors = body[body.index('    if(k==25){'):body.index('#endif\n    if(instanced)')]
instances = body[body.index('    if(instanced)'):body.index('#ifdef GARDEN\n    plantVertex')]
rotate = scene[scene.index('vec3 rotateBy('):scene.index('out vec3 coat;')].strip()
rotate = rotate.replace('vec3 rotateBy(', 'auto rotateBy=[&](') + ';'
for token in ('if(k==23)', 'if(k==27', 'if(k==19)', 'if(k==24'):
    if token not in actors:
        raise SystemExit('Actor position kernel is missing ' + token)

def cxx(s):
    # Preserve float arithmetic and implement GLSL vector subassignment.
    s = re.sub(r'(?<![\w.])(\d+\.\d*|\.\d+)(?![\w.])', r'\1f', s)
    def assign(m):
        v, letters, op, arg = m.groups()
        start = (v + '.' + letters + op) if op else ''
        return ('{auto tmp=' + start + '(' + arg + ');' + v + '.' + letters[0] +
                '=tmp.x;' + v + '.' + letters[1] + '=tmp.y;}')
    def swizzle(m):
        v, letters = m.groups()
        return f'vec{len(letters)}(' + ','.join(v + '.' + i for i in letters) + ')'
    s = re.sub(r'\b([pn])\.([xyzw]{2})\s*([+*\-/]?)=(?!=)([^;]+);', assign, s)
    s = re.sub(r'\b([a-zA-Z_]\w*)\.([xyzw]{2,3})\b', swizzle, s)
    for fn in ('cos','sin','abs','sign','sqrt','exp','floor','pow','mod','min','max','clamp','mix','fract','smoothstep','step'):
        s = re.sub(r'(?<![\w:])' + fn + r'\(', r'glm::' + fn + '(', s)
    s = s.replace('||form==43&&species==39','||(form==43&&species==39)')
    return s.replace('info.rgb','vec3(info)')

header = '''// Generated from current project GLSL by vertices.py.
namespace mimic {
using namespace glm;
struct Plant {
    float seconds,snow;
    vec4 season;
    vec3 wind;
    vec3 lakeViewer{},drift{};
    bool chart=false;
    vec4 climate{};
''' + cxx(inlet+waves+surface)
actor = '''
void mimicActor(vec3& p,vec3 normal,vec2 coord,vec3 col,float partID,int k,vec4 info,
                float seconds,vec3 wind,vec4 climate,vec4 base,vec4 rotate){
    vec2 skin(0,partID);
    // In the GL program the grain direction is a separate vertex input.
    // Boat heel transports it with the normal. Neither changes its position.
    vec3 coat=p,n=normal,fibre(0.f);
    const bool instanced=true;
''' + rotate + '\n' + actors + instances + '\n}\n'
(out/'deform.inl').write_text(header+cxx(plant)+'\n};\n'+cxx(actor)+'\n}\n',encoding='utf-8')
