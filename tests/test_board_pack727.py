"""Pack awkward clips with tools/pack727.py and decode them with board/board.c.
Run by tools/standin-check.sh, after it has generated the score and set headers."""
from pathlib import Path
import os,random,shlex,struct,subprocess,sys,tempfile
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/"tools"))
from pack727 import pack,pack_bank,unpack

top,low=8191,-8192
rng=random.Random(727)
clips=[
    [0]*100,                                          # silence
    [5],                                              # one sample
    [top,low]*200,                                    # largest errors both ways
    [top]*31+[low]*33,                                # steps inside and on a group
    [0]*31+[top]+[0]*40+[low]+[0]*7,                  # lone spikes: 16-bit escapes
    [rng.randint(low,top) for _ in range(5000)],      # full-scale noise
    [i%3-1 for i in range(1000)],
    [min(top,i*40) for i in range(320)],              # slopes
    [int(4000*(1-i/900))*(-1)**(i//9) for i in range(900)],
    [rng.choice((0,0,0,0,0,0,0,low,top)) for _ in range(3000)],
    [1]*32,[2]*33,[3]*64,[-1]*65,
    [rng.randint(-(1<<(i//300)),1<<(i//300)) for i in range(3900)],
]
assert len(clips)==15
for clip in clips:assert unpack(pack(clip),len(clip))==clip
bank,offsets=pack_bank(clips)
assert len(pack([0]*3200))<=100*5, "silence must stay small"
with tempfile.TemporaryDirectory() as folder:
    folder=Path(folder)
    (folder/"727.pcm").write_bytes(b"".join(struct.pack("<%dh"%len(c),*c) for c in clips))
    (folder/"727.inc").write_text("static const Clip clips[] = {\n"+
        "".join("    {%d, %d},\n"%(o,len(c)) for o,c in zip(offsets,clips))+"};\n"+
        "static const uint16_t accent_gain_q12[] = {"+",".join(["4096"]*15)+"};\n")
    (folder/"bank.c").write_text("const unsigned char compas_packed727[]={"+",".join(map(str,bank))+"};\n")
    subprocess.run([*shlex.split(os.environ.get("CC","cc")),"-std=c11","-O1","-g","-w","-fsanitize=address,undefined",
        "-DCOMPAS_BOARD",*("-I"+str(p) for p in (folder,root/"board",root/"src",root/"build/standin",root/"build",root/"build/board")),
        str(root/"tests/board-pack727.c"),str(root/"src/engine.c"),str(root/"board/panel.c"),str(root/"board/piano.c"),
        str(folder/"bank.c"),"-o",str(folder/"test")],check=True)
    subprocess.run([str(folder/"test"),str(folder/"727.pcm")],check=True,
        env={**os.environ,"UBSAN_OPTIONS":"halt_on_error=1","ASAN_OPTIONS":"halt_on_error=1"})
