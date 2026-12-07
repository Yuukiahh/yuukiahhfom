#!/usr/bin/env python3
"""Gegentest fuer die Tests: baut absichtlich Fehler in den EA ein und prueft,
ob die Testsuite jeden einzelnen bemerkt ("KILLED").  Ein "SURVIVED" bedeutet,
dass den Tests ein Fall fehlt.  Aufruf:  python3 mutation_test.py   (dauert einige Minuten)
"""
import os, shutil, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
EA = os.path.join(HERE, '..', 'GoldStraddleScalper.mq5')
src = open(EA, encoding='ascii').read()
muts=[
 ('entry distance +0.01', '   double buyPrice=NormPrice(tick.ask+dist);', '   double buyPrice=NormPrice(tick.ask+dist+0.01);'),
 ('trail starts at >= 0.50', '         double profit=tick.bid-open;\n         if(profit<=g_trailStart+eps)', '         double profit=tick.bid-open;\n         if(profit<g_trailStart-eps)'),
 ('opposite order not deleted', '      if(st.buyStops+st.sellStops>0)\n         RemoveAllPendings("Position offen");', '      if(false)\n         RemoveAllPendings("Position offen");'),
 ('no in-flight guard', '   if(ticket==0)\n      return(0);\n   if(ticket==liveTicket)\n      return(1);', '   if(ticket==0)\n      return(0);\n   ticket=0;\n   return(0);\n   if(ticket==liveTicket)\n      return(1);'),
 ('SL may loosen', '         if(newSL<sl+g_trailStep-eps)\n            continue;', '         if(false)\n            continue;'),
 ('half pair left', '      if(ts!=0)\n         RemoveOrder(ts,"Paar unvollstaendig");\n      RemoveOrder(tb,"Paar unvollstaendig");', '      if(ts!=0)\n         RemoveOrder(ts,"Paar unvollstaendig");'),
 ('SL distance 0.99', '   double buySL=NormPrice(buyPrice-slDist);', '   double buySL=NormPrice(buyPrice-slDist+0.01);'),
 ('sell trail uses bid', '            double newSL=NormPrice(tick.ask+trailDist);', '            double newSL=NormPrice(tick.bid+trailDist);'),
 ('re-centres pendings', '   if(st.buyStops==1 && st.sellStops==1)\n     {\n      g_status="Warte auf Ausbruch (BUY STOP + SELL STOP aktiv)";\n      return;\n     }', '   if(st.buyStops==1 && st.sellStops==1)\n     {\n      RemoveAllPendings("x");\n      return;\n     }'),
 ('no spread calm-down', '      g_spreadCalmMs=NowMs()+5000;', '      g_spreadCalmMs=0;'),
]

work = tempfile.mkdtemp(prefix='gss_mut_')
res = []
bad = 0
for i, (name, old, new) in enumerate(muts):
    if src.count(old) != 1:
        res.append((name, 'PATTERN NOT FOUND (%d)' % src.count(old))); bad += 1; continue
    d = os.path.join(work, 'm%d' % i)
    os.makedirs(d)
    with open(os.path.join(d, 'ea.mq5'), 'w', encoding='ascii') as fh:
        fh.write(src.replace(old, new))
    subprocess.run([sys.executable, os.path.join(HERE, 'mq5_to_cpp.py'), os.path.join(d, 'ea.mq5'),
                    os.path.join(d, 'ea.gen.inc')], check=True, capture_output=True)
    # copy the tests next to the mutated EA so that "ea.gen.inc" resolves to the mutant
    for f in ('test_ea.cpp', 'adapter.h'):
        shutil.copy(os.path.join(HERE, f), os.path.join(d, f))
    c = subprocess.run([os.environ.get('CXX', 'g++'), '-std=c++17', '-O1', '-Wno-unused', '-I' + d, '-I' + HERE,
                        os.path.join(d, 'test_ea.cpp'), '-o', os.path.join(d, 't')], capture_output=True, text=True)
    if c.returncode != 0:
        res.append((name, 'COMPILE ERROR ' + c.stderr[:200])); bad += 1; continue
    r = subprocess.run([os.path.join(d, 't')], capture_output=True, text=True, timeout=900)
    fails = [l.split('  ')[1].strip() for l in r.stdout.split('\n') if l.startswith('FAIL  ')]
    if r.returncode != 0:
        res.append((name, 'KILLED by: ' + ', '.join(fails[:6])))
    else:
        res.append((name, 'SURVIVED (tests did not notice!)')); bad += 1
shutil.rmtree(work, ignore_errors=True)
for n, r in res:
    print('%-28s -> %s' % (n, r))
print('%d of %d mutants killed' % (len(muts) - bad, len(muts)))
sys.exit(1 if bad else 0)
