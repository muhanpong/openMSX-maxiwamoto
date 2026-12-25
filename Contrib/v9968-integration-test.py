#!/usr/bin/env python3
"""Synthetic V9968/legacy integration checks; uses isolated profiles only."""
import argparse, base64, gzip, json, runpy, tempfile
import xml.etree.ElementTree as ET
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
H = runpy.run_path(str(ROOT / 'Contrib/rom-replacement-test.py'))
Emulator, tcl_path = H['Emulator'], H['tcl_path']

def main():
    p = argparse.ArgumentParser()
    p.add_argument('--openmsx', type=Path, required=True)
    p.add_argument('--baseline', type=Path)
    p.add_argument('--firmware-dir', type=Path, required=True)
    a = p.parse_args()
    out = Path(tempfile.mkdtemp(prefix='v9968-check-', dir=ROOT/'derived'))
    rom = out / 'synthetic.rom'; rom.write_bytes(H['image'](0x37))
    results = []
    old = out/'upstream.oms'
    if a.baseline:
        d=out/'baseline'; d.mkdir()
        e=Emulator(a.baseline,d,a.firmware_dir,rom,'ASCII16')
        try:
            e.command('store_machine [machine] '+tcl_path(old))
            results.append('Legacy baseline save created')
        finally:e.close()
    d=out/'candidate'; d.mkdir()
    e=Emulator(a.openmsx,d,a.firmware_dir,rom,'ASCII16')
    def regs(values, name='VDP regs'):
        e.command('; '.join(f'debug write {{{name}}} {r} {v}' for r,v in values.items()))
    def blob(name,start,data):
        v=base64.b64encode(data).decode()
        e.command(f'debug write_block {{{name}}} {start} [binary decode base64 {{{v}}}]')
    def read(name,start,size):
        return e.command(f'binary encode hex [debug read_block {{{name}}} {start} {size}]')
    def palette():
        path=out/'palette-snapshot.oms'
        e.command('store_machine [machine] '+tcl_path(path))
        xml=ET.fromstring(gzip.decompress(path.read_bytes()))
        return [int(x.text) for x in xml.findall('.//palette/item')]
    def restore(path):
        e.command('set old [machine]; set new [restore_machine '+tcl_path(path)+']; delete_machine $old; activate_machine $new')
    try:
        # Public cycle counters retain their documented 21-MHz units.
        e.command('set pause on')
        line=int(e.command('machine_info VDP_line_in_frame'))
        frame=int(e.command('machine_info VDP_cycle_in_frame'))
        cycle=int(e.command('machine_info VDP_cycle_in_line'))
        assert frame//1368==line and frame%1368==cycle
        e.command('set pause off')
        results.append('Debugger/TAS cycle counters retain 21-MHz units')
        if old.exists():
            restore(old);e.expect(0x37,rom.read_bytes())
            assert int(e.command('debug size {physical VRAM}'))==131072
            results.append('Pre-integration V9938 state loads and continues')
        # A built-in V9968 fixture using already available Philips firmware.
        machines=d/'home/share/machines';machines.mkdir(exist_ok=True)
        config=(ROOT/'share/machines/Philips_NMS_8250.xml').read_text()
        import re
        config=re.sub(r'<VDP id="VDP">.*?</VDP>', '<VDP id="VDP"><version>V9968</version><vram>256</vram><io base="0x98" num="5" type="O"/><io base="0x98" num="5" type="I"/><timing>0</timing></VDP>',config,flags=re.S)
        (machines/'Test_V9968.xml').write_text(config)
        e.command('set old [machine];set new [create_machine];${new}::load_machine Test_V9968;activate_machine $new;delete_machine $old;carta insert '+tcl_path(rom)+' -romtype ASCII16;set power on')
        e.advance(3)
        assert int(e.command('debug size {physical VRAM}'))==262144
        # R#20 and R#21 ignore writes until OUT 9Ch clears the lock.
        def lockPort():
            blob('memory',0xc140,bytes.fromhex('f3 db 9c 32 04 c0 18 fe'))
            e.command('reg PC 0xc140');e.advance(.02)
            return int(e.command('debug read memory 0xc004'))
        regs({20:0x80})
        assert int(e.command('debug read {VDP regs} 20'))==0
        assert lockPort()&0x80
        e.command('debug write ioports 0x9c 0')
        assert not lockPort()&0x80
        results.append('Reset locks R#20/R#21 until OUT 9Ch unlocks them')
        regs({21:0,15:1})
        assert int(e.command('debug read {VDP status regs} 1'))&62==6
        regs({21:1})
        assert int(e.command('debug read {VDP status regs} 1'))&62==4
        results.append('V9968 has 256 KiB VRAM and switchable VDP ID')
        # Test the actual emulated scanline overflow flag, independent of renderer.
        regs({0:6,1:0x62,2:0x1f,5:0xef,6:0xf,8:8,9:0x80,11:0,20:0})
        blob('physical VRAM',0x7800,bytes([255])*32)
        blob('physical VRAM',0x7400,bytes([15])*512)
        def sprites(count,s16):
            regs({20:128 if s16 else 0})
            sat=bytes(sum(([80,(i*16)%256,0,0] for i in range(count)),[]))+bytes([216,0,0,0])
            blob('physical VRAM',0x7600,sat)
            e.advance(.05)
            regs({15:0})
            blob('memory',0xc100,bytes.fromhex('f3 21 01 c0 db 99 47 e6 40 28 f9 b6 77 78 e6 5f 32 02 c0 c3 04 c1'))
            blob('memory',0xc001,bytes(2))
            e.command('reg PC 0xc100')
            e.advance(.05)
            return int(e.command('debug read memory 0xc002'))
        assert sprites(9,False)&0x5f==0x48
        assert sprites(16,True)&0x40==0
        assert sprites(17,True)&0x5f==0x50
        results.append('S16 raises mode-2 overflow from ninth to seventeenth sprite')
        # Changing only SP3 must move the sprite tables to the new mode's layout.
        def collision():
            blob('memory',0xc003,bytes(1))
            blob('memory',0xc120,bytes.fromhex('f3 db 99 e6 20 28 fa 32 03 c0 18 fe'))
            regs({15:0});e.command('reg PC 0xc120');e.advance(.1)
            return int(e.command('debug read memory 0xc003'))!=0
        def mode3Sprites(pattern):
            blob('physical VRAM',0,bytes(0x20000))
            sprite=bytes([60,0,16,0,60,0x20,16,0])
            blob('physical VRAM',0x1f800,sprite*2+bytes([216,0]))
            for y in range(16):blob('physical VRAM',0x10000+y*128,bytes([pattern])*8)
        regs({0:6,1:0x62,5:0xf0,6:0,8:8,9:0x80,11:3,20:0})
        mode3Sprites(0)
        regs({20:8,0:0xe})
        assert not collision()
        regs({20:0,0:6})
        mode3Sprites(0x11)
        regs({20:8,0:0xe})
        assert collision()
        results.append('SP3-only write selects the mode-3 sprite tables')
        blob('physical VRAM',0x7400,bytes([15])*512)
        blob('physical VRAM',0x7600,bytes([60,60,0,0])*2+bytes([216,0,0,0]))
        blob('physical VRAM',0x7800,bytes([255])*32)
        regs({5:0xef,6:0xf,11:0,0:6})
        e.advance(.02)
        regs({20:0})
        e.advance(.04);collision() # discard any flag raised while SP3 was set
        assert collision()
        results.append('Clearing SP3 restores the mode-2 sprite tables')
        # Planar mode (screen 8) with the sprite tables above 128kB. The color table at the
        # same address 128kB lower has IC=1, so a collision needs the color from above 128kB.
        regs({21:0,0:0xe,5:0xef,6:0x4f,11:4});e.advance(.04)
        blob('VRAM 4MB',0x07400,bytes([0x2f])*512)
        blob('VRAM 4MB',0x27400,bytes([0x0f])*512)
        blob('VRAM 4MB',0x27600,bytes([60,60,0,0])*2+bytes([216,0,0,0]))
        blob('VRAM 4MB',0x27800,bytes([255])*32)
        e.advance(.04);collision()
        assert collision()
        blob('VRAM 4MB',0x27400,bytes([0x2f])*512)
        e.advance(.04);collision()
        assert not collision()
        regs({0:6,6:0xf,11:0,21:1})
        results.append('Planar mode reads the sprite colors above 128kB')
        # Persist an interrupted RGB5 palette write, including the extended index.
        regs({20:0x90,16:200})
        e.command('debug write ioports 0x9a 31;debug write ioports 0x9a 7')
        state=out/'v9968-palette.oms';e.command('store_machine [machine] '+tcl_path(state))
        e.command('debug write ioports 0x9a 19');expected=palette()
        assert len(expected)==256 and expected[200]==(7<<10)|(31<<5)|19
        restore(state);e.command('debug write ioports 0x9a 19')
        assert palette()==expected
        results.append('256-entry palette and unfinished RGB write survive save/load')
        # HMMV above 128 KiB, then a save in the middle of a larger command.
        regs({20:0x81,21:0,0:6,1:0x62})
        e.advance(.02)
        regs({36:0,37:0,38:0,39:6,40:0,41:1,42:128,43:0,44:0x5a,45:0,46:0xc0})
        e.advance(.1)
        assert read('physical VRAM',0x30000,16384)=='5a'*16384
        regs({38:0,39:4,42:0,43:2,44:0xa5})
        e.command('set pause on;debug write {VDP regs} 46 0xc0')
        state=out/'v9968-command.oms';e.command('store_machine [machine] '+tcl_path(state))
        e.command('set pause off');e.advance(.1)
        expected=read('physical VRAM',0x20000,65536)
        restore(state);e.command('set pause off');e.advance(.1)
        assert read('physical VRAM',0x20000,65536)==expected=='a5'*65536
        results.append('Extended VRAM commands and in-flight command save/load')
        # Lock, pending CEI and the EVR-dependent register masks survive a load.
        regs({2:0xff,21:0})
        assert int(e.command('debug read {VDP regs} 2'))==0xff
        cei=lockPort()&0x04
        assert cei and not lockPort()&0x80
        state=out/'v9968-unlocked.oms';e.command('store_machine [machine] '+tcl_path(state))
        restore(state);e.command('set pause off')
        assert lockPort()&0x84==cei
        regs({2:0x80})
        assert int(e.command('debug read {VDP regs} 2'))==0x80
        regs({2:0x1f})
        e.command('debug write ioports 0x9c 0x80')
        state=out/'v9968-locked.oms';e.command('store_machine [machine] '+tcl_path(state))
        restore(state);e.command('set pause off')
        assert lockPort()&0x80
        e.command('debug write ioports 0x9c 0')
        results.append('Register lock, pending CEI and EVR masks survive save/load')
        # R#28 selects the CPU bank and R#30 the command banks of 4 MiB VRAM.
        assert int(e.command('debug size {physical VRAM 4MB}'))==0x400000
        blob('physical VRAM 4MB',0,bytes(8))
        def cpuWrite(value):
            e.command('debug write ioports 0x99 0;debug write ioports 0x99 0x40;'
                      f'debug write ioports 0x98 {value}')
        regs({0:6,14:0,28:1})
        cpuWrite(0x77)
        assert read('physical VRAM 4MB',0x40000,1)=='77' and read('physical VRAM 4MB',0,1)=='00'
        regs({30:0x20,36:0,37:0,38:0,39:0,40:16,41:0,42:1,43:0,44:0x3c,45:0,46:0xc0})
        e.advance(.02)
        assert read('physical VRAM 4MB',0x80000,8)=='3c'*8 and read('physical VRAM 4MB',0,8)=='00'*8
        state=out/'v9968-banks.oms';e.command('store_machine [machine] '+tcl_path(state))
        blob('physical VRAM 4MB',0x80000,bytes(8))
        restore(state);e.command('set pause off')
        assert read('physical VRAM 4MB',0x80000,8)=='3c'*8
        cpuWrite(0x55)
        assert read('physical VRAM 4MB',0x40000,1)=='55'
        regs({21:1})
        assert [int(e.command(f'debug read {{VDP regs}} {r}')) for r in (28,29,30)]==[0,0,0]
        regs({21:0})
        results.append('VRAM banks address 4 MiB and survive save/load')
        assert int(e.command('debug size {VDP palette 256}'))==0x200
        saved=read('VDP palette 256',0,0x200)
        blob('VDP palette 256',2*200,bytes([0x34,0x52])) # a 5:5:5 entry the 32 byte view can't reach
        assert read('VDP palette 256',2*200,2)=='3452'
        assert read('VDP palette 256',0,2*200)==saved[:4*200] and read('VDP palette 256',2*201,2*55)==saved[4*201:]
        blob('VDP palette 256',0,bytes.fromhex(saved))
        results.append('All 256 palette entries are readable and writable by the debugger')
        # CPU accesses take slots from a running command, but must not undo its
        # progress, whichever bank they go to and whether they read or write.
        def commandWithCpuAccess(bank,read):
            # B accesses to port 98h, then look at CE (S#2); count the rounds.
            access='db 98' if read else 'd3 98'
            blob('memory',0xc180,bytes.fromhex(
                f'f3 21 00 00 06 10 {access} 10 fc 23 db 99 0f 38 f4'
                ' 22 06 c0 3e 01 32 08 c0 18 fe'))
            blob('memory',0xc006,bytes(3))
            e.command('set pause on')
            regs({0:6,14:15,15:2,28:bank,30:0})
            e.command(f'debug write ioports 0x99 0;debug write ioports 0x99 {0 if read else 0x40}')
            regs({36:0,37:0,38:0,39:0,40:0,41:1,42:128,43:0,44:0x11,45:0,46:0xc0})
            e.command('reg PC 0xc180;set pause off');e.advance(.5)
            lo,hi,done=(int(e.command(f'debug read memory {a}')) for a in (0xc006,0xc007,0xc008))
            assert done,f'command never ended, bank {bank}'
            return lo+256*hi
        rounds={(bank,rd):commandWithCpuAccess(bank,rd) for rd in (False,True) for bank in (0,1,15)}
        same=rounds[0,False]
        assert all(abs(n-same)<=max(2,same//10) for n in rounds.values()),rounds
        regs({15:0,14:0,28:0})
        results.append('CPU VRAM access in any bank does not stall a command')
        # The line interrupt only matches screen lines -1 to 233.
        def lineMatch(line):
            blob('memory',0xc160,bytes.fromhex('f3 db 99 af 32 05 c0 db 99 e6 01 28 fa 32 05 c0 18 fe'))
            regs({0:0x16,15:1,19:line,23:0})
            e.command('reg PC 0xc160');e.advance(.1)
            return int(e.command('debug read memory 0xc005'))!=0
        assert lineMatch(100) and lineMatch(233) and lineMatch(255)
        assert not lineMatch(234) and not lineMatch(240)
        regs({0:6,15:0})
        results.append('Line interrupt matches only screen lines -1 to 233')
        e.command('ext HRA_V9968')
        assert int(e.command('debug size {physical V9968 VRAM}'))==262144
        results.append('External V9968 cartridge can coexist with primary VDP')
    finally:
        e.close()
        (out/'results.json').write_text(json.dumps(results,indent=2)+'\n')
    print('\n'.join('PASS: '+r for r in results));print(out)
if __name__=='__main__':main()
