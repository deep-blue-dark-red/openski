#!/bin/zsh
# compare.sh SAMPLES preset[:key=value,...] ... : render presets and stack each under its reference photograph (build/cmp_*.png)
cd "${0:h}/.."; N=$1; shift; ./openski --photo "$@" --samples $N 2>&1 | grep -v "terrain\|shaders\|trees\|renderer ready" || exit 1
uv run -q --with pillow python - "$@" <<'P'
import sys, os; from PIL import Image
R={'corduroy':'ski-resort_lake-louise-mountain-resort_n4811-55892-1_raw.jpg','larch':'ski-resort_lake-louise-mountain-resort_n4811-55895-1_raw.jpg','peaks':'ski0118_tra1_lakelouise_courtesyreubenkrabbe.webp','powder':'614690f2-ad38-44e8-891b-0220f5f57c31.webp','chair':'b12602ab2b568a91d9d2667d0c6eccef9d1e6ec2-6000x4000.jpg'}
K={'crystal':'A-Beginners-Path-to-Progression-at-Kicking-Horse-5.jpg','cpr':'Trent-26-HR.jpg','cornice':'Trent-26-HR.jpg','ribs':'Trent-18-HR-e1558725668417.avif','dusk':'best-140120-2114.jpg'}
B={'heaven':'GettyImages-905763564-scaled.webp','aerial':'aerial-whistler.jpg.webp','peak2peak':'peak2peak-gondola-whistler-blackcomb.jpg','rendezvous':'whistler-blackcomb-aerial-shot-matthew-sylvestre-medium.jpg;w=960'}
J={'corbets':'03.webp','tram':'jackson-hole-tram.jpg','couloir':'IMG_2772-960x1280.jpg','massif':'Jackson-Hole-Skier-1536x1024.jpeg'}
S={'hidden':'Snowbird_Tram_at_Hidden_Peak.jpg'}
for a in sys.argv[1:]:
    n=a.split(':')[0]; r=Image.open(f'build/{n}.png').convert('RGB'); q=Image.open('examples/kickinghorse/'+K[n] if n in K else 'examples/whistlerblackcomb/'+B[n] if n in B else 'examples/jacksonhole/'+J[n] if n in J else 'examples/snowbirdandalta/'+S[n] if n in S else 'examples/lakelouise/'+R[n]).convert('RGB'); w=1000; h=r.height*w//r.width; side=h>800; o=Image.new('RGB',(w*2+6,h) if side else (w,h*2+6),(255,0,0)); o.paste(q.resize((w,h),Image.LANCZOS),(0,0)); o.paste(r.resize((w,h),Image.LANCZOS),(w+6,0) if side else (0,h+6)); o.save(f'build/cmp_{n}.png')
P
