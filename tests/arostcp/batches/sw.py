import sys,glob,os,importlib.machinery as m,importlib.util as u,collections
l=m.SourceFileLoader('s','summary.sh');s=u.module_from_spec(u.spec_from_loader('s',l));l.exec_module(s)
n=sys.argv[1]; c=collections.Counter()
for d in sorted(glob.glob(os.path.expanduser(f'~/aros-mdns/.work/runs/{n}-*'))):
    p='cunit-net-'+d.split(n+'-')[1]; rid=[x[7:] for x in s.read(d+'/manifest.txt').split('\n') if x.startswith('run_id=')][0]
    r=s.program(s.read(f'{d}/upper/out/{p}.txt'),s.returned(s.read(f'{d}/upper/out/{p}.rc'),rid)); c[r['state']]+=1
    if r['state']!='PASS': print('\n'.join(x[:170] for x in s.show(p,r)))
print(c)
