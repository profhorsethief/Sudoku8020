#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Sudoku8020 original launcher artwork, rendered without external images."""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

SIZES = (86, 108, 128, 172)

def render():
    # Render at 512px, then use high-quality downsampling for launcher sizes.
    n = 512
    im = Image.new("RGBA", (n,n))
    alpha = Image.new("L", (n,n))
    ImageDraw.Draw(alpha).rounded_rectangle((8,8,503,503),radius=112,fill=255)
    d = ImageDraw.Draw(im)
    # A quiet teal sky and geometric mountain landscape.
    for y in range(n):
        t = y/(n-1)
        c = tuple(round(a+(b-a)*t) for a,b in zip((36,91,102),(9,43,48)))
        d.line((0,y,511,y),fill=(*c,255))
    d.ellipse((357,49,427,119),fill=(230,187,105,255))
    d.polygon([(0,286),(119,154),(185,211),(279,105),(415,249),(511,173),(511,512),(0,512)],fill=(84,129,122,255))
    d.polygon([(0,355),(100,261),(218,350),(344,232),(511,358),(511,512),(0,512)],fill=(30,82,77,255))
    d.polygon([(0,429),(118,363),(270,404),(410,332),(511,397),(511,512),(0,512)],fill=(13,56,56,255))
    # The mark is a large, clean 3-by-3 Sudoku subgrid, not a full puzzle.
    d.rounded_rectangle((71,104,449,482),radius=44,fill=(5,35,38,200))
    l,t,r,b=64,90,440,466
    d.rounded_rectangle((l,t,r,b),radius=43,fill=(240,239,219,255))
    # Three equal cell rows; a single warm accent represents selection.
    d.rounded_rectangle((192,218,312,338),radius=14,fill=(240,195,111,255))
    line=(40,81,77,255)
    for coord in (190,314):
        d.line((coord,t+10,coord,b-10),fill=line,width=8)
    for coord in (216,340):
        d.line((l+10,coord,r-10,coord),fill=line,width=8)
    font=ImageFont.truetype("DejaVuSans-Bold.ttf",87)
    for x,y,s in [(128,153,"8"),(376,153,"2"),(252,278,"5"),(128,403,"3"),(376,403,"9")]:
        # Use glyph bounding boxes to center the visible digits.
        box=d.textbbox((0,0),s,font=font)
        d.text((x-(box[0]+box[2])/2,y-(box[1]+box[3])/2),s,font=font,fill=(20,61,59,255))
    im.putalpha(alpha)
    return im

def write_icons(root):
    root=Path(root)
    icon=render()
    for size in SIZES:
        out=root/f"{size}x{size}"/"harbour-sudoku8020.png"
        out.parent.mkdir(parents=True,exist_ok=True)
        icon.resize((size,size),Image.Resampling.LANCZOS).save(out, optimize=True)
        with Image.open(out) as check:
            assert check.mode=="RGBA" and check.size==(size,size)
            check.verify()
    return icon

if __name__=="__main__":
    root=Path(__file__).resolve().parents[1]/"assets/icons"
    write_icons(root)
