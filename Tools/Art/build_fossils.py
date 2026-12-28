"""Build the new skulls and skeletons: Fossils.blend/.json, FBX and icons. blender ... --python build_fish.py -- export | icons PART OF | look FILE [fast]"""
import sys,json
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).parent))
from studio import *
import bones as F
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
TEXT=dict(    # Korean name and one line for the bag and the book.
    FossilSkullRex=('티라노사우루스 머리뼈','바나나만 한 이빨이 줄지어 있어요.'),FossilSkullBaryonyx=('바리오닉스 머리뼈','악어처럼 긴 주둥이로 물고기를 잡았어요.'),FossilSkullRaptor=('벨로키랍토르 머리뼈','커다란 눈구멍에서 날쌘 눈빛이 느껴져요.'),
    FossilSkullTricera=('트리케라톱스 머리뼈','뿔 세 개와 넓은 목 장식이 그대로예요.'),FossilSkullPachy=('파키케팔로사우루스 머리뼈','둥근 정수리가 헬멧처럼 두꺼워요.'),FossilSkullPara=('파라사우롤로푸스 머리뼈','긴 볏으로 나팔 같은 소리를 냈대요.'),
    FossilSkullAnkylo=('안킬로사우루스 머리뼈','머리까지 오돌토돌한 갑옷을 둘렀어요.'),FossilSkullBrachio=('브라키오사우루스 머리뼈','높은 나무의 잎을 훑어 먹던 이빨이에요.'),FossilCommon=('화석','돌 속에 무언가 묻혀 있어요.'),
    BonesSpino=('스피노사우루스 골격 모형','등에 커다란 돛을 달았어요.'),BonesAnkylo=('안킬로사우루스 골격 모형','꼬리 끝의 곤봉이 묵직해요.'),BonesPara=('파라사우롤로푸스 골격 모형','뒤로 뻗은 볏이 멋져요.'),
    BonesPachy=('파키케팔로사우루스 골격 모형','단단한 머리로 힘을 겨뤘대요.'),BonesPtera=('프테라노돈 골격 모형','얇은 뼈로 하늘을 날았어요.'),BonesPlesio=('플레시오사우루스 골격 모형','네 지느러미로 바다를 헤엄쳤어요.'))
def main():
    a=sys.argv[sys.argv.index('--')+1:]
    every=[(f,'Object/Collectible') for f in F.SKULLS+[F.common]]+[(f,'Object/Furniture') for f in F.SKELETONS]
    if a[0]=='export':
        reset()
        for i,(f,folder) in enumerate(every): export(f(),folder,((i%5-2)*68,-150-(i//5)*60,0) if i<9 else (((i-9)%3-1)*215,((i-9)//3)*130,0))
        bpy.context.view_layer.update(); bpy.ops.object.select_all(action='DESELECT')
        bpy.ops.wm.save_as_mainfile(filepath=str(OUT/'Fossils.blend'),compress=True)
        for k,(label,hint) in TEXT.items(): MANIFEST['SM_'+k].update(label=label,hint=hint)
        for k in MANIFEST:
            if k.startswith('SM_Bones'): MANIFEST[k]['tiles']=[2,1]
        (OUT/'Fossils.json').write_text(json.dumps(MANIFEST,indent=2,ensure_ascii=False),encoding='utf8')
        for o in bpy.data.objects:
            q=[v.co for v in o.data.vertices]; print('SIZE',o.name,[(round(min(p[i] for p in q)),round(max(p[i] for p in q))) for i in range(3)],MANIFEST[o.name]['triangles'])
    elif a[0]=='icons':
        for f,_ in every[int(a[1])::int(a[2])]:
            reset(); m=f(); m.object(bpy.context.scene.collection); framed(m,(-.3,-1,.3),(256,256),24,OUT/'Icons'/('T_'+('Fossil' if m.name=='SM_FossilCommon' else m.name[3:])+'.png'))
    else:
        fast='fast' in a; reset(); c=bpy.context.scene.collection; g=Shape('g')
        if a[2]=='skulls':
            for i,f in enumerate(F.SKULLS+[F.common]): m=f(); print(m.name,len(m.faces)); o=m.object(c); o.location=((i%3-1)*66,0,(1-i//3)*56)
            g.box((0,60,0),(9000,4,9000),'C9BFAE'); span,z=214,2
        else:
            for i,f in enumerate(F.SKELETONS): m=f(); print(m.name,len(m.faces)); o=m.object(c); o.location=((i%2-.5)*215,0,(1-i//2)*150)
            g.box((0,90,0),(9000,4,9000),'C9BFAE'); span,z=480,44
        g.object(c); studio((0,0,z),span,(-.3,-1,.16),(1300,1200) if fast else (2080,1920),24 if fast else 64); gpu(); render(Path(a[1]))
main()
