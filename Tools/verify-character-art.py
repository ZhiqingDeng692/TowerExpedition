"""Recreate the four team portraits in memory and verify the game files."""
from hashlib import sha256
from io import BytesIO
from pathlib import Path

from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[1] / "Resources" / "Characters"


def check(image, name):
    data = BytesIO()
    image.save(data, format="PNG")
    path = ROOT / name
    with Image.open(path) as src:
        if src.size != image.size or src.convert("RGBA").tobytes() != image.tobytes():
            raise ValueError(f"Pixel mismatch: {name}")
    digest = sha256(path.read_bytes()).hexdigest()
    print(name, digest, "identical PNG" if sha256(data.getvalue()).hexdigest() == digest else "identical pixels")


for warrior in (True,False):
 im=Image.new("RGBA",(56,58)); d=ImageDraw.Draw(im)
 ink="#473837";cream="#ffe4b4";tan="#d69d6c"; copper="#a24c39"; gold="#ffc876";leaf="#427558";lime="#aaca81"
 def poly(points,c,outline=ink): d.polygon(points,fill=c,outline=outline)
 def box(bounds,c): d.rectangle(bounds,fill=c)
 def oval(bounds,c,edge=ink): d.ellipse(bounds,fill=c,outline=edge)
 if warrior:
  # Red cloak, iron boots, blade and bear ears.
  poly([(15,29),(34,27),(42,48),(36,47),(32,51),(26,48),(14,50),(9,48)],copper)
  poly([(17,40),(34,39),(35,53),(29,54),(26,47),(23,54),(15,54)],"#5b5360")
  box((15,52,22,54),ink);box((29,52,36,54),ink)
  poly([(16,30),(33,28),(37,40),(33,45),(17,45),(13,39)],"#8996a2")
  poly([(16,33),(21,32),(29,34),(33,32),(32,37),(25,40),(18,38)],"#c2cbd0")
  box((17,41,33,43),"#704b42");box((24,41,27,43),gold)
  oval((12,10,22,20),tan);oval((29,9,39,19),tan)
  oval((15,12,19,16),"#b96e64");oval((32,11,36,15),"#b96e64")
  oval((12,12,39,32),tan);oval((18,21,36,32),cream,None)
  poly([(14,21),(14,16),(19,12),(28,11),(35,13),(38,17),(38,20),(29,17),(22,17)],"#8899a6")
  box((18,15,28,16),"#d6dfdc");box((15,19,18,22),"#9cabb3")
  box((23,21,24,23),ink);box((33,20,34,22),ink);box((28,24,30,25),ink)
  poly([(15,29),(24,31),(35,28),(33,33),(25,35),(16,33)],copper);box((23,32,26,33),gold)
  poly([(40,33),(46,16),(51,10),(51,18),(43,35)],"#b3c8ce");d.line((43,30,50,14),fill="#f7f2d9")
  d.line((39,37,42,31),fill=ink,width=3);d.line((38,31,46,35),fill=ink,width=4);d.line((38,31,46,35),fill=gold,width=2)
  oval((35,34,41,39),tan)
  poly([(4,30),(13,27),(22,30),(21,41),(17,46),(13,49),(7,45),(4,40)],gold)
  poly([(7,32),(13,30),(19,32),(18,40),(13,45),(8,41)],copper)
  poly([(13,33),(16,37),(13,41),(10,37)],cream,None)
 else:
  # Rabbit scout, long ears, hood, quiver and bent bow.
  for x,y in [(13,12),(16,9),(19,13)]:
   d.line((x,y+2,x+8,y+23),fill=ink,width=2);poly([(x-2,y),(x+1,y+1),(x+3,y+6),(x,y+4)],"#deb463")
  poly([(12,23),(19,20),(27,38),(21,42)],"#a46f49")
  poly([(20,30),(32,28),(36,43),(30,46),(25,43),(18,48),(11,45)],leaf)
  poly([(22,41),(32,40),(33,47),(37,50),(34,53),(29,51),(26,47),(22,52),(15,52),(16,49)],"#78594e")
  box((14,51,22,53),ink);box((31,51,37,53),ink)
  poly([(19,30),(31,28),(35,42),(28,44),(19,40)],"#75a575");d.line((21,31,31,42),fill="#aa793e",width=3)
  oval((13,11,38,34),leaf)
  poly([(16,18),(14,8),(14,2),(17,1),(21,4),(23,16)],cream)
  poly([(23,14),(25,5),(30,1),(33,2),(32,8),(28,17)],cream)
  d.line((17,5,20,14),fill="#e2a29b",width=2);d.line((30,4,26,12),fill="#e2a29b",width=2)
  oval((20,15,39,32),cream)
  poly([(12,23),(13,17),(18,13),(26,12),(33,13),(37,17),(29,17),(24,18),(19,24),(18,29),(13,28)],leaf)
  d.line((16,19,23,15,30,15),fill=lime,width=2)
  box((27,20,28,22),ink);box((35,20,36,22),ink);box((32,24,34,25),"#b57670")
  poly([(16,29),(23,32),(33,29),(30,34),(22,35),(14,32)],lime)
  oval((16,39,21,46),"#885774");box((17,38,20,39),gold);box((17,42,18,43),"#e2b0c5")
  d.line((40,15,46,21,50,30,49,37,43,45),fill=ink,width=3)
  d.line((40,15,46,21,49,30,48,37,43,45),fill="#ce965d",width=2)
  d.line((40,15,40,31,43,45),fill="#9c8c71")
  d.line((26,34,51,27),fill=ink,width=2);poly([(49,26),(54,25),(51,29)],"#8eada3")
  oval((32,31,38,35),cream)
 check(im, ('warrior.png' if warrior else 'ranger.png'))

for mage,name in enumerate(['priest','mage']):
 im=Image.new('RGBA',(50,54));d=ImageDraw.Draw(im)
 ink='#433348';gold='#edab4e';cream='#fff4cd';face='#ffdbad';pink='#f89482';brown='#995458'
 main,low,hi=('#8061b4','#513f85','#b594e2') if mage else ('#fff4d4','#d79b79','#fffdfa')
 trim='#48c8c7' if mage else '#c65657'
 def box(a,c):d.rectangle(a,c)
 def poly(a,c):d.polygon(a,c)
 def orb(a,c):d.ellipse(a,c)
 def star(x,y,c):
  box((x-2,y,x+2,y),c);box((x,y-2,x,y+2),c)
 for x in (14,25):
  box((x,45,x+6,50),brown);box((x,49,x+8,51),ink);box((x,47,x+6,47),gold)
 poly([(15,29),(7,45),(19,48),(36,46),(29,29)],low)
 poly([(18,30),(12,45),(33,45),(27,30)],main)
 box((20,33,24,45),hi);box((14,44,33,45),gold)
 box((16,39,30,40),brown);box((21,39,24,40),gold)
 orb((9,12,34,33),low);orb((12,14,35,32),face)
 if mage:
  poly([(6,16),(15,5),(23,2),(32,3),(27,6),(32,15)],main)
  poly([(8,15),(16,6),(23,3),(19,8),(16,15)],hi)
  poly([(10,11),(30,10),(32,15),(8,16)],low)
  box((11,13,31,14),gold)
  poly([(2,18),(11,15),(32,14),(39,17),(37,19),(9,20),(2,19)],main)
  box((7,19,36,20),low);star(23,13,cream)
  for x in (10,28):
   poly([(x,18),(x+2,12),(x+6,18)],ink);box((x+2,16,x+3,17),pink)
  poly([(9,22),(18,21),(13,29),(11,30)],brown)
  box((40,22,41,49),brown)
  poly([(40,22),(34,15),(36,10),(38,13),(40,5),(45,11),(46,16)],'#e86047')
  orb((37,12,44,19),gold);star(41,16,cream)
 else:
  orb((8,6,35,27),main);orb((12,12,34,31),gold);orb((13,15,34,31),face)
  for x in [8,28]:
   poly([(x,13),(x+2,4),(x+7,11)],main)
   box((x+2,8,x+3,10),pink)
  box((21,6,23,13),trim);box((18,8,26,10),trim)
  poly([(11,18),(20,15),(16,22),(12,26)],'#c48153')
  box((40,21,41,49),brown)
  orb((35,10,46,22),gold);orb((36,11,45,20),cream)
  box((40,12,41,19),trim);box((37,15,44,16),trim)
 for x in [18,29]:
  box((x,23,x+1,26),ink);box((x-2,27,x+1,28),pink)
 box((24,27,25,28),brown)
 for x in [9,29]:
  orb((x,32,x+8,39),main);box((x+5,35,x+8,39),gold)
 box((38,35,42,38),face);box((39,23,42,25),gold)
 poly([(12,30),(23,33),(32,30),(28,35),(20,36)],trim)
 star(23,35,gold)
 box((7,35,15,43),brown);box((8,36,14,41),trim);star(11,39,cream)
 out=Image.new('RGBA',im.size); mask=im.getchannel('A')
 for dx,dy in [(0,1),(1,0),(-1,0),(0,-1)]:out.paste(ink,(dx,dy,50+dx,54+dy),mask)
 out.alpha_composite(im);check(out, name+'.png')
