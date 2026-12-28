"""Build Fish.blend/.json, FBX and icons. blender ... --python build_fish.py -- export | icons PART OF | look FILE [fast]"""
import sys,json
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).parent))
from studio import *
import fish as F
def gpu():
    p=bpy.context.preferences.addons['cycles'].preferences
    try:
        p.compute_device_type='OPTIX'; p.get_devices()
        for d in p.devices: d.use=d.type=='OPTIX'
        bpy.context.scene.cycles.device='GPU'
    except TypeError: pass
def framed(m,offset,size,samples,file,clear=True):
    q=(-Vector(offset)).to_track_quat('-Z','Y'); p=[q.inverted()@Vector(v) for v in m.vertices]
    lo,hi=[Vector([f(v[j] for v in p) for j in range(3)]) for f in (min,max)]
    studio(q@((lo+hi)*.5),max((hi-lo).x,(hi-lo).y)*1.12,offset,size,samples,clear); gpu(); render(file)
TEXT=dict(    # Korean name, one line for the bag and the book, where it lives.
    Minnow=('피라미','은빛 비늘이 물결처럼 반짝여요.','강'),Carp=('붕어','수련 잎 그늘을 좋아하는 물고기예요.','강'),Koi=('비단잉어','하얀 몸에 붉은 무늬가 한 마리마다 달라요.','강'),
    Trout=('무지개송어','옆구리를 따라 분홍빛 띠가 흘러요.','강'),Salmon=('연어','바다에서 자라 태어난 강으로 돌아와요.','강'),Bass=('배스','옆줄을 따라 짙은 띠가 이어져요.','강'),
    Mandarin=('쏘가리','표범 같은 무늬로 바위틈에 숨어요.','강'),Pike=('강꼬치고기','납작한 주둥이로 순식간에 물어요.','강'),Bluegill=('블루길','아가미 뒤에 짙은 점이 하나 있어요.','강'),
    Goldfish=('금붕어','살랑거리는 꼬리가 꽃잎 같아요.','강'),Guppy=('구피','몸보다 화려한 꼬리를 펼쳐요.','강'),Loach=('미꾸라지','미끌미끌, 진흙 속이 제일 편해요.','강'),
    Catfish=('메기','긴 수염으로 어두운 강바닥을 더듬어요.','강'),Eel=('뱀장어','강에서 살다가 먼바다로 떠나요.','강'),Clown=('흰동가리','말미잘 사이를 집처럼 드나들어요.','바다'),
    Angel=('제왕엔젤피시','노란 몸에 푸른 줄무늬가 또렷해요.','바다'),Tang=('블루탱','새파란 몸에 노란 꼬리가 반짝여요.','바다'),Puffer=('복어','놀라면 몸을 둥글게 부풀려요.','바다'),
    Bream=('참돔','분홍 비늘에 푸른 점이 별처럼 박혔어요.','바다'),Flounder=('넙치','두 눈이 모두 왼쪽에 모여 있어요.','바다'))
def main():
    a=sys.argv[sys.argv.index('--')+1:]
    if a[0]=='export':
        reset()
        for i,f in enumerate(F.FISH): export(f(),'Object/Collectible',((i%5-2)*62,(1.5-i//5)*50,0))
        bpy.context.view_layer.update(); bpy.ops.object.select_all(action='DESELECT')
        bpy.ops.wm.save_as_mainfile(filepath=str(OUT/'Fish.blend'),compress=True)
        for k,(label,hint,water) in TEXT.items(): MANIFEST['SM_'+k].update(label=label,hint=hint,water=water)
        (OUT/'Fish.json').write_text(json.dumps(MANIFEST,indent=2,ensure_ascii=False),encoding='utf8')
        for o in bpy.data.objects:
            q=[v.co for v in o.data.vertices]; print('SIZE',o.name,[(round(min(p[i] for p in q)),round(max(p[i] for p in q))) for i in range(3)],MANIFEST[o.name]['triangles'])
    elif a[0]=='icons':
        for f in F.FISH[int(a[1])::int(a[2])]: reset(); m=f(); m.object(bpy.context.scene.collection); framed(m,(-.16,-1,.24),(256,256),24,OUT/'Icons'/('T_'+m.name[3:]+'.png'))
    else:
        reset(); g=Shape('g'); g.box((0,0,-260),(9000,9000,4),'B8D6DC'); g.object(bpy.context.scene.collection)
        for i,f in enumerate(F.FISH): o=f().object(bpy.context.scene.collection); o.location=((i%4-1.5)*54,0,(2-i//4)*35)
        studio((0,0,0),226,(-.12,-1,.16),(1300,1040) if 'fast' in a else (2080,1664),24 if 'fast' in a else 64); gpu(); render(Path(a[1]))
main()
