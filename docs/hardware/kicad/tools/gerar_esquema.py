"""Gera o esquema funcional inicial. Executar apenas para regeneracao intencional.
Nao representa o encapsulamento fisico ou a numeracao dos headers da DEVKIT.
"""
from pathlib import Path
from uuid import uuid4
import json

ROOT = Path(__file__).resolve().parents[1]
NAME = 'Monitor_Ocupacao_IoT'
def uid(): return str(uuid4())
def q(s): return json.dumps(str(s), ensure_ascii=False)
def mm(v): return f'{v * 2.54:.5f}'.rstrip('0').rstrip('.')
def effects(size=1.27, extra=''): return f'(effects (font (size {size} {size})) {extra})'
def prop(name, value, x, y, hide=False):
    return f'(property {q(name)} {q(value)} (at {mm(x)} {mm(y)} 0) {effects(extra="(hide yes)" if hide else "")})'
def pin(typ, name, number, x, y, angle):
    return f'''(pin {typ} line (at {mm(x)} {mm(y)} {angle}) (length 5.08)
      (name {q(name)} {effects()}) (number {q(number)} {effects(1.0)}))'''
def rect(x1,y1,x2,y2):
    return f'(rectangle (start {mm(x1)} {mm(y1)}) (end {mm(x2)} {mm(y2)}) (stroke (width 0.254) (type default)) (fill (type background)))'
def library_symbol(name, ref, value, graphics, pins, desc):
    return f'''(symbol {q(name)} (pin_names (offset 1.016)) (in_bom yes) (on_board yes)
      {prop('Reference',ref,0,10)} {prop('Value',value,0,-10)}
      {prop('Footprint','',0,0,True)} {prop('Datasheet','',0,0,True)}
      {prop('Description',desc,0,0,True)}
      (symbol {q(name+'_0_1')} {graphics})
      (symbol {q(name+'_1_1')} {''.join(pins)}))'''

symbols = {}
symbols['ESP32_DEVKIT_V1_FUNCIONAL'] = library_symbol(
    'ESP32_DEVKIT_V1_FUNCIONAL','U','ESP32 DEVKIT V1 / ESP-WROOM-32',
    rect(-6,8,6,-8), [
        pin('power_out','VIN/5V (USB)','VIN',8,5,180),
        pin('output','GPIO18 / TRIG','18',8,2,180),
        pin('input','GPIO19 / ECHO','19',8,-2,180),
        pin('power_out','GND','GND',8,-5,180)],
    'Modelo funcional da placa completa alimentada por USB. Apenas sinais usados; numeros logicos, nao pads de header. Sem footprint.')
symbols['HC_SR04'] = library_symbol('HC_SR04','U','HC-SR04',rect(-6,6,6,-6),[
    pin('power_in','VCC','1',0,8,270),pin('input','TRIG','2',-8,2,0),
    pin('output','ECHO','3',8,-2,180),pin('power_in','GND','4',0,-8,90)],
    'Modulo HC-SR04. Confirmar orientacao dos pinos na unidade fisica antes da montagem.')
for name, horizontal in [('R_H',True),('R_V',False)]:
    # Pins de resistor de comprimento 1 unidade (2.54 mm).
    pins = ([pin('passive','~','1',-2,0,0),pin('passive','~','2',2,0,180)] if horizontal else
            [pin('passive','~','1',0,2,270),pin('passive','~','2',0,-2,90)])
    pins=[p.replace('(length 5.08)','(length 2.54)') for p in pins]
    symbols[name]=library_symbol(name,'R','R',rect(-1,0.5,1,-0.5) if horizontal else rect(-0.5,1,0.5,-1),pins,'Resistor; footprint pendente de confirmacao das dimensoes.')

root_id=uid()
items=[]
def place(name, ref, value, x,y, fields):
    items.append(f'''(symbol (lib_id {q('MonitorIoT:'+name)}) (at {mm(x)} {mm(y)} 0) (unit 1)
      (in_bom yes) (on_board yes) (dnp no) (uuid {uid()})
      {prop('Reference',ref,*fields[0])} {prop('Value',value,*fields[1])}
      {prop('Footprint','',x,y,True)} {prop('Datasheet','',x,y,True)}
      (instances (project {q(NAME)} (path {q('/'+root_id)} (reference {q(ref)}) (unit 1)))))''')
def wire(x1,y1,x2,y2):
    items.append(f'(wire (pts (xy {mm(x1)} {mm(y1)}) (xy {mm(x2)} {mm(y2)})) (stroke (width 0) (type default)) (uuid {uid()}))')
def path(*pts):
    for a,b in zip(pts,pts[1:]):wire(*a,*b)
def label(name,x,y,angle=0):
    items.append(f'(label {q(name)} (at {mm(x)} {mm(y)} {angle}) {effects(extra="(justify left bottom)")} (uuid {uid()}))')
def text(s,x,y,size=1.27):
    items.append(f'(text {q(s)} (at {mm(x)} {mm(y)} 0) {effects(size,"(justify left top)")} (uuid {uid()}))')

place('ESP32_DEVKIT_V1_FUNCIONAL','U1','ESP32 DEVKIT V1',25,25,[(25,15),(25,35)])
place('HC_SR04','U2','HC-SR04',75,25,[(75,14),(75,35)])
place('R_H','R1','1k',78,42,[(78,39),(78,45)])
place('R_H','R2','330R',63,42,[(63,39),(63,45)])
place('R_V','R3','2k',42,49,[(47,48),(47,50)])
path((33,20),(58,20),(58,15),(75,15),(75,17)); label('VIN_USB',50,20)
path((33,23),(67,23));label('TRIG_GPIO18',46,23)
path((83,27),(90,27),(90,42),(80,42));label('ECHO_5V',85,27)
path((76,42),(65,42));label('ECHO_SERIE',68,42)
path((61,42),(42,42),(42,27),(33,27));label('ECHO_3V3_GPIO19',44,42)
wire(42,42,42,47)
items.append(f'(junction (at {mm(42)} {mm(42)}) (diameter 0) (color 0 0 0 0) (uuid {uid()}))')
wire(42,51,42,54);label('GND',42,54)
path((33,30),(36,30),(36,33));label('GND',36,33)
wire(75,33,75,37);label('GND',75,37)
text('MONITOR DE OCUPACAO | ESP32 + 1 HC-SR04',10,7,2.0)
text('PLACA COMPLETA / USB\nPinos logicos usados.\nHeaders e demais GPIOs omitidos.',10,40)
text('DIVISOR ECHO: 1k + 330R em serie; 2k para GND.\nVout = Vin x 2000 / 3330 = 0,6006 x Vin.\n4,7 V -> 2,823 V; 5 V -> 3,003 V (valores nominais).',12,58,1.52)
text('VALIDACAO: divisor em continua informado pelo autor.\nFotos: VIN 4,73 V; saida 2,84 V. Pulsos ECHO reais ainda nao medidos.\nNunca ligar ECHO diretamente ao GPIO19. GND deve ser comum.',12,66)
text('ESCOPO: esquema funcional da montagem; sem footprint nem layout de fabricacao.\nUSB e a unica alimentacao considerada. Confirmar VIN/5V na placa real.\nGPIO18 = TRIG; GPIO19 = ECHO protegido. Firmware permanece inalterado.',12,74)

lib='(kicad_symbol_lib (version 20251024) (generator "kicad_symbol_editor")\n'+'\n'.join(symbols.values())+'\n)\n'
(ROOT/'MonitorIoT.kicad_sym').write_text(lib,encoding='utf-8')
embedded='\n'.join(s.replace('(symbol '+q(n),'(symbol '+q('MonitorIoT:'+n),1) for n,s in symbols.items())
sch=f'''(kicad_sch (version 20250114) (generator "eeschema") (uuid {root_id}) (paper "A4")
 (title_block (title "Monitor de ocupacao IoT - esquema funcional") (date "2026-11-13") (rev "0.1")
 (company "Projeto - Treinamento IoT") (comment 1 "ESP32 DEVKIT V1 / HC-SR04 / GPIO18 e GPIO19")
 (comment 2 "Sem validacao para fabricacao; footprints pendentes"))
 (lib_symbols {embedded})
 {''.join(items)}
 (sheet_instances (path "/" (page "1"))))
'''
(ROOT/(NAME+'.kicad_sch')).write_text(sch,encoding='utf-8')
(ROOT/(NAME+'.kicad_pro')).write_text('{}\n',encoding='utf-8')
(ROOT/'sym-lib-table').write_text('(sym_lib_table (version 7) (lib (name "MonitorIoT")(type "KiCad")(uri "${KIPRJMOD}/MonitorIoT.kicad_sym")(options "")(descr "Simbolos funcionais locais do monitor de ocupacao")))\n',encoding='utf-8')
print(ROOT/(NAME+'.kicad_sch'))
