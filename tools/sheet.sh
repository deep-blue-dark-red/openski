#!/bin/zsh
# sheet.sh OUT COLS WIDTH images... : contact sheet of rendered images, labelled with their names
cd "${0:h}/.."; uv run -q --with pillow python - "$@" <<'P'
import sys,os; from PIL import Image,ImageDraw
out,c,w=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]); I=[(os.path.basename(p)[:-4],Image.open(p).convert('RGB')) for p in sys.argv[4:]]; I=[(n,i.resize((w,i.height*w//i.width),Image.LANCZOS)) for n,i in I]; h=max(i.height for _,i in I); o=Image.new('RGB',(c*(w+4),((len(I)+c-1)//c)*(h+4)))
for k,(n,i) in enumerate(I): ImageDraw.Draw(i).text((6,6),n,fill=(255,0,0)); o.paste(i,((k%c)*(w+4),(k//c)*(h+4)))
o.save(out)
P
