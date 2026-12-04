import sys
from PIL import Image, ImageDraw, ImageFont
a=Image.open(sys.argv[1]); b=Image.open(sys.argv[2]); out=sys.argv[3]; title=sys.argv[4]
pad=40*2; th=60
W=max(a.width,b.width+2*pad); H=a.height+b.height+th+3*pad
im=Image.new('RGB',(W,H),'white'); im.paste(a,(0,0))
y0=a.height+pad
d=ImageDraw.Draw(im)
f=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf',26)
# frame "sd"
x0=pad//2; x1=b.width+pad+pad//2; y1=y0+th+b.height+pad//2
d.rectangle([x0,y0,x1,y1],outline='#333',width=3)
tw=d.textlength(title,font=f)
d.polygon([(x0,y0),(x0+tw+40,y0),(x0+tw+40,y0+34),(x0+tw+24,y0+52),(x0,y0+52)],outline='#333',fill='white',width=3)
d.text((x0+12,y0+10),title,font=f,fill='black')
im.paste(b,(pad,y0+th))
im.save(out); print(out, im.size)
