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
# Jogos fora da regiao do Pinhal: a mesma folha, nos mesmos lugares, com anuncios e faixas de cada pais e sem nome de estadio
LA={'br':([('REFRI TUBAÍNA ARAÇÁ','#e8742c','#ffffff','#7a1f2b'),('BANCO DO VALE','#0f5a43','#ffffff','#ffc928'),('TINTAS ARCO','#f4f4f0','#1746b5','#d0402f'),('CAFÉ PORTO MARLIM','#3a2316','#f4e7c8','#c98d62'),('VIAÇÃO SERRA AZUL','#1b3f78','#ffffff','#e8742c'),('BISCOITO JANGADA','#ffc928','#7a1f2b','#d0402f'),('TELHAS IPÊ','#7a2e14','#f4e7c8','#ffc928'),('PLACAR NACIONAL','#15161c','#ffffff','#d0402f')],'ESTÁDIO','CAMPEONATO NACIONAL',['A TORCIDA É O 12º','ATÉ O ÚLTIMO MINUTO','JUNTOS EM TODO LUGAR','CANTA QUE ELES CORREM'],('BAR','VESTIÁRIO','ENTRADA','ARQUIBANCADA'),'VAMOS JOGAR'),
'es':([('ACEITES EL OLIVAR ALTO','#5b6b2a','#f4e7c8','#ffc928'),('BANCO DE RIBERA','#16264f','#ffffff','#d9a93a'),('CAFÉ LA PLAZUELA','#3a2316','#f4e7c8','#c98d62'),('AZULEJOS HORNO VIEJO','#2456b8','#ffffff','#f4f4f0'),('AUTOBUSES MESETA','#d0402f','#ffffff','#ffc928'),('REFRESCOS CALA','#22b3b0','#ffffff','#f2745f'),('SEGUROS EL FARO','#f4f4f0','#16264f','#d0402f'),('DIARIO DEL BALÓN','#15161c','#ffffff','#e8742c')],'ESTADIO','LIGA ESPAÑOLA',['HASTA EL FINAL','SIEMPRE CONTIGO','ORGULLO DE BARRIO','JUGAMOS TODOS'],('BAR','VESTUARIO','ENTRADA','GRADA'),'A JUGAR'),
'en':([('MILLSTONE BREWERY TEA','#5f3b22','#f4e7c8','#c98d62'),('QUAY & SONS TOOLS','#16264f','#ffffff','#e8742c'),('RAINFORD UMBRELLAS','#15161c','#ffffff','#6fb7e8'),('PIER CHIPS','#ffc928','#15161c','#d0402f'),('NORTHGATE BUILDING SOC.','#0f5a43','#ffffff','#ffc928'),('LOOM LANE KNITWEAR','#6a2a7a','#f1e6cf','#f4f4f0'),('THE TOUCHLINE','#ffffff','#15161c','#d0402f'),('CANAL SIDE COACHES','#1b6f8f','#ffffff','#ffc928')],'THE GROUND','ENGLISH LEAGUE',['SING FOR THE LADS','HOME AND AWAY','TOGETHER ALWAYS','PRIDE OF THE TOWN'],('TEA BAR','DRESSING ROOM','ENTRANCE','STAND'),'KICK OFF')}
certo=dict(R)
for pais,(ads,est,liga,fx,pl,tel) in LA.items():
    im=Image.new('RGB',(W,W),(20,30,50)); d=ImageDraw.Draw(im)
    for i in range(16): t,a,b,c=ads[(i+i//8)%8]; placa(f'ad{i}',i%2*512,i//2*64,512,64,t,a,b,c)
    placa('municipal',0,512,1024,96,est,'#f4f4f0','#23252e'); placa('arena',0,608,1024,96,liga,'#10243a','#ffffff'); placa('vila',0,704,512,96,est,'#f4f4f0','#23252e'); placa('ct',512,704,512,96,{'br':'CENTRO DE TREINAMENTO','es':'CIUDAD DEPORTIVA','en':'TRAINING GROUND'}[pais],'#23252e','#ffffff')
    for i,(t,a,b) in enumerate(zip(fx,('#23252e','#f4f4f0','#d0402f','#f4f4f0'),('#ffffff','#23252e','#ffffff','#1746b5'))): placa(f'faixa{i}',i%2*512,800+i//2*64,512,64,t,a,b,None,.7)
    x,y,w,h=0,928,256,96; d.rectangle((x,y,x+w-1,y+h-1),fill='#0b1a30')
    for k in range(0,w,16): d.line((x+k,y+h,x+k+60,y),fill='#143256',width=5)
    texto(x,y,w,h,tel,'#ffffff',.5)
    placa('bar',256,928,256,48,pl[0],'#d0402f','#ffffff'); placa('vest',256,976,256,48,pl[1],'#f4f4f0','#15161c'); placa('entra',512,928,256,48,pl[2],'#1746b5','#ffffff'); placa('setor',512,976,256,48,pl[3],'#ffc928','#15161c'); d.rectangle((768,928,1023,1023),fill='#ffffff')
    im.save(D+f'placas_{pais}.png',optimize=True)
assert all(R[k]==certo[k] for k in certo) # os mesmos lugares na folha
# escudo neutro, para clube que ainda nao tem o dele
e=Image.new('RGBA',(256,256),(0,0,0,0)); q=ImageDraw.Draw(e); pt=lambda k:[(128+x*k,128+y*k) for x,y in ((-92,-100),(92,-100),(92,10),(60,70),(0,112),(-60,70),(-92,10))]; q.polygon(pt(1),fill='#23252e'); q.polygon(pt(.9),fill='#f4f1e6'); q.polygon(pt(.8),fill='#8a8f98'); q.ellipse((88,78,168,158),fill='#f4f1e6',outline='#23252e',width=6); e.resize((128,128),Image.LANCZOS).save('platform/android/app/src/main/assets/databases/default/clubes/neutro_logo.png',optimize=True)
# cadeira de plastico vista de frente, tom neutro (a cor vem do setor): 4 por azulejo
q=Image.new('RGB',(256,64),(70,70,74)); e=ImageDraw.Draw(q)
for i in range(4):
    a=i*64+5; e.rounded_rectangle((a,6,a+53,46),7,fill=(226,226,226)); e.rounded_rectangle((a+3,9,a+50,30),6,fill=(245,245,245)); e.rectangle((a+2,44,a+51,56),fill=(196,196,196)); e.rectangle((a+20,16,a+33,19),fill=(150,150,150)); e.rectangle((a,57,a+53,63),fill=(48,48,52))
q.save(D+'cadeiras.png',optimize=True)
# alambrado
g=np.zeros((64,64,4),np.uint8); yy,xx=np.mgrid[0:64,0:64]; k=np.minimum(np.abs((xx+yy)%32-16),np.abs((xx-yy)%32-16)); g[...,:3]=(182,188,190); g[...,3]=np.clip((2.5-k)*110,0,255)
Image.fromarray(g).save(D+'grade.png',optimize=True)
if __name__!='__main__': pass
