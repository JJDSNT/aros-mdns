import sys,glob,importlib.machinery as m,importlib.util as u,os
l=m.SourceFileLoader('s','summary.sh');s=u.module_from_spec(u.spec_from_loader('s',l));l.exec_module(s)
for r in sys.argv[1:]:
    for f in sorted(glob.glob(f'{os.path.expanduser("~")}/aros-mdns/.work/runs/{r}-*/upper/out/cunit-net-*.txt')):
        p=s.program(s.read(f),0)
        for t in sorted(p['broke']): print(r,'one' if '-one/' in f else 'two',os.path.basename(f)[:-4],'|',t)
