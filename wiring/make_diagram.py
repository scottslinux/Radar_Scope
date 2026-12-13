import os,re,sys,zipfile
OLD,OUT=sys.argv[1],sys.argv[2]
files={}
def old(n): return open(os.path.join(OLD,n),encoding='utf-8').read()
FE='adafruit_4f171bb918411ebeca4b679018d6f93b_1'
files[f'part.{FE}.fzp']=old(f'part.{FE}.fzp')
for v in('breadboard','schematic','pcb','icon'): files[f'svg.{v}.{FE}_{v}.svg']=old(f'svg.{v}.{FE}_{v}.svg')
OF=FE; FE='RadarScope_Feather_ESP32S3'      # own copy: the original's breadboard layer is misnamed "icon"
files={k.replace(OF,FE):t for k,t in files.items()}
files[f'part.{FE}.fzp']=files[f'part.{FE}.fzp'].replace(OF,FE)
bk=f'svg.breadboard.{FE}_breadboard.svg'
assert files[bk].count('id="icon"')==1 and 'id="breadboard"' not in files[bk]
t=files[bk].replace('id="icon"','id="board"'); i=t.rindex('</desc>')+7; j=t.rindex('</svg>')
files[bk]=t[:i]+'<g id="breadboard">'+t[i:j]+'</g>'+t[j:]
F='font-family="Droid Sans, sans-serif"'

def sch_symbol(w,top,bottom,pins,title,sub,right):
    """pins: {connector:(label,y)} in px at 90 dpi, y relative to symbol top"""
    h=bottom-top; s=f'<svg xmlns="http://www.w3.org/2000/svg" version="1.1" width="{w/90}in" height="{h/90}in" viewBox="0 0 {w} {h}"><g id="schematic">'
    bx=0 if right else 18
    s+=f'<rect x="{bx+.5}" y="0.5" width="{w-19}" height="{h-1}" fill="#fff" stroke="#000" stroke-width="1"/>'
    for c,(lab,y) in pins.items():
        y-=top; tip=w if right else 0; inner=w-18 if right else 18
        s+=f'<line id="{c}pin" x1="{inner}" y1="{y}" x2="{tip}" y2="{y}" stroke="#555" stroke-width="0.9"/><rect id="{c}terminal" x="{tip-.05}" y="{y-.05}" width="0.1" height="0.1" fill="none"/>'
        s+=f'<text x="{inner-4 if right else inner+4}" y="{y+2}" {F} font-size="5.5" fill="#444" text-anchor="{"end" if right else "start"}">{lab}</text>'
    tx=(w-18)*.38 if right else 18+(w-18)*.64
    s+=f'<text x="{tx}" y="{h/2}" {F} font-size="7" font-weight="bold" text-anchor="middle">{title}</text><text x="{tx}" y="{h/2+9}" {F} font-size="5" text-anchor="middle">{sub}</text></g></svg>'
    return s

def fzp(mid,title,label,desc,pins,props):
    s=f'<?xml version="1.0" encoding="UTF-8"?>\n<module moduleId="{mid}" referenceFile="{mid}.fzp" fritzingVersion="1.0.4"><version>1</version><author>Radar_Scope</author><title>{title}</title><label>{label}</label><date>2026-12-07</date><tags/><properties><property name="family">{title}</property>'
    s+=''.join(f'<property name="{k}">{v}</property>' for k,v in props.items())
    s+=f'</properties><description>{desc}</description><views>'
    s+=f'<iconView><layers image="breadboard/{mid}_breadboard.svg"><layer layerId="icon"/></layers></iconView><breadboardView><layers image="breadboard/{mid}_breadboard.svg"><layer layerId="breadboard"/></layers></breadboardView><schematicView><layers image="schematic/{mid}_schematic.svg"><layer layerId="schematic"/></layers></schematicView><pcbView><layers image="pcb/{mid}_pcb.svg"><layer layerId="silkscreen"/><layer layerId="copper0"/><layer layerId="copper1"/></layers></pcbView></views><connectors>'
    for i,n in enumerate(pins):
        c=f'connector{i}'
        s+=f'<connector id="{c}" type="male" name="{n}"><description>{n}</description><views><breadboardView><p layer="breadboard" svgId="{c}pin"/></breadboardView><schematicView><p layer="schematic" svgId="{c}pin" terminalId="{c}terminal"/></schematicView><pcbView><p layer="copper0" svgId="{c}pin"/><p layer="copper1" svgId="{c}pin"/></pcbView></views></connector>'
    return s+'</connectors></module>'
def pcb(n,w,h,x0,y):
    s=f'<svg xmlns="http://www.w3.org/2000/svg" width="{w/90}in" height="{h/90}in" viewBox="0 0 {w} {h}"><g id="silkscreen"><rect x="1" y="1" width="{w-2}" height="{h-2}" fill="none" stroke="#000" stroke-width="0.8"/></g><g id="copper1"><g id="copper0">'
    return s+''.join(f'<circle id="connector{i}pin" cx="{x0+9*i}" cy="{y}" r="2.6" fill="none" stroke="#f7bd13" stroke-width="1.6"/>' for i in range(n))+'</g></g></svg>'

# ---- 3.5" display, seen from the front (all px at 90 dpi)
DI='RadarScope_MSP3526_front'
dp=['VCC','GND','LCD_CS','LCD_RST','LCD_RS','SDI(MOSI)','SCK','LED','SDO(MISO)','CTP_SCL','CTP_RST','CTP_SDA','CTP_INT','SD_CS']
W,H,PX,PY=198,352,40.5,341
s=f'<svg xmlns="http://www.w3.org/2000/svg" width="{W/90}in" height="{H/90}in" viewBox="0 0 {W} {H}"><g id="breadboard"><rect x="1" y="1" width="{W-2}" height="{H-2}" rx="7" fill="#17675d" stroke="#0e3833" stroke-width="2"/><rect x="5" y="5" width="{W-10}" height="268" rx="5" fill="#11161c" stroke="#90a5ac" stroke-width="1.5"/><rect x="13" y="13" width="{W-26}" height="248" fill="#05090d"/>'
for r in(25,50,75): s+=f'<circle cx="99" cy="105" r="{r}" fill="none" stroke="#1f5f3a" stroke-width="1"/>'
s+=f'<g {F} text-anchor="middle" fill="#35da97"><text x="99" y="205" font-size="12" font-weight="bold">3.5" IPS TFT (MSP3526)</text><text x="99" y="221" font-size="10">ST7796U 480 x 320</text><text x="99" y="236" font-size="10">Touch: FT6336U (I2C)</text><text x="99" y="252" font-size="8" fill="#b6dcd4">FRONT VIEW</text></g>'
for i,n in enumerate(dp):
    x=PX+9*i
    s+=f'<circle id="connector{i}pin" cx="{x}" cy="{PY}" r="2.7" fill="#dcbf6a" stroke="#8d713c" stroke-width="0.8"/><text transform="translate({x+2.3} {PY-6}) rotate(-90)" {F} font-size="7" font-weight="bold" fill="#fff">{n}</text>'
files[f'svg.breadboard.{DI}_breadboard.svg']=s+'</g></svg>'
dy={2:54,3:63,4:72,7:81,10:90,12:99,11:117,9:126,0:36,8:207,5:216,6:225,13:234,1:252}
files[f'svg.schematic.{DI}_schematic.svg']=sch_symbol(162,18,270,{f'connector{k}':(dp[k],v) for k,v in dy.items()},'3.5" TFT (MSP3526)','ST7796U + FT6336U touch',False)
files[f'svg.pcb.{DI}_pcb.svg']=pcb(14,W,H,PX,PY)
files[f'part.{DI}.fzp']=fzp(DI,'MSP3526 3.5in ST7796 display, front view','DISPLAY','3.5 inch 480x320 ST7796U display with FT6336U capacitive touch, drawn from the front',dp,{'part number':'MSP3526','variant':'front view'})

# ---- round display: same picture, symbol with its pins on the right
RO='RadarScope_GC9A01_round'; OR='DIYables-Round-TFT-1.28_1'
rp=['RST','CS','DC','SDA','SCL','GND','VCC']
for v in('breadboard','pcb'): files[f'svg.{v}.{RO}_{v}.svg']=old(f'svg.{v}.{OR}_{v}.svg')
ry={6:36,0:54,1:63,2:72,3:99,4:108,5:126}
files[f'svg.schematic.{RO}_schematic.svg']=sch_symbol(126,18,140.4,{f'connector{k}':(rp[k],v) for k,v in ry.items()},'1.28" Round','GC9A01 240 x 240',True)
files[f'part.{RO}.fzp']=old(f'part.{OR}.fzp').replace(f'moduleId="{OR}" referenceFile="{OR}.fzp"',f'moduleId="{RO}" referenceFile="{RO}.fzp"').replace(f'/{OR}_',f'/{RO}_').replace('variant 1','symbol pins right')

# ---- touch button
BU='RadarScope_touch_button'; bp=['GND','I/O','VCC']
s=f'<svg xmlns="http://www.w3.org/2000/svg" width="{54/90}in" height="{72/90}in" viewBox="0 0 54 72"><g id="breadboard"><rect x="0.7" y="0.7" width="52.6" height="70.6" rx="3" fill="#1c4fa0" stroke="#12346b" stroke-width="1.2"/><circle cx="27" cy="46" r="17" fill="#2a66c4" stroke="#fff" stroke-width="1"/><text x="27" y="48.5" {F} font-size="8" font-weight="bold" fill="#fff" text-anchor="middle">TOUCH</text>'
for i,n in enumerate(bp): s+=f'<circle id="connector{i}pin" cx="{18+9*i}" cy="8" r="2.7" fill="#dcbf6a" stroke="#8d713c" stroke-width="0.8"/><text x="{[12,27,42][i]}" y="20" {F} font-size="6.5" font-weight="bold" fill="#fff" text-anchor="middle">{n}</text>'
files[f'svg.breadboard.{BU}_breadboard.svg']=s+'</g></svg>'
files[f'svg.schematic.{BU}_schematic.svg']=sch_symbol(126,144,180,{'connector2':('VCC',153),'connector1':('I/O',162),'connector0':('GND',171)},'Touch button','on/off',True)
files[f'svg.pcb.{BU}_pcb.svg']=pcb(3,54,72,18,8)
files[f'part.{BU}.fzp']=fzp(BU,'Capacitive touch button, 3 pin','BUTTON','Generic 3 pin capacitive touch button module. Output is HIGH while touched. Check the pin order printed on your own module.',bp,{'part number':'','variant':'3 pin, active high'})

# ---- 330 ohm resistor and red LED (rocker light)
RS='RadarScope_330R'; sp=['1','2']
s=f'<svg xmlns="http://www.w3.org/2000/svg" width="{36/90}in" height="{20/90}in" viewBox="0 0 36 20"><g id="breadboard"><line x1="3" y1="6" x2="33" y2="6" stroke="#9a9a9a" stroke-width="1.4"/><rect x="9" y="2.5" width="18" height="7" rx="3" fill="#d9c49a" stroke="#8d7a55" stroke-width="0.6"/>'
s+=''.join(f'<rect x="{x}" y="2.6" width="1.8" height="6.8" fill="{c}"/>' for x,c in((12,'#f08a00'),(15.5,'#f08a00'),(19,'#7a3d12'),(23.5,'#c8a23c')))
s+=''.join(f'<circle id="connector{i}pin" cx="{3+30*i}" cy="6" r="2.4" fill="#dcbf6a" stroke="#8d713c" stroke-width="0.8"/>' for i in range(2))
files[f'svg.breadboard.{RS}_breadboard.svg']=s+f'<text x="18" y="18" {F} font-size="6" font-weight="bold" fill="#333" text-anchor="middle">330 Ω</text></g></svg>'
s=f'<svg xmlns="http://www.w3.org/2000/svg" version="1.1" width="{36/90}in" height="{24/90}in" viewBox="0 0 36 24"><g id="schematic"><polyline points="9,15 11,12 14,18 17,12 20,18 23,12 26,18 27,15" fill="none" stroke="#000" stroke-width="0.9"/>'
s+='<line id="connector1pin" x1="0" y1="15" x2="9" y2="15" stroke="#555" stroke-width="0.9"/><rect id="connector1terminal" x="-0.05" y="14.95" width="0.1" height="0.1" fill="none"/><line id="connector0pin" x1="27" y1="15" x2="36" y2="15" stroke="#555" stroke-width="0.9"/><rect id="connector0terminal" x="35.95" y="14.95" width="0.1" height="0.1" fill="none"/>'
files[f'svg.schematic.{RS}_schematic.svg']=s+f'<text x="18" y="6" {F} font-size="5.5" font-weight="bold" text-anchor="middle">R1 330 Ω</text></g></svg>'
files[f'svg.pcb.{RS}_pcb.svg']=pcb(2,36,20,3,6).replace('cx="12"','cx="33"')
files[f'part.{RS}.fzp']=fzp(RS,'Resistor 330 ohm','R','330 ohm resistor, limits the rocker LED current to about 4 mA',sp,{'resistance':'330 Ω','variant':'1/4 W'})

LE='RadarScope_red_LED'; lp=['anode','cathode']
s=f'<svg xmlns="http://www.w3.org/2000/svg" width="{24/90}in" height="{46/90}in" viewBox="0 0 24 46"><g id="breadboard"><line x1="7.5" y1="4" x2="7.5" y2="26" stroke="#9a9a9a" stroke-width="1.3"/><line x1="16.5" y1="4" x2="16.5" y2="26" stroke="#9a9a9a" stroke-width="1.3"/>'
s+='<path d="M3,26 H21 V34 A9,9 0 0 1 3,34 Z" fill="#e8141c" stroke="#8a0c10" stroke-width="0.8"/><line x1="21" y1="26" x2="21" y2="38" stroke="#8a0c10" stroke-width="1.6"/><ellipse cx="9" cy="33" rx="2" ry="4" fill="#ff8a8f" opacity="0.7"/>'
s+=''.join(f'<circle id="connector{i}pin" cx="{7.5+9*i}" cy="4" r="2.4" fill="#dcbf6a" stroke="#8d713c" stroke-width="0.8"/>' for i in range(2))
files[f'svg.breadboard.{LE}_breadboard.svg']=s+f'<text x="5" y="17" {F} font-size="7" font-weight="bold" fill="#333" text-anchor="middle">+</text><text x="20.5" y="17" {F} font-size="7" font-weight="bold" fill="#333" text-anchor="middle">–</text></g></svg>'
s=f'<svg xmlns="http://www.w3.org/2000/svg" version="1.1" width="{36/90}in" height="{24/90}in" viewBox="0 0 36 24"><g id="schematic"><polygon points="23,10 23,20 14,15" fill="#fff" stroke="#000" stroke-width="0.9"/><line x1="14" y1="10" x2="14" y2="20" stroke="#000" stroke-width="0.9"/>'
s+='<line x1="17" y1="9" x2="13" y2="4" stroke="#000" stroke-width="0.6"/><polygon points="13,4 13.2,6.2 14.6,5.2" fill="#000"/><line x1="21" y1="9" x2="17" y2="4" stroke="#000" stroke-width="0.6"/><polygon points="17,4 17.2,6.2 18.6,5.2" fill="#000"/>'
s+='<line id="connector1pin" x1="0" y1="15" x2="14" y2="15" stroke="#555" stroke-width="0.9"/><rect id="connector1terminal" x="-0.05" y="14.95" width="0.1" height="0.1" fill="none"/><line id="connector0pin" x1="23" y1="15" x2="36" y2="15" stroke="#555" stroke-width="0.9"/><rect id="connector0terminal" x="35.95" y="14.95" width="0.1" height="0.1" fill="none"/>'
files[f'svg.schematic.{LE}_schematic.svg']=s+f'<text x="22" y="6" {F} font-size="5.5" font-weight="bold" text-anchor="start">LED1 red</text></g></svg>'
files[f'svg.pcb.{LE}_pcb.svg']=pcb(2,24,46,7.5,4)
files[f'part.{LE}.fzp']=fzp(LE,'Red LED, 3 or 5 mm','LED','Red LED behind the rocker. Long leg is the anode (+), the flat side of the rim is the cathode (–).',lp,{'color':'red','variant':'3 or 5 mm'})

# ================= layout =================
P={'F':(FE,'Feather ESP32-S3',100),'D':(DI,'3.5in display',101),'R':(RO,'Round display',102),'B':(BU,'On/off touch button',103),'S':(RS,'Rocker LED resistor',104),'L':(LE,'Rocker LED',105)}
fpin={'A4':'55','USB':'66','3V':'61','3Vb':'62','GND':'60','A0':'59','A1':'58','A2':'57','A3':'56','A5':'54','SCK':'53','MOSI':'52','MISO':'51','D13':'67','D12':'68','D11':'69','D10':'70','D9':'71','D6':'72','D5':'73','SCL':'74','SDA':'75'}
num=lambda p,n:'connector'+(fpin[n] if p=='F' else str({'D':dp,'R':rp,'B':bp,'S':sp,'L':lp}[p].index(n)))
FX,FY=0,480
pos={'bb':{'F':(FX,FY),'D':(53.55,0),'R':(290,591),'B':(57,737),'S':(117,722),'L':(155,741)},'sc':{'F':(0,0),'D':(198,18),'R':(-234,18),'B':(-234,144),'S':(-126,201),'L':(-180,201)}}
fs=files[f'svg.breadboard.{FE}_breadboard.svg']
def pin(v,p,n):
    ox,oy=pos[v][p]; c=num(p,n); k=int(c[9:])
    if v=='bb':
        if p=='F':
            m=re.search(r'<circle[^>]*cx="([\d.]+)" cy="([\d.]+)"[^>]*id="'+c+'pin"',fs); return ox+float(m[1])*1.25,oy+float(m[2])*1.25
        if p=='D': return ox+PX+9*k,oy+PY
        if p=='R': return ox+23.622*.09,oy+(432.661+100*k)*.09
        if p=='S': return ox+3+30*k,oy+6
        if p=='L': return ox+7.5+9*k,oy+4
        return ox+18+9*k,oy+8
    if p=='D': return 198,dy[k]
    if p=='R': return -108,ry[k]
    if p=='B': return -108,[171,162,153][k]
    if p=='S': return (-90,-126)[k],216
    if p=='L': return (-144,-180)[k],216
    if n in('3V','3Vb'): return 27,0
    if n=='GND': return 45,189
    if n=='USB': return 45,0
    L=dict(A0=54,A1=63,A2=72,A3=81,A4=90,A5=99,SCK=108,MOSI=117,MISO=126); R_=dict(D13=54,D12=63,D11=72,D10=81,D9=90,D6=99,D5=108,SDA=117,SCL=126)
    return (0,L[n]) if n in L else (99,R_[n])
RED,V33,BLK='#cc1414','#ff8fa3','#404040'     # 5 V, 3.3 V, ground
col={'D13':'#ef6100','D12':'#ab58a2','D11':'#418dd9','D10':'#9acd00','D9':'#8c3b00','D6':'#00a0a0','SCL':'#f2c600','SDA':'#25cc35','SCK':'#7a3db8','MOSI':'#1f6fd0','MISO':'#7a7a7a','A0':'#ab58a2','A1':'#ef6100','A2':'#418dd9','A5':'#25cc35','D5':'#e000c8','A3':'#00a0a0','A4':'#6b8e23'}
sig=[('D13','D','LCD_CS'),('D12','D','LCD_RST'),('D11','D','LCD_RS'),('D10','D','LED'),('D9','D','CTP_RST'),('D6','D','CTP_INT'),('SCL','D','CTP_SCL'),('SDA','D','CTP_SDA'),
     ('SCK','D','SCK'),('MOSI','D','SDI(MOSI)'),('MISO','D','SDO(MISO)'),('D5','R','SCL'),('A5','R','SDA'),('A1','R','CS'),('A2','R','DC'),('A0','R','RST'),('A3','B','I/O'),('A4','S','1')]
runs={'bb':[],'sc':[]}   # (color, startnode, [points], endnode)
def hv(*pts): return list(pts)
rowtop=dict(D13=391,D12=398,D11=405,D10=412,D9=419,D6=426,SCL=433,SDA=440)
spi={'MISO':(370,262,585),'SCK':(377,269,599),'MOSI':(384,276,592)}
for f,p,n in sig:
    a,b=('F',f),(p,n); ax,ay=pin('bb',*a); bx,by=pin('bb',*b)
    if f in rowtop: pts=[(ax,rowtop[f]),(bx,rowtop[f])]
    elif f in spi: t,c,u=spi[f]; pts=[(ax,u),(c,u),(c,t),(bx,t)]
    elif f=='D5': pts=[(ax,450),(250,450),(250,by)]
    elif f=='A3': pts=[(ax,702),(bx,702)]
    elif f=='A4': pts=[(ax,by)]
    else: pts=[(ax,by)]
    runs['bb'].append((col[f],a,pts,b))
    ax,ay=pin('sc',*a); bx,by=pin('sc',*b)
    if f in('SCK','MOSI','MISO'): c={'MISO':-9,'MOSI':-18,'SCK':-27}[f]; pts=[(c,ay),(c,by)]
    elif f=='D5': pts=[(117,108),(117,198),(-45,198),(-45,108)]
    elif f=='A3': pts=[(-63,81),(-63,162)]
    elif f=='A4': pts=[(-72,90),(-72,216)]
    else: pts=[]
    runs['sc'].append((col[f],a,pts,b))
X=lambda n:pin('bb','F',n)[0]
J={'bb':{'g1':(X('GND'),592),'g2':(X('GND'),pin('bb','R','GND')[1]),'v2':(X('3V'),pin('bb','R','VCC')[1]),'g4':(171.5,pin('bb','R','GND')[1])},
   'sc':{'g1':(45,252),'g3':(-54,252),'g2':(-54,171),'v1':(27,-18),'v2':(-81,36)}}
dv,dg=pin('bb','D','VCC')[0],pin('bb','D','GND')[0]; bv,bg=pin('bb','B','VCC')[0],pin('bb','B','GND')[0]
runs['bb']+=[(RED,('F','USB'),[(X('USB'),380),(dv,380)],('D','VCC')),
 (BLK,('F','GND'),[],'g1'),(BLK,'g1',[(-20,592),(-20,370),(dg,370)],('D','GND')),(BLK,'g1',[],'g2'),(BLK,'g2',[],'g4'),(BLK,'g4',[],('R','GND')),(BLK,'g2',[(X('GND'),711),(bg,711)],('B','GND')),
 (V33,('F','3V'),[],'v2'),(V33,'v2',[],('R','VCC')),(V33,'v2',[(X('3V'),720),(bv,720)],('B','VCC'))]
runs['sc']+=[(RED,('F','USB'),[(45,-18),(180,-18),(180,36)],('D','VCC')),(V33,('F','3V'),[(27,-18),(-81,-18)],'v2'),(V33,'v2',[],('R','VCC')),(V33,'v2',[(-81,153)],('B','VCC')),
 (BLK,('F','GND'),[],'g1'),(BLK,'g1',[],('D','GND')),(BLK,'g1',[],'g3'),(BLK,'g3',[],'g2'),(BLK,'g2',[],('B','GND')),(BLK,'g2',[(-54,126)],('R','GND'))]

# rocker LED: resistor -> anode, cathode -> ground
LV=col['A4']
runs['bb']+=[(LV,('S','2'),[(162.5,728)],('L','anode')),(BLK,('L','cathode'),[],'g4')]
runs['sc']+=[(LV,('S','2'),[],('L','anode')),(BLK,('L','cathode'),[(-198,216),(-198,252)],'g3')]

wires=[];pc={}   # pc[(view,part,conn)] -> connects
mi=1000
for v in('bb','sc'):
    ends={}
    for c,a,pts,b in runs[v]:
        loc=lambda n:J[v][n] if isinstance(n,str) else pin(v,*n)
        nodes=[a]+[f'_{len(wires)}_{i}' for i in range(len(pts))]+[b]; xy=[loc(a)]+pts+[loc(b)]
        for i in range(len(nodes)-1):
            if max(abs(xy[i][0]-xy[i+1][0]),abs(xy[i][1]-xy[i+1][1]))<.01: raise SystemExit(f'zero wire {a}{b}{i}')
            w=dict(id=mi,v=v,c=c,a=xy[i],b=xy[i+1],n=(nodes[i],nodes[i+1])); mi+=1; wires.append(w)
            for e in(0,1): ends.setdefault(w['n'][e],[]).append((w['id'],e))
    for w in wires:
        if w['v']!=v: continue
        w['con']=[]
        for e in(0,1):
            n=w['n'][e]; lay='breadboardWire' if v=='bb' else 'schematicTrace'
            cs=[(f'connector{x[1]}',x[0],lay) for x in ends[n] if x!=(w['id'],e)]
            if not isinstance(n,str):
                cs=[(num(*n),P[n[0]][2],'breadboard' if v=='bb' else 'schematic')]; pc.setdefault((v,n[0],num(*n)),[]).append((f'connector{e}',w['id'],lay))
            w['con'].append(cs)
def conns(d,lay): return '<connectors>'+''.join(f'<connector connectorId="{c}" layer="{lay}"><geometry x="0" y="0"/><connects>'+''.join(f'<connect connectorId="{a}" modelIndex="{b}" layer="{l}"/>' for a,b,l in cs)+'</connects></connector>' for c,cs in d)+'</connectors>'
s='<?xml version="1.0" encoding="UTF-8"?>\n<module fritzingVersion="1.0.8"><views><view name="breadboardView" backgroundColor="#ffffff" gridSize="0.1in" showGrid="0" alignToGrid="0" viewFromBelow="0" colorWiresByLength="0"/><view name="schematicView" backgroundColor="#ffffff" gridSize="0.1in" showGrid="0" alignToGrid="1" viewFromBelow="0"/><view name="pcbView" backgroundColor="#333333" gridSize="0.1in" showGrid="1" alignToGrid="1" viewFromBelow="0"/></views><instances>\n'
for k,(p,(m,t,i)) in enumerate(P.items()):
    s+=f'<instance moduleIdRef="{m}" modelIndex="{i}" path="{m}.fzp"><title>{t}</title><views>'
    for v,tag,lay in(('bb','breadboardView','breadboard'),('sc','schematicView','schematic')):
        x,y=pos[v][p]; s+=f'<{tag} layer="{lay}"><geometry z="{2.5+k*.001}" x="{x}" y="{y}"/>'+conns([(c,cs) for (vv,pp,c),cs in pc.items() if (vv,pp)==(v,p)],lay)+f'</{tag}>'
    s+=f'<pcbView layer="copper0"><geometry z="{5.5+k*.001}" x="{k*260}" y="0"/></pcbView></views></instance>\n'
for k,w in enumerate(wires):
    tag,lay,fl,mils=('breadboardView','breadboardWire',64,'22.2222') if w['v']=='bb' else ('schematicView','schematicTrace',128,'9.7222')
    (x,y),(x2,y2)=w['a'],w['b']
    s+=f'<instance moduleIdRef="WireModuleID" modelIndex="{w["id"]}" path=":/resources/parts/core/wire.fzp"><title>Wire{k+1}</title><views><{tag} layer="{lay}"><geometry z="{3.5+k*.001:.3f}" x="{x:.4f}" y="{y:.4f}" x1="0" y1="0" x2="{x2-x:.4f}" y2="{y2-y:.4f}" wireFlags="{fl}"/><wireExtras mils="{mils}" color="{w["c"]}" opacity="1" banded="0"/>{conns([(f"connector{e}",w["con"][e]) for e in(0,1)],lay)}</{tag}></views></instance>\n'
files['Radar_Scope.fz']=s+'</instances></module>'
import xml.dom.minidom
for n,t in files.items(): xml.dom.minidom.parseString(t.encode())
with zipfile.ZipFile(OUT,'w',zipfile.ZIP_DEFLATED) as z:
    for n,t in files.items(): z.writestr(n,t)

# ---- same nets in both views?
def nets(v):
    par={}
    def f(a):
        par.setdefault(a,a)
        while par[a]!=a:a=par[a]
        return a
    for w in wires:
        if w['v']==v: par[f(w['n'][0])]=f(w['n'][1])
    par[f(('F','3V'))]=f(('F','3Vb'))
    d={}
    for a in list(par):
        if isinstance(a,tuple) and a!=('F','3Vb'): d.setdefault(f(a),set()).add(a)
    return sorted(sorted(x) for x in d.values())
assert nets('bb')==nets('sc')
for n in nets('bb'): print(n)
# collinear overlaps between different wires
for v in('bb','sc'):
    L=[w for w in wires if w['v']==v]
    for i,a in enumerate(L):
        for b in L[i+1:]:
            for d in(0,1):
                if abs(a['a'][d]-a['b'][d])<.1 and abs(b['a'][d]-b['b'][d])<.1 and abs(a['a'][d]-b['a'][d])<2:
                    o=1-d; lo=max(min(a['a'][o],a['b'][o]),min(b['a'][o],b['b'][o])); hi=min(max(a['a'][o],a['b'][o]),max(b['a'][o],b['b'][o]))
                    if hi-lo>.5: print('OVERLAP',v,a['n'],b['n'])
