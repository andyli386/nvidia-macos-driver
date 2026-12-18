"""Compare the assembly object with the selector and optionally verify reference files in memory."""
import hashlib,sys,uuid
from pathlib import Path

OLD="30fc0726410ee1c2fcbd673b6a5074b79c47bbef9f6062394c381ac7b04a27de"
NEW="f93562291a2f4b72eaa263ab4cdf14fd50fbb563b75035172f1992611451214d"
OLD_ID="1737D9F3-C9D8-3D72-ACCF-514C4C18FE48"
NEW_ID="6AD643E9-1029-54B4-829C-0F2EEC556B16"
BEFORE=bytes.fromhex("488b87a00000004885c07409554889e58b40185dc331c0c30f1f840000000000")
AFTER=bytes.fromhex("488b0f31c0e31881b9bd00000048444d49740c488b8fa0000000e3038b4118c3")
def need(ok,msg):
    if not ok:raise RuntimeError(msg)
def candidate(data):
    need(len(data)==445136 and hashlib.sha256(data).hexdigest()==OLD,"unrecognized NMXAudio, PinELD patch required")
    uid=uuid.UUID(OLD_ID).bytes
    need(data.count(uid)==1 and data.index(uid)==1240 and data[1232:1240]==bytes.fromhex("1b00000018000000"),"unexpected LC_UUID")
    need(data.count(BEFORE)==1 and data[0x1c890:0x1c8b0]==BEFORE and len(AFTER)==32,"unexpected audio selector")
    data=data.replace(BEFORE,AFTER).replace(uid,uuid.UUID(NEW_ID).bytes)
    need(hashlib.sha256(data).hexdigest()==NEW,"generated content mismatch")
    return data

if __name__ == '__main__':
    if len(sys.argv) not in (2,3,4):
        sys.exit('usage: verify-mixer.py DisplayMixer.o [original [patched]]')
    obj=Path(sys.argv[1]).read_bytes()
    need(obj.count(AFTER)==1,'selector does not match the reference')
    if len(sys.argv)>2:
        result=candidate(Path(sys.argv[2]).read_bytes())
        if len(sys.argv)>3:
            need(result==Path(sys.argv[3]).read_bytes(),'patched file differs')
    print('PASS mixer selector')
