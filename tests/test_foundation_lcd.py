"""Check the full FM-1 initialization contract; no device access."""
from pathlib import Path
import re
import unittest
ROOT=Path(__file__).resolve().parents[1]

class PanelSetup(unittest.TestCase):
    def test_full_setup(self):
        source=(ROOT/'board/lcd.c').read_text()
        array=source.split('LCD_SEQ[] = {',1)[1].split('};',1)[0]
        array=re.sub(r'/\*.*?\*/','',array,flags=re.S)
        data=[int(n.strip(),0) for n in array.split(',') if n.strip()]
        commands=[]; at=0
        while at<len(data):
            cmd,count=data[at:at+2]; payload=data[at+2:at+2+count]
            self.assertEqual(len(payload),count);commands.append((cmd,payload));at+=2+count
        setup=dict(commands)
        self.assertEqual(commands[:6],[(1,[]),(0,[150]),(0x28,[]),(0,[100]),(0x11,[]),(0,[120])])
        for cmd,value in {0xB2:[12,12,12,0,51],0xB7:[86],0xBB:[24],0xC0:[44],0xC2:[1],0xC3:[31],0xC4:[32],0xC6:[15],0xD0:[166,161],0x36:[0],0x3A:[85],0xE7:[0],0x51:[255]}.items():
            self.assertEqual(setup[cmd],value)
        gamma=[208,13,20,11,11,7,58,68,80,8,19,19,45,50]
        self.assertEqual(setup[0xE0],gamma);self.assertEqual(setup[0xE1],gamma)
        self.assertIn('#define LCD_BAUD 4u',source)
        self.assertIn('#include "lcd.c"',(ROOT/'board/fm1.c').read_text())

if __name__=='__main__':unittest.main()
