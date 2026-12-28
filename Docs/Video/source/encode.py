import bpy,sys,os
W,ep,dst=sys.argv[-3:]
s=bpy.context.scene; s.sequence_editor_create(); q=s.sequence_editor; st=q.strips
d=f'{W}/out/{ep}'; fs=sorted(os.listdir(d)); n=len(fs); assert fs[-1]=='%04d.jpg'%(n-1),(n,fs[-1])
i=st.new_image('v',d+'/'+fs[0],1,1)
for f in fs[1:]: i.elements.append(f)
st.new_sound('a',f'{W}/{ep}.wav',2,1)
s.frame_start=1; s.frame_end=n; r=s.render; r.fps=30; r.resolution_x,r.resolution_y=1080,1920; r.resolution_percentage=100
s.view_settings.view_transform='Standard'; s.view_settings.look='None'; s.sequencer_colorspace_settings.name='sRGB'
if hasattr(r.image_settings,'media_type'): r.image_settings.media_type='VIDEO'
r.image_settings.file_format='FFMPEG'; f=r.ffmpeg; f.format='MPEG4'; f.codec='H264'; f.constant_rate_factor=os.environ.get('DIARY_QUALITY','HIGH'); f.ffmpeg_preset='GOOD'; f.gopsize=30
f.audio_codec='AAC'; f.audio_bitrate=192; f.audio_channels='STEREO'; f.audio_mixrate=44100
r.use_file_extension=False; r.filepath=dst; bpy.ops.render.render(animation=True)
print('ENC',ep,n,os.path.getsize(dst)/1e6,'MB')
