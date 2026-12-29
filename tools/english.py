"""Local English UI for one known, unsigned PocketTGPlus ESP32-S3 build."""
import hashlib
import struct
import sys
from pathlib import Path

SUPPORTED = 'c8e6fb74eea1a376f184d26aeaf89e051ce763361db90ed11514adf0a581e8b2'
# Offset -> (available UTF-32 code points, English label).
# Suffixes at +4 in Tab Settings and +22 in the media hint have their own
# references. Preserve those offsets and the Russian keyboard layout.
WIDE = {
    0x186b8:(13,'No thumbnail'), 0x186f0:(8,'No WiFi'),
    0x18714:(17,'File over 16 MB'), 0x1875c:(10,'No preview'),
    0x18788:(15,'Unavailable'), 0x187c8:(14,'microSD error'),
    0x18804:(16,'SD write error'), 0x18848:(20,'Download failed'),
    0x188c0:(9,'SD error'), 0x188f0:(8,'No WiFi'),
    0x18914:(7,'NTP...'), 0x18934:(8,'Low RAM'), 0x18998:(6,'Online'),
    0x189b4:(9,'New chat'), 0x18a08:(3,'On'), 0x18a18:(4,'Off'),
    0x18a2c:(4,'You:'), 0x18a40:(12,'Chat photo'), 0x18a74:(7,'Display'),
    0x18a94:(10,'Refresh'), 0x18ac0:(13,'Reload photo'), 0x18af8:(2,' s'),
    0x18b04:(23,'Message your bot'), 0x18b64:(10,'Draft: '),
    0x18b90:(4,'Chat'), 0x18ba4:(13,'Tab Settings'),
    0x18e44:(4,'WiFi'), 0x18e58:(21,'WiFi password'),
    0x18eb0:(17,'Enter: connect'), 0x18f14:(19,'Voice message'),
    0x18f64:(26,'- = Volume  Space Stop'), 0x18fe0:(4,'Play'),
    0x18ff4:(7,'Open'), 0x19014:(6,'Read'), 0x19048:(7,'Cover'),
    0x19068:(27,'; . Browse  M Media   Enter'), 0x190f8:(2,'RU'),
    0x19128:(23,'1 Lang  3 Send  0 Back'), 0x19188:(7,'Paused '),
    0x191a8:(7,'Playing'), 0x191d8:(24,'Space Pause  - = Volume'),
    0x19244:(19,'; . Page   Del Back'), 0x19294:(12,'Enter retry'),
    0x192c8:(9,'Del back'), 0x192f0:(17,'No attachments'),
    0x19338:(9,'Loading '), 0x19360:(19,'Unsupported format'),
    0x193b0:(8,'Cover '), 0x1941c:(20,'Check tg-token.txt'),
    0x19470:(16,'Finding WiFi'), 0x194b4:(17,'WiFi / NVS error'),
}
UTF8 = {0x3c5:(10,'Voice'),0x3d0:(10,'Video'),0x3db:(8,'Photo'),
        0x3e4:(8,'File'),0x4b8:(12,'Sticker')}

def convert(original):
    if hashlib.sha256(original).hexdigest()!=SUPPORTED:
        raise ValueError('Unsupported image. Use the original standalone PocketTGPlus build.')
    image=bytearray(original)
    for labels,codec,width in [(WIDE,'utf-32le',4),(UTF8,'ascii',1)]:
        for offset,(capacity,text) in labels.items():
            end=offset+width*capacity
            encoded=text.encode(codec)
            if len(encoded)>end-offset or any(original[end:end+width]):
                raise ValueError(f'Invalid string slot at {offset:#x}')
            image[offset:end]=encoded.ljust(end-offset,b'\0')
    offset=24
    checksum=0xef
    for index in range(image[1]):
        _,size=struct.unpack_from('<II',image,offset)
        offset+=8
        if index and original[offset:offset+size]!=image[offset:offset+size]:
            raise ValueError('Unexpected segment change')
        for byte in image[offset:offset+size]:
            checksum^=byte
        offset+=size
    if len(image)!=len(original) or not 33<=len(image)-offset<=48:
        raise ValueError('Unexpected length')
    image[-33]=checksum
    image[-32:]=hashlib.sha256(image[:-32]).digest()
    return image

if __name__=='__main__':
    if len(sys.argv)!=3:
        sys.exit('Usage: python tools/english.py PocketTGPlus.bin PocketTG-EN.bin')
    output=convert(Path(sys.argv[1]).read_bytes())
    with Path(sys.argv[2]).open('xb') as f:
        f.write(output)
    print(len(WIDE)+len(UTF8),'English labels;',len(output),'bytes;',hashlib.sha256(output).hexdigest())
