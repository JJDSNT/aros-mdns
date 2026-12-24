import glob,re,os
for f in sorted(glob.glob(os.path.expanduser('~/aros-mdns/.work/runs/cn2-*/serial.log'))):
    s=open(f,encoding='latin-1').read(); o=open(f.replace('serial.log','upper/out/cunit-net-tcpinfo.txt'),encoding='latin-1').read()
    print(f.split('/')[-2],'|',' ; '.join(re.findall(r'(\d) x 4 MB over the loopback: send buffer (\d+ -> \d+)',o)[i][0]+'x '+re.findall(r'(\d) x 4 MB over the loopback: send buffer (\d+ -> \d+)',o)[i][1] for i in range(len(re.findall(r'\d x 4 MB over the loopback: send',o)))))
    for l in re.findall(r'\[AUTOSIZE\] (looks.*)',s): 
        if int(l.split()[1])>900: print('     ',l)
