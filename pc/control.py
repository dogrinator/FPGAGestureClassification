"""Control live recognition and replay IMU recordings over UART."""
import sys
from pathlib import Path
PROJECT_ROOT=Path(__file__).resolve().parents[1]
import argparse
import csv
import json
import time
import select
import os
import serial
import re


class Client:
    def __init__(self,port,log=None):
        self.port=port; self.log=log; self.pending=bytearray(); self.window=None; self.results=[]; self.verbose=True; self.identity=None; self.events=[]; self.acquisition_errors=[]; self.display=None; self.triggered=False; self.busy=False; self.current_shot=None; self.shot_start=0; self.last_selection=("cnn","iir"); self.shots=[]

    def read(self):
        self.pending.extend(self.port.readline())
        if len(self.pending)>4096: raise ValueError('Overlong UART reply')
        if not self.pending.endswith(b'\n'): return ''
        line=self.pending.decode('ascii',errors='replace').strip()
        self.pending.clear()
        if line:
            if self.verbose:
                if self.display: self.display(line)
                else: print(line,flush=True)
            if self.log: self.log.write(line+'\n'); self.log.flush()
        if line.startswith('G3 ERROR IMU_VERSION '): raise RuntimeError('IMU hardware/application mismatch; launch the matching full bitstream and ELF')
        if line.startswith('G3 ABI ') and line.split()[2]!='47330001': raise RuntimeError('Incompatible G3 accelerator ABI')
        if line.startswith('G3 ABI '): self.triggered='triggered=364' in line.split()
        if line.startswith('G3 RECORDING '):
            v=line.split()
            if len(v)!=7 or int(v[3])!=364: raise ValueError('Malformed recording notification')
            self.current_shot=int(v[2]); self.busy=True
        if line.startswith('G3 SHOT_ERROR '):
            self.busy=False; self.current_shot=None
        if line.startswith('G3 SHOT_STATE '):
            self.busy=int(line.split()[3])!=0
        if line.startswith('G3 SHOT_DONE '):
            v=line.split()
            if len(v)!=7: raise ValueError('Malformed shot completion')
            if self.current_shot is not None:
                values=self.results[self.shot_start:]
                if int(v[2])!=self.current_shot or len(values)!=1 or values[0]['window']!=int(v[3]):
                    raise RuntimeError('Shot result identity/count mismatch')
                self.shots.append({'id':int(v[2]),'result':values[0],'started_us':int(v[4]),'end_us':int(v[5]),'done_us':int(v[6])})
            self.busy=False; self.current_shot=None

        if line.startswith('G3 STATUS '):
            v=line.split()
            if len(v)!=18: raise ValueError('Malformed G3 status')
            self.identity={'model':int(v[2]),'state':int(v[3]),'profile':int(v[4]),'samples':int(v[5])}
        if line.startswith(('G3 SWITCH ','G3 RESUMED ','G3 PAUSED ','G3 GAP ','G3 WINDOW_RESET ','G3 SUPERSEDED ','G3 DISCONTINUITY ')):
            self.events.append(line)
        if line.startswith(('G3 ERROR IMU_STATUS ', 'G3 ERROR IMU_TIMEOUT')):
            self.acquisition_errors.append(line)
        if line.startswith('G3 RESULT '):
            v=line.split()
            if len(v)!=18: raise ValueError('Malformed G3 result')
            self.results.append({'model':int(v[2]),'profile':int(v[3]),'window':int(v[4]),'end_us':int(v[5]),'prediction':int(v[6]),'name':v[7],
                                 'inference_us':int(v[8]),'spikes':int(v[9]),'status':int(v[10]),'scores':list(map(int,v[11:16])),
                                 'placeholder':int(v[16]),'transfer_us':int(v[17])})
        if re.match(r"^G[0-9]+ ",line) and not line.startswith("G3 "): raise RuntimeError("Incompatible firmware; use the matching G3 runtime-weight hardware and application")
        return line

    def command(self,text,timeout=15):
        self.port.write(('G3 '+text+'\n').encode('ascii')); self.port.flush()
        deadline=time.monotonic()+timeout
        while time.monotonic()<deadline:
            line=self.read()
            if line.startswith('G3 ERROR') and not line.startswith(('G3 ERROR IMU_STATUS ', 'G3 ERROR IMU_TIMEOUT')): raise RuntimeError(line)
            if line.startswith('G3 OK '): return line
        raise TimeoutError(text)

    def record(self,model,profile):
        if not self.triggered: raise RuntimeError('Triggered firmware required; rebuild and launch the updated ARM application')
        if self.busy: raise RuntimeError('Busy: wait for the result or type cancel')
        self.busy=True; self.current_shot=None; self.shot_start=len(self.results)
        if self.verbose:
            if self.display: self.display('PC PREPARING '+model.upper()+' '+profile.upper())
            else: print('Preparing '+model.upper()+'/'+profile.upper()+'...',flush=True)
        try:
            reply=self.command('RECORD '+model.upper()+' '+profile.upper())
            if not reply.startswith('G3 OK RECORD ') or self.current_shot!=int(reply.split()[3]):
                raise RuntimeError('Unexpected recording acknowledgement')
            self.last_selection=(model.lower(),profile.lower())
        except Exception:
            self.busy=False; self.current_shot=None; raise

    def replay(self,path):
        rows,ends=load_replay(path,self.window)
        self.identity=None
        self.command('STATUS')
        if self.identity is None or self.identity['model'] not in (1,2) or self.identity['state']!=1:
            raise RuntimeError('Replay requires a ready CNN or SNN selection')
        config=json.loads((Path(__file__).resolve().parents[1]/'config/system.json').read_text())
        n=self.window or config['window']['default']
        if self.identity['samples']!=n: raise RuntimeError('Board window differs from replay configuration')
        identity=self.identity.copy()
        self.command('SOURCE REPLAY')  # finishes any older live inference before counting replay results
        before=len(self.results)
        for row in rows: self.command('SAMPLE '+' '.join(map(str,row)))
        self.command('STATUS')
        values=self.results[before:]
        if len(values)!=len(ends):
            raise RuntimeError(f'Replay expected {len(ends)} predictions, received {len(values)}')
        previous=None
        for result,end in zip(values,ends):
            if result['end_us']!=end or (previous is not None and result['window']!=previous+1):
                raise RuntimeError('Replay window identity/timestamp mismatch')
            if result['window']<1 or result['model']!=identity['model'] or result['profile']!=identity['profile'] or result['placeholder']:
                raise RuntimeError('Replay deployment identity mismatch')
            if not 0<=result['prediction']<len(config['classes']) or result['name']!=config['classes'][result['prediction']] or result['status'] & ~2:
                raise RuntimeError('Invalid replay prediction/status')
            previous=result['window']
        return values


def configure(client,model,profile,window=None):
    """Keep acquisition stopped until configuration and self-test finish."""
    client.command('SOURCE REPLAY')
    client.command('CAPTURE OFF')
    client.command('SELECT '+model.upper()+' '+profile.upper())
    if window is not None:
        client.command('WINDOW '+str(window)); client.window=window


def load_replay(path,window=None):
    """Validate the entire explicit sample timeline before issuing any replay commands."""
    path=Path(path);metadata=path.with_suffix('.json')
    if metadata.exists():
        data=json.loads(metadata.read_text())
        if data.get('status')!='completed' or data.get('quality_flagged'):
            raise ValueError('Replay requires a completed, unflagged recording; review this file first.')
    with path.open(newline='') as stream:
        reader=csv.DictReader(line for line in stream if line.strip() and not line.startswith('#'))
        if reader.fieldnames and 'host_elapsed_ns' in reader.fieldnames and 't_us' not in reader.fieldnames:
            raise ValueError('PC arrival timestamps (host_elapsed_ns) are not sample timestamps. Replay requires explicit seq,t_us,ax,ay,az,gx,gy,gz; no timing is reconstructed.')
        fields=['seq','t_us','ax','ay','az','gx','gy','gz']
        if reader.fieldnames!=fields: raise ValueError('Replay requires columns '+','.join(fields))
        rows=[]
        for row in reader:
            try:
                if None in row: raise ValueError()
                values=[int(row[k]) for k in fields]
            except (TypeError,ValueError,KeyError) as error: raise ValueError('Malformed replay row') from error
            seq,stamp,*raw=values
            if not 0<=seq<=0xffffffff or not 0<=stamp<=0x7fffffffffffffff or any(not -32768<=v<=32767 for v in raw):
                raise ValueError('Invalid raw row')
            rows.append(values)
    config=json.loads((Path(__file__).resolve().parents[1]/'config/system.json').read_text())
    n=window or config['window']['default'];warmup=config['preprocessing']['warmup'];minimum=warmup+n
    if len(rows)<minimum: raise ValueError(f'This build needs at least {minimum} samples; this recording has {len(rows)}.')
    for previous,current in zip(rows,rows[1:]):
        if current[0]!=previous[0]+1: raise ValueError('Replay sequence gap, duplicate or reset')
        delta=current[1]-previous[1]
        if delta<=0 or delta>1500000//config['preprocessing']['sample_hz']:
            raise ValueError('Replay timestamp discontinuity; requires a continuous sample timeline')
    ends=[rows[i-1][1] for i in range(minimum,len(rows)+1,config['window']['hop'])]
    return rows,ends


def send_input(client,line):
    text=line.strip().upper()
    if text in ['QUIT','EXIT']:
        if client.busy: client.command('CANCEL'); client.busy=False
        return False
    if text=='STATUS': client.command('STATUS'); return True
    if text=='CANCEL': client.command('CANCEL'); client.busy=False; return True
    fields=text.split()
    if not fields: client.record(*client.last_selection)
    elif len(fields)==2 and fields[0] in ['CNN','SNN'] and fields[1] in ['RAW','FIR','IIR']:
        client.record(fields[0],fields[1])
    else: raise RuntimeError('Use: cnn fir, snn iir, Enter to repeat, status, cancel, quit')
    return True


def prediction_text(line):
    v=line.split()
    model={'1':'CNN','2':'SNN'}.get(v[2],v[2]);profile={'0':'RAW','1':'FIR','2':'IIR'}.get(v[3],v[3])
    return f'{model}/{profile}: {v[7]} | inference {v[8]} us | status {v[10]}'


def show_trial(line):
    if line.startswith('PC PREPARING '): print('Preparing '+'/'.join(line.split()[2:])+'...',flush=True)
    elif line.startswith('G3 RECORDING '): print('Recording 364 samples (~3.5–3.7 seconds)...',flush=True)
    elif line.startswith('G3 PROCESSING '): print('Processing...',flush=True)
    elif line.startswith('G3 RESULT '): print(prediction_text(line),flush=True)
    elif line.startswith('G3 SHOT_DONE '): print('Ready. Enter to repeat, or choose another model/filter.',flush=True)
    elif not line.startswith(('G3 OK ','G3 WINDOW_RESET ','G3 PAUSED ','G3 GAP ','G3 RESUMED ')):
        print(line,flush=True)


def run_console(client,port,input_stream=None):
    stream=sys.stdin if input_stream is None else input_stream
    descriptor=stream.fileno();pending=bytearray()
    while True:
        ready,_,_=select.select([port]+([descriptor] if descriptor is not None else []),[],[],.2)
        if descriptor is not None and descriptor in ready:
            data=os.read(descriptor,4096)
            if not data:
                if stream.isatty(): return
                descriptor=None
            else:
                pending.extend(data)
                while b'\n' in pending:
                    line,_,remaining=pending.partition(b'\n');pending=bytearray(remaining)
                    try:
                        if not send_input(client,line.decode('ascii',errors='replace')): return
                    except (RuntimeError,TimeoutError) as error: print(error,flush=True)
        if port in ready: client.read()


def run_latest(client,port):
    import curses
    import textwrap
    def terminal(screen):
        screen.nodelay(True);screen.keypad(True)
        typed='';prediction='Ready: enter a model/filter combination or press Enter.';message='No recording is running.'
        def draw():
            height,width=screen.getmaxyx();screen.erase()
            def put(row,text):
                if 0<=row<height:
                    try: screen.addnstr(row,0,text,max(0,width-1))
                    except curses.error: pass
            put(0,'Commands: cnn fir | snn iir | Enter: repeat | status | cancel | quit')
            for i,line in enumerate(textwrap.wrap(prediction,max(1,width-1))):
                if i<3: put(2+i,line)
            for i,line in enumerate(textwrap.wrap(message,max(1,width-1))):
                if 6+i<height-2: put(6+i,line)
            put(height-1,'> '+typed)
            try: screen.move(height-1,min(len(typed)+2,max(0,width-2)))
            except curses.error: pass
            screen.refresh()
        def received(line):
            nonlocal prediction,message
            fields=line.split()
            if line.startswith('G3 RESULT ') and len(fields)==18:
                prediction=prediction_text(line)
            elif line.startswith('PC PREPARING '):
                prediction='Preparing '+'/'.join(fields[2:])+'...';message=''
            elif line.startswith('G3 RECORDING '):
                prediction='Recording 364 samples (~3.5–3.7 seconds)...';message='Draw one gesture now.'
            elif line.startswith('G3 PROCESSING '): prediction='Processing the recording...'
            elif line.startswith('G3 SHOT_DONE '): message='Ready. Enter repeats the last model/filter.'
            elif line.startswith('G3 SHOT_ERROR '): prediction='No prediction: recording cancelled or failed.';message=line
            else: message=line
            draw()
        client.display=received
        try:
            draw()
            while True:
                try: key=screen.get_wch()
                except curses.error: key=None
                if key in ['\n','\r']:
                    command=typed;typed='';draw()
                    try:
                        if not send_input(client,command): return
                    except (RuntimeError,TimeoutError) as error: message=str(error)
                    draw()
                elif key in [curses.KEY_BACKSPACE,'\x7f','\b']:
                    typed=typed[:-1];draw()
                elif key==curses.KEY_RESIZE: draw()
                elif isinstance(key,str) and key.isascii() and key.isprintable():
                    typed+=key;draw()
                if select.select([port],[],[],.02)[0]: client.read()
        finally: client.display=None
    curses.wrapper(terminal)


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--port',required=True); parser.add_argument('--model',choices=['cnn','snn'],default='cnn')
    parser.add_argument('--filter',choices=['raw','fir','iir'],default='iir')
    parser.add_argument('--latest',action='store_true',help='Show the latest prediction and a command prompt in one terminal')
    parser.add_argument('--replay',type=Path); parser.add_argument('--log',type=Path)
    parser.add_argument('--capture',action='store_true',help='Enable raw CSV capture for the existing gesture recorder, then exit')
    parser.add_argument('--window',type=int,help='Even window length, 16–512 samples; defaults to board configuration')
    args=parser.parse_args()
    if args.latest and not (sys.stdin.isatty() and sys.stdout.isatty()):
        parser.error('--latest needs an interactive terminal; run it directly without pipes or watch')
    if args.window is not None and (not 16<=args.window<=512 or args.window%2): parser.error('--window must be even, 16–512')
    from contextlib import ExitStack
    with ExitStack() as stack:
        port=stack.enter_context(serial.Serial(args.port,115200,timeout=0.2,exclusive=True))
        log=stack.enter_context(args.log.open('a')) if args.log else None
        client=Client(port,log)
        client.verbose=bool(args.capture or args.replay)
        client.command('STATUS')
        if args.capture:
            client.command('CAPTURE ON')
            print('Raw capture is running. Run pc/record.py on this port. Its PC-arrival timestamps are not accepted for replay.')
            return
        if args.replay:
            configure(client,args.model,args.filter,args.window);client.replay(args.replay);return
        if not client.triggered:
            raise RuntimeError('Triggered firmware required; rebuild and launch the updated ARM application')
        if args.window not in (None,364): parser.error('Triggered recording uses the trained 364-sample window')
        client.command('CANCEL');client.command('SOURCE REPLAY');client.command('CAPTURE OFF')
        client.last_selection=(args.model,args.filter);client.verbose=True
        try:
            if args.latest: run_latest(client,port)
            else:
                client.display=show_trial
                print(f'Ready. Enter repeats {args.model.upper()}/{args.filter.upper()}. Type cnn fir, snn iir, status, cancel or quit.',flush=True)
                run_console(client,port)
        except KeyboardInterrupt: pass
        finally:
            if client.busy:
                try: client.command('CANCEL',timeout=2)
                except (RuntimeError,TimeoutError,serial.SerialException): pass



if __name__=='__main__': main()
