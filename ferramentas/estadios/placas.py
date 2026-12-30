# Placas, faixas, letreiros, cadeiras e alambrado dos estadios. So nomes inventados, os mesmos da cidade do jogo.
# uso, na raiz do repositorio: python3 ferramentas/estadios/placas.py
import json, subprocess
import numpy as np
from PIL import Image, ImageDraw, ImageFont
D='platform/android/app/src/main/assets/media/estadios/'; F='platform/android/app/src/main/assets/media/fonts/alegreya/AlegreyaSansSC-Black.ttf'
E={e['id']:e['nome'].upper() for e in json.loads(subprocess.check_output(['node','ferramentas/universo.mjs','--json']))['estadios']} # nome de estadio vem do universo
W=1024; im=Image.new('RGB',(W,W),(20,30,50)); d=ImageDraw.Draw(im); R={}
def texto(x,y,w,h,t,cor,k=.78):
    s=int(h*k); 
    while True:
        f=ImageFont.truetype(F,s); b=d.textbbox((0,0),t,font=f)
        if b[2]-b[0]<w*.92 or s<8: break
        s-=1
    d.text((x+(w-b[2]-b[0])/2,y+(h-b[3]-b[1])/2),t,font=f,fill=cor)
def placa(nome,x,y,w,h,t,fundo,cor,det=None,k=.78):
    d.rectangle((x,y,x+w-1,y+h-1),fill=fundo)
    if det: d.rectangle((x,y,x+h*.35,y+h-1),fill=det); d.rectangle((x+w-h*.35,y,x+w-1,y+h-1),fill=det)
    texto(x+(h*.4 if det else 0),y,w-(h*.8 if det else 0),h,t,cor,k); R[nome]=(x/W,y/W,w/W,h/W)
ADS=[('PADARIA DA ROSANA','#f4e7c8','#7a2e14','#c9732b'),('LOJA BOLA CHEIA','#1746b5','#ffffff','#ffc928'),('FERRO VELHO ACADEMIA','#15161c','#ffc928','#d0402f'),('CANTINA DA NONA','#f4f4f0','#1f8a4c','#d0402f'),('MERCADO BOM PREÇO','#d0402f','#ffffff','#ffc928'),('ARAÇÁ SHOPPING','#5b2f8f','#ffffff','#6fb7e8'),('CLÍNICA DO BAIRRO','#e8f4f8','#1b6f8f','#6fb7e8'),('FLIPER DO ZECA','#15161c','#6fe8c0','#e86a9a'),('VIAÇÃO SERRA AZUL','#1b3f78','#ffffff','#e8742c'),('REFRI TUBAÍNA ARAÇÁ','#e8742c','#ffffff','#7a1f2b'),('BANCO DO VALE','#0f5a43','#ffffff','#ffc928'),('CAFÉ PORTO MARLIM','#3a2316','#f4e7c8','#c98d62'),('RÁDIO VALE 98 FM','#ffc928','#15161c','#d0402f'),('TINTAS ARCO','#f4f4f0','#1746b5','#d0402f'),('PRADO ATLETAS','#23252e','#ffffff','#8a8f98'),('JORNAL DO ARAÇÁ','#ffffff','#15161c','#15161c')]
for i,(t,a,b,c) in enumerate(ADS): placa(f'ad{i}',i%2*512,i//2*64,512,64,t,a,b,c)
placa('municipal',0,512,1024,96,E['br_municipal_nova_araca'],'#f4f4f0','#1746b5')
placa('arena',0,608,1024,96,E['br_arena_litoral'],'#10243a','#ffffff')
placa('vila',0,704,512,96,E['br_campo_da_vila'],'#f4f4f0','#d0402f'); placa('ct',512,704,512,96,E['br_ct_pinhal_alto'].replace('DO ',''),'#1746b5','#ffc928')
for i,(t,a,b) in enumerate((('RAÇA E CORAÇÃO','#ffc928','#1746b5'),('VAMOS, PINHAL!','#1746b5','#ffc928'),('AQUI É NOVA ARAÇÁ','#f4f4f0','#1746b5'),('MAR AZUL, CORAÇÃO BRANCO','#1746b5','#ffffff'))): placa(f'faixa{i}',i%2*512,800+i//2*64,512,64,t,a,b,None,.7)
# telao: desenho do escudo entre listras, sem placar (o placar de verdade fica na tela)
x,y,w,h=0,928,256,96; d.rectangle((x,y,x+w-1,y+h-1),fill='#0b1a30')
for k in range(0,w,16): d.line((x+k,y+h,x+k+60,y),fill='#143256',width=5)
texto(x,y,w,h,'VAMOS JOGAR','#ffffff',.5); R['telao']=(x/W,y/W,w/W,h/W)
placa('bar',256,928,256,48,'BAR DA VILA','#d0402f','#ffffff'); placa('vest',256,976,256,48,'VESTIÁRIO','#f4f4f0','#15161c'); placa('entra',512,928,256,48,'ENTRADA','#1746b5','#ffffff'); placa('setor',512,976,256,48,'ARQUIBANCADA','#ffc928','#15161c'); d.rectangle((768,928,1023,1023),fill='#ffffff'); R['branco']=(800/W,960/W,16/W,16/W)
im.save(D+'placas.png',optimize=True)
# cadeira de plastico vista de frente, tom neutro (a cor vem do setor): 4 por azulejo
q=Image.new('RGB',(256,64),(70,70,74)); e=ImageDraw.Draw(q)
for i in range(4):
    a=i*64+5; e.rounded_rectangle((a,6,a+53,46),7,fill=(226,226,226)); e.rounded_rectangle((a+3,9,a+50,30),6,fill=(245,245,245)); e.rectangle((a+2,44,a+51,56),fill=(196,196,196)); e.rectangle((a+20,16,a+33,19),fill=(150,150,150)); e.rectangle((a,57,a+53,63),fill=(48,48,52))
q.save(D+'cadeiras.png',optimize=True)
# alambrado
g=np.zeros((64,64,4),np.uint8); yy,xx=np.mgrid[0:64,0:64]; k=np.minimum(np.abs((xx+yy)%32-16),np.abs((xx-yy)%32-16)); g[...,:3]=(182,188,190); g[...,3]=np.clip((2.5-k)*110,0,255)
Image.fromarray(g).save(D+'grade.png',optimize=True)
if __name__!='__main__': pass
