import copy
from pptx import Presentation
from pptx.util import Inches,Pt,Emu
from pptx.dml.color import RGBColor
from pptx.enum.shapes import MSO_SHAPE
from pptx.enum.text import PP_ALIGN,MSO_ANCHOR
from pptx.oxml.ns import qn
from lxml import etree
NAVY,BLUE,TEAL,RED,ORANGE,LIGHT,BORDER,GRAY,WHITE='13294B','206DF1','059EA8','E74C3C','FBAE40','F3F6FA','D5DDE8','595959','FFFFFF'
C=lambda h:RGBColor.from_string(h)
prs=Presentation('template.pptx')
L={l.name:l for l in prs.slide_layouts}
# cover
s0=prs.slides[0]
def setph(sl,idx,lines):
    for sh in sl.placeholders:
        if sh.placeholder_format.idx==idx:
            ps=sh.text_frame.paragraphs
            for i,p in enumerate(ps):
                if i<len(lines):
                    p.runs[0].text=lines[i]
                    for r in p.runs[1:]: r.text=''
                else: p._p.getparent().remove(p._p)
            return sh
t=setph(s0,0,['실차 테스트 1차 이슈 보고'])
l_,t_,h_=t.left,t.top,t.height; t.left,t.top,t.width,t.height=l_,t_,Inches(11.5),h_
setph(s0,10,['M26027 MOBILUS Agribot'])
setph(s0,11,['2026.12.31'])
# drop other template slides
ids=prs.slides._sldIdLst
for sid in list(ids)[1:]:
    prs.part.drop_rel(sid.get(qn('r:id'))); ids.remove(sid)

def font(r,size,bold=False,color=NAVY):
    r.font.size=Pt(size); r.font.bold=bold; r.font.color.rgb=C(color); r.font.name='Arial'
    rPr=r._r.get_or_add_rPr()
    for tag in('a:ea','a:cs'):
        e=rPr.find(qn(tag))
        if e is None: e=etree.SubElement(rPr,qn(tag))
        e.set('typeface','NanumSquareOTF')
def text(sl,x,y,w,h,paras,size=12,color=NAVY,bold=False,align=PP_ALIGN.LEFT,anchor=MSO_ANCHOR.TOP,sp=3):
    tb=sl.shapes.add_textbox(Inches(x),Inches(y),Inches(w),Inches(h)); tf=tb.text_frame; tf.word_wrap=True
    tf.margin_left=tf.margin_right=Inches(0.05); tf.margin_top=tf.margin_bottom=Inches(0.03); tf.vertical_anchor=anchor
    fill(tf,paras,size,color,bold,align,sp); return tb
def fill(tf,paras,size=12,color=NAVY,bold=False,align=PP_ALIGN.LEFT,sp=3):
    if isinstance(paras,str): paras=[paras]
    for i,pp in enumerate(paras):
        p=tf.paragraphs[0] if i==0 else tf.add_paragraph()
        p.alignment=align; p.space_after=Pt(sp)
        segs=pp if isinstance(pp,list) else [pp]
        for sg in segs:
            if isinstance(sg,tuple): txt,kw=sg[0],sg[1]
            else: txt,kw=sg,{}
            r=p.add_run(); r.text=txt
            font(r,kw.get('size',size),kw.get('bold',bold),kw.get('color',color))
def box(sl,x,y,w,h,fillc=WHITE,line=BORDER,shape=MSO_SHAPE.ROUNDED_RECTANGLE,adj=0.06,lw=1):
    s=sl.shapes.add_shape(shape,Inches(x),Inches(y),Inches(w),Inches(h))
    s.fill.solid(); s.fill.fore_color.rgb=C(fillc)
    if line: s.line.color.rgb=C(line); s.line.width=Pt(lw)
    else: s.line.fill.background()
    s.shadow.inherit=False
    if shape==MSO_SHAPE.ROUNDED_RECTANGLE: s.adjustments[0]=adj
    tf=s.text_frame; tf.word_wrap=True; tf.margin_left=tf.margin_right=Inches(0.12); tf.margin_top=tf.margin_bottom=Inches(0.05)
    return s
def slide(title):
    sl=prs.slides.add_slide(L['본문_기본틀']); sl.shapes.title.text=title; return sl
def summary(sl,segs,y=1.3,h=0.55):
    s=box(sl,0.75,y,11.85,h,LIGHT,None,adj=0.2); s.text_frame.vertical_anchor=MSO_ANCHOR.MIDDLE
    fill(s.text_frame,[segs],13,NAVY,False,PP_ALIGN.CENTER,0)
def card(sl,x,y,w,h,head,color,paras,size=11.5):
    box(sl,x,y,w,h,WHITE,BORDER,adj=0.04)
    hd=box(sl,x,y,w,0.5,color,None,adj=0.15); hd.text_frame.vertical_anchor=MSO_ANCHOR.MIDDLE
    fill(hd.text_frame,[head],14,WHITE,True,PP_ALIGN.LEFT,0)
    text(sl,x+0.12,y+0.6,w-0.24,h-0.7,paras,size,NAVY,sp=5)
def notice(sl,y,label,body,kind='info',h=0.55):
    fc,lc={'warn':('FDEDEC',RED),'info':('EEF4FE',BLUE),'rec':('FEF6E7',ORANGE)}[kind]
    s=box(sl,0.75,y,11.85,h,fc,lc,adj=0.15); s.text_frame.vertical_anchor=MSO_ANCHOR.MIDDLE
    fill(s.text_frame,[[(label+'  ',{'bold':True,'color':lc}),body]],11.5,NAVY,False,PP_ALIGN.LEFT,0)
def table(sl,x,y,w,colw,rows,rowh=0.36,size=10.5):
    gt=sl.shapes.add_table(len(rows),len(colw),Inches(x),Inches(y),Inches(w),Inches(rowh*len(rows))); tb=gt.table
    tblPr=tb._tbl.tblPr; tblPr.set('bandRow','0'); tblPr.set('firstRow','0')
    for i,cw in enumerate(colw): tb.columns[i].width=Inches(cw)
    for r,row in enumerate(rows):
        tb.rows[r].height=Inches(rowh)
        for c,val in enumerate(row):
            cell=tb.cell(r,c); cell.fill.solid(); cell.fill.fore_color.rgb=C(NAVY if r==0 else (WHITE if r%2 else LIGHT))
            cell.margin_left=cell.margin_right=Inches(0.08); cell.margin_top=cell.margin_bottom=Inches(0.03); cell.vertical_anchor=MSO_ANCHOR.MIDDLE
            tf=cell.text_frame; tf.word_wrap=True
            fill(tf,[val],size,WHITE if r==0 else NAVY,r==0,PP_ALIGN.CENTER if (r==0 or c==0) else PP_ALIGN.LEFT,0)
    return gt
B=lambda s,c=BLUE:(s,{'bold':True,'color':c})

# 1 개요
sl=slide('테스트 개요')
summary(sl,['실차에서 ',B('조향 · 직진 동작은 확인'),'했으나, 주행 뒤 ',B('리모컨 신호 끊김',RED),'이 반복되어 원인 확인이 필요함'])
card(sl,0.75,2.05,3.8,2.75,'01  테스트 조건',NAVY,[
 [B('일시 ',NAVY),'2026-12-31 15:52 (기록 142 초)'],
 [B('차량 ',NAVY),'MOBILUS Agribot 실차, 4륜 구동 · 4륜 조향'],
 [B('제어 ',NAVY),'VCU (STM32G474) + 리모컨 TX16S · 수신기 ER8GV'],
 [B('제외 ',RED),'RR 조향 모터 고장으로 분리 (노드 4 없음)'],
 [B('기록 ',NAVY),'전원 투입(부팅)부터 CAN 로그 저장']])
card(sl,4.77,2.05,3.8,2.75,'02  테스트 순서',BLUE,[
 '① 전원 ON → 모터 초기화 · 조향 원점',
 '② 좌우 조향 (정지 상태에서 3 회 왕복)',
 '③ 직진 주행 (약 6 초)',
 '④ 정지 후 소폭 조향',
 [B('⑤ 리모컨 신호 끊김 발생',RED)]])
card(sl,8.8,2.05,3.8,2.75,'03  CAN 로그 구성',TEAL,[
 [B('Bus 1 = CAN2 (앞) ',NAVY)],'조향 FL(1) · FR(2), 구동 FL(5) · FR(6)',
 [B('Bus 2 = CAN3 (뒤) ',NAVY)],'조향 RL(3), 구동 RL(7) · RR(8)',
 '500 kbit/s, 총 169,404 프레임','괄호 안 숫자 = CANopen 노드 번호'],11)
notice(sl,5.05,'파일','CAN_Log_20261231_155432_모비우스 실차 테스트 1차(RR조향 문제).trc  (CAN Studio 기록)','info')
notice(sl,5.75,'범위','본 문서의 시간 · 수치는 위 CAN 로그에서 읽은 값이며, 리모컨 화면 · 무선 상태는 로그에 포함되지 않음','rec')

# 2 진행
sl=slide('테스트 진행 (로그 시간순)')
table(sl,0.75,1.3,11.85,[1.45,3.2,7.2],[
 ['시간 (s)','동작','로그에서 확인된 내용'],
 ['0 ~ 5','전원 ON · 초기화','모터 7 대 부팅 → 설정 → 운전 상태 진입. RR 조향(노드 4)은 응답 없음 → VCU 가 2 초마다 재시도'],
 ['5 ~ 13','조향 원점','FL 은 한쪽 끝, FR · RL 은 반대쪽 끝으로 이동 후 중앙 복귀. FL 은 첫 원점 명령이 거부되어 0.5 초 뒤 재시도로 성공'],
 ['5 ~ 50','구동 위치 고정','구동 4 대 위치 고정 유지 (상전류 약 3 A)'],
 ['28 ~ 47','좌우 조향','3 대(FL · FR · RL)가 같은 방향으로 약 ±90° 범위를 3 회 이동, 목표 위치 추종 정상'],
 ['50 ~ 56','직진 주행','구동 4 대 속도 제어, 최대 약 100 Hz(정류 주파수), 상전류 최대 약 11 A'],
 ['56 ~ 60','정지 · 위치 고정','속도 0 → 위치 고정 → 60.0 초에 고정 해제 (자유 정지)'],
 ['62 ~ 64','소폭 조향','약 11° 조향 후 중앙 복귀'],
 ['65.07','VCU 송신 중단','VCU 의 마지막 CAN 프레임. 이후 기록 끝(141.6 초)까지 VCU 프레임 없음'],
],rowh=0.5)
notice(sl,6.0,'정상','기록 구간 동안 모터 고장 표시 · 스톨 · CAN 프레임 누락은 없음 (비상 메시지는 부팅 직후 FL 원점 거부 1 건뿐)','info')

# 3 이슈
sl=slide('이슈 상황 : 리모컨 신호 끊김')
summary(sl,['구동 또는 조향 모터를 동작한 뒤 ',B('리모컨 수신 상태 오류(NO SIGNAL)',RED),'가 자주 발생하고, ',B('차량 전원을 껐다 켜야',RED),' 복구됨'])
card(sl,0.75,2.05,3.8,2.1,'증상',RED,[
 '리모컨 화면에 수신 상태 오류 표시',
 '리모컨으로 차량 제어 불가',
 '이번 기록 : 직진 주행을 멈추고 약 9 초 뒤'])
card(sl,4.77,2.05,3.8,2.1,'발생 조건',NAVY,[
 '구동 또는 조향 모터 동작 중 · 직후',
 '발생 빈도 잦음 (이번 테스트에서 반복)',
 '모터를 움직이지 않을 때의 발생 여부는 미확인'])
card(sl,8.8,2.05,3.8,2.1,'복구 방법',BLUE,[
 '차량 전원 OFF',
 '기다린 뒤 전원 ON',
 '그래야 리모컨이 신호를 다시 잡음'])
notice(sl,4.4,'현재 판단','원인 불명. 모터 동작과 함께 발생하므로 노이즈를 의심하고 있음','warn')
notice(sl,5.1,'로그','CAN 로그에서는 65.07 초에 VCU 의 송신이 멈춘 것이 확인됨 (다음 장)','info')
notice(sl,5.8,'상태','이슈 등록 (미해결)','rec')

# 4 로그 분석
sl=slide('로그 분석 : 65.07 초 이후 VCU 송신 중단')
sl.shapes.add_picture('timeline.png',Inches(0.75),Inches(1.3),width=Inches(8.0))
pic=sl.shapes[-1]; pic.line.color.rgb=C(BORDER); pic.line.width=Pt(1)
x=8.95
def step(y,n,color,title,desc):
    c=box(sl,x,y,0.34,0.34,color,None,MSO_SHAPE.OVAL); c.text_frame.margin_left=c.text_frame.margin_right=0; c.text_frame.vertical_anchor=MSO_ANCHOR.MIDDLE
    fill(c.text_frame,[str(n)],11,WHITE,True,PP_ALIGN.CENTER,0)
    text(sl,x+0.42,y-0.04,3.2,0.32,[title],12.5,NAVY,True)
    text(sl,x+0.42,y+0.27,3.2,0.85,[desc],10.5,GRAY)
step(1.35,1,RED,'VCU 송신이 한 번에 멈춤','100 ms 마다 보내던 조향 명령과 2 초마다 보내던 RR 재시도가 앞 · 뒤 CAN 에서 동시에 끊김')
step(2.6,2,NAVY,'모터 쪽은 계속 정상','모터 7 대는 기록 끝까지 76 초 동안 상태를 정상 주기로 송신. 고장 표시 없음')
step(3.75,3,TEAL,'CAN 선로는 살아 있음','프레임 누락 · 간격 벌어짐 없음 → CAN 통신 자체가 끊긴 것은 아님')
step(4.9,4,BLUE,'VCU 재부팅 흔적 없음','재부팅하면 나오는 초기화 명령이 없음 → 멈춘 채로 유지된 것으로 보임')
notice(sl,6.0,'해석','리모컨 무선 구간만의 문제가 아니라 VCU 가 동작을 멈췄을(정지 또는 전원 이상) 가능성이 있음. 로그만으로는 둘을 구분할 수 없음','warn')

# 5 원인 후보
sl=slide('추정 원인과 구분 방법')
table(sl,0.75,1.3,11.85,[2.6,4.3,4.95],[
 ['원인 후보','근거 · 반대 근거','구분 방법'],
 ['VCU 프로그램 멈춤\n(오류로 정지)','CAN 송신이 양쪽 버스에서 동시에 중단, 재부팅 없음. 전원을 껐다 켜야 복구되는 점과 일치. 워치독(자동 재시작) 미사용','발생 시 VCU 부저 · LED 상태 확인. 디버거 연결 상태로 재현해 멈춘 위치 확인'],
 ['VCU 전원 이상\n(순간 전압 강하 등)','모터 동작 직후 발생. 전원을 끄고 기다려야 복구되는 점과 일치','발생 시 VCU 전원 전압 측정. 모터 기동 때 전원 파형 측정'],
 ['수신기 · UART 구간 노이즈','모터 동작과 함께 발생. 단, 무선만 끊겼다면 VCU 의 CAN 송신은 계속되어야 함','리모컨의 링크 품질(RQly · RSNR) 값과 VCU 의 수신 오류 카운터를 모터 정지 · 동작 때 비교'],
 ['수신기 자체 멈춤','전원 재투입으로 복구. 이 경우에도 VCU 의 CAN 송신은 계속되어야 함','발생 시 수신기 LED 상태 확인, 수신기 전원만 재투입해 복구 여부 확인'],
],rowh=0.82,size=10.5)
notice(sl,5.75,'참고','VCU 는 리모컨 신호가 끊겨도 CAN 명령 송신을 계속하도록 되어 있음. 이번 기록처럼 CAN 송신까지 멈추는 것은 무선 끊김만으로는 설명되지 않음','info',0.7)

# 6 다음 확인
sl=slide('다음 확인 항목')
def chk(x,head,color,items):
    box(sl,x,1.35,3.8,3.3,WHITE,color,adj=0.04,lw=1.5)
    hd=box(sl,x,1.35,3.8,0.5,color,None,adj=0.15); hd.text_frame.vertical_anchor=MSO_ANCHOR.MIDDLE
    fill(hd.text_frame,[head],14,WHITE,True,PP_ALIGN.LEFT,0)
    text(sl,x+0.15,1.98,3.5,3.5,['☐  '+i for i in items],11.5,NAVY,sp=9)
chk(0.75,'발생 순간 관찰',RED,['VCU 부저가 울리는지','VCU 상태 LED 가 깜빡이는지','수신기 LED 상태 (연결 · 끊김)','리모컨 화면의 오류 문구','CAN 로그에 VCU 프레임이 남아 있는지'])
chk(4.77,'측정 · 재현',NAVY,['VCU · 수신기 전원 전압 (모터 기동 순간)','모터 정지 상태로 장시간 두었을 때 발생 여부','조향만 / 구동만 동작할 때 발생 여부','전원 OFF 후 복구까지 필요한 대기 시간','디버거 연결 상태에서 재현'])
chk(8.8,'프로그램 보완',BLUE,['UART 수신 오류(노이즈 · 프레이밍) 카운터','CAN 오류 카운터 · 버스 오프 횟수','리셋 원인 기록 (전원 · 오류 구분)','리모컨 화면에 위 진단값 표시','오류로 멈췄을 때 자동 재시작 여부 검토'])
notice(sl,4.95,'우선','다음 발생 때 CAN 로그를 끄지 말고 VCU 부저 · LED 와 수신기 LED 를 먼저 확인하면 원인 범위를 가장 빨리 좁힐 수 있음','rec')
prs.save('out.pptx')
