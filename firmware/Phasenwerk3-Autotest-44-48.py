#!/usr/bin/env python3
"""Phasenwerk³ Studio 2.7. Lokaler Oktavtest für das eigene Gerät.
Nach Eingabe von Enter spielt der Test die beiden Webtasten MIDI 60 und 72.
Das Programm liest die Oszilloskopdaten und lässt alle Einstellungen unverändert.
Optional die lokale IPv4-Adresse als Argument übergeben. Python 3.7 oder neuer.
"""
import base64, hashlib, ipaddress, math, os, socket, statistics, struct, sys, time

C = 440 * 2 ** (-9/12)
N = 512
RATE = 48000
FREQ = [C*k for k in range(1, 10)] + [C-187.5, 2*C-187.5, C+187.5, 2*C+187.5]

def dot(a,b):
    return sum(x*y for x,y in zip(a,b))

def basis():
    # Alle Frequenzen gemeinsam anpassen, auch bei Bruchteilen von Perioden.
    cols = [[1.0]*N, [(j-N/2)/N for j in range(N)]]
    for f in FREQ:
        for trig in [math.sin, math.cos]:
            cols.append([trig(2*math.pi*f*j/RATE) for j in range(N)])
    # QR-Zerlegung der konstanten Messmatrix.
    q, r = [], []
    for col in cols:
        tmp = col[:]
        row = []
        for u in q:
            a = dot(tmp,u)
            row.append(a)
            tmp = [x-a*y for x,y in zip(tmp,u)]
        d = math.sqrt(dot(tmp,tmp))
        q.append([x/d for x in tmp])
        r.append(row+[d])
    return q,r

Q,R = basis()
def amplitudes(samples):
    b = [dot(u,samples) for u in Q]
    for i in reversed(range(len(b))):
        b[i] = (b[i]-sum(R[j][i]*b[j] for j in range(i+1,len(b))))/R[i][i]
    residual = math.sqrt(max(0,dot(samples,samples)-sum(dot(u,samples)**2 for u in Q))/N)
    return [math.hypot(*b[i:i+2]) for i in range(2,len(b),2)], residual

def handshake(sock, stream, host):
    key = base64.b64encode(os.urandom(16)).decode()
    request = (f"GET /ws HTTP/1.1\r\nHost: {host}\r\nOrigin: http://{host}\r\n"
               f"Connection: Upgrade\r\nUpgrade: websocket\r\nSec-WebSocket-Key: {key}\r\n"
               "Sec-WebSocket-Version: 13\r\n\r\n")
    sock.sendall(request.encode('ascii'))
    accept = base64.b64encode(hashlib.sha1((key+"258EAFA5-E914-47DA-95CA-C5AB0DC85B11").encode()).digest())
    if stream.readline(2048).split()[1:2] != [b'101']:
        raise ValueError('Studio hat die Verbindung abgelehnt. Adresse und Firmware prüfen.')
    headers = {}
    for _ in range(50):
        line = stream.readline(4096)
        if line == b'\r\n':
            break
        k,_,v = line.partition(b':')
        headers[k.lower()] = v.strip()
    if headers.get(b'sec-websocket-accept') != accept:
        raise ValueError('Ungültige Antwort vom Gerät.')

def send(sock, opcode, data):
    mask = os.urandom(4)
    sock.sendall(bytes([128+opcode,128+len(data)])+mask+bytes(v^mask[i%4] for i,v in enumerate(data)))

def poll(sock,stream):
    send(sock,2,bytes([0,1,0]))  # identisch zur Statusabfrage im Studio mit Oszilloskop
    def read(n):
        b = stream.read(n)
        if len(b) != n:
            raise OSError('Verbindung zum Studio beendet.')
        return b
    while True:
        tag,n = read(2)
        if n == 126:
            n = int.from_bytes(read(2),'big')
        elif n >= 127:
            raise ValueError('Unbekannter WebSocket-Rahmen.')
        if n > 4096:
            raise ValueError('Unerwartet große Nachricht.')
        data = read(n)
        if tag == 137:
            send(sock,10,data)
            continue
        if tag != 130 or len(data) not in (632,1656) or data[0] != 170:
            raise ValueError('Kein Messfenster von Studio 2.7 erhalten.')
        return data

def say(message):
    print(message,flush=True)

def setup_issue(p):
    if not p[31]&1:
        return 'Audio ist laut Studio offline. Bitte den Audiostatus im Editor prüfen.'
    if 1<=p[612]<=4:
        return 'Der interne Stimmentest läuft. Bitte diesen erst beenden.'
    if p[1]!=7:
        return 'Im Studio 08 SINUS auswählen.'
    if any(p[5:8]) or p[20] or p[19]!=64:
        return 'Chorus, Echo, Raum und Modulation auf 0 stellen, Pitchrad mittig.'
    if p[4]<2:
        return 'Mindestens zwei Stimmen einstellen.'
    if p[3]<5 or p[21]<1 or p[48]<1:
        return 'Master auf 26 stellen, Expression aufdrehen und OP1 aktivieren.'
    if any(p[48+21*i] for i in range(1,6)) or p[49:53]!=bytes([0,1,0,7]) or p[176]!=24:
        return 'Bitte 08 SINUS frisch auswählen. OP1-Ausgang darf danach verändert werden.'
    return ''

def keys(p):
    return [j for j in range(128) if p[588+j//8] & (1<<(j%8))]

def levels(p):
    return f'OP1 {p[48]}  |  Master {p[3]}  |  Expression {p[21]}  |  I2S '+('an' if p[610] else 'stumm')

def run(sock,stream):
    global RATE,Q,R
    p=poll(sock,stream)
    RATE=(p[630] | (p[631]<<8)) or 48000
    if RATE not in (44100,48000):
        raise ValueError('Unbekannte Abtastrate.')
    Q,R=basis()
    say(f'Abtastrate {RATE} Hz')
    say('Verbunden. Studio liefert Statusdaten.')
    issue=setup_issue(p)
    if issue:
        raise ValueError(issue)
    say(levels(p))
    if keys(p) or p[27]:
        raise ValueError(f'Noch {p[27]} aktive Stimmen. Gehaltene MIDI-Noten {keys(p)}. Tasten und Pedal loslassen, kurz warten und neu starten.')
    history=[]
    previous=p[632:]
    counters=[p[30]]
    start=time.monotonic()
    count=0
    frames=0
    last=''
    start_settings=p[1:9]+p[19:22]+p[32:177]+p[611:612]+p[613:615]+p[630:632]
    try:
        say('Spiele jetzt beide C-Töne. Du brauchst keine Taste am Instrument zu drücken.')
        for note in (60,72):
            send(sock,2,bytes([1,note,107]))
        while time.monotonic()-start<7 and len(history)<12:
            time.sleep(.14)
            p=poll(sock,stream)
            count+=1
            counters.append(p[30])
            if p[1:9]+p[19:22]+p[32:177]+p[611:612]+p[613:615]+p[630:632]!=start_settings or keys(p):
                raise ValueError('Während der Messung haben sich Klang, Pegel oder MIDI-Tasten geändert. Bitte nochmals ohne Tastendruck testen.')
            raw=p[632:]
            prefix=f'{p[27]} Stimmen'
            if not raw:
                status=prefix+' · Status empfangen, warte auf Oszilloskopdaten.'
            elif count<=2:
                status=prefix+' · Töne schwingen ein.'
            elif raw==previous:
                status=prefix+' · Warte auf neue Messwerte.'
            else:
                frames+=1
                amp,noise=amplitudes(struct.unpack('<512h',raw))
                low,high=amp[:2]
                prefix+=f' · C unten {low:.0f} · C oben {high:.0f}'
                if min(low,high)<6:
                    status=prefix+' · Signal zu klein oder eine Note fehlt.'
                elif noise>max(2,.25*min(low,high)):
                    status=prefix+f' · Starkes Fremdsignal (Rest {noise:.1f}).'
                else:
                    history.append((amp,noise))
                    status=f'Messung {len(history):2d}/12 · '+prefix
            previous=raw
            if last!=status or count%8==0:
                say(status)
                last=status
    finally:
        for msg in ([1,60,0],[1,72,0],[10,0,0]):
            try:
                send(sock,2,bytes(msg))
            except OSError:
                pass
    say('Testtöne beendet.')
    if len(history)<12:
        raise ValueError(f'Nur {len(history)} gültige von {frames} neuen Messfenstern. Bitte das Fenster mit den letzten Meldungen zeigen.')
    say('\nErgebnis für 12 Messfenster vor der I2S-Ausgabe')
    say(levels(p))
    for i in (0,1,3,4,9,10):
        db=statistics.median(20*math.log10(max(1e-10,a[i]/a[0])) for a,n in history)
        say(f'{FREQ[i]:8.2f} Hz   {db:6.1f} dB relativ zum unteren C'+('   < Vergleich' if i==4 else ''))
    say('Rest in 16-Bit-Stufen (RMS) %.2f'%statistics.median(n for a,n in history))
    say(f'Änderung des DSP-Fehlerzählers (modulo 256)  +{(counters[-1]-counters[0])%256}')
    say('Zum Vergleich ergab die Handyaufnahme bei 1308 Hz etwa -30,5 dB.')
    say('Kurze Aussetzer zwischen den Messfenstern können unentdeckt bleiben.')
    if min(statistics.median(a[j] for a,n in history) for j in (0,1))<60:
        say('Kleines Signal. Schwache Obertöne sind nur eingeschränkt messbar.')

def main():
    host=sys.argv[1] if len(sys.argv)>1 else 'phasenwerk3.local'
    say('Phasenwerk³ Studio 2.7   |   Automatischer Oktavtest')
    say('Im Studio 08 SINUS wählen, Effekte aus, Master 26. Alle Tasten loslassen.')
    say('Der ESP spielt zwei Töne am aktuellen Pegel. Bitte vorher die Lautstärke prüfen.')
    say('Mit Enter starten, mit Q beenden.')
    while True:
        if input('> ').strip().lower() not in ('','j','ja'):
            return
        try:
            if host!='phasenwerk3.local' and not ipaddress.IPv4Address(host).is_private:
                raise ValueError('Bitte die lokale IPv4-Adresse ohne http:// angeben.')
            say('Verbinde mit '+host+' ...')
            with socket.create_connection((host,80),timeout=4) as sock, sock.makefile('rb') as stream:
                handshake(sock,stream,host)
                run(sock,stream)
                try:
                    send(sock,8,struct.pack('!H',1000))
                except OSError:
                    pass
        except OSError as err:
            say('Verbindungsfehler. '+str(err))
            addr=input('Lokale IP des ESP eingeben oder mit Enter die bisherige Adresse behalten: ').strip()
            if addr.lower()=='q':
                return
            host=addr or host
        except ValueError as err:
            say('Hinweis: '+str(err))
        say('\nEnter für einen weiteren Durchgang, Q zum Beenden.')

if __name__=='__main__':
    try:
        main()
    except (EOFError,KeyboardInterrupt):
        pass
