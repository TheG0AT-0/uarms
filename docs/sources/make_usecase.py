import subprocess
COL = {'A':('#1F5FA8','#DCE9F7'), 'B':('#2E7D4F','#DDEFE3'), 'C':('#B35A00','#FBE8D2')}
HEAD = ('digraph UC { rankdir=LR; nodesep=0.28; ranksep=1.6; fontname="DejaVu Sans"; node [fontname="DejaVu Sans", fontsize=10]; '
        'edge [fontname="DejaVu Sans", fontsize=8, color="#555555", arrowhead=none];\n')

def actor(name):
    return '"%s" [shape=none, image="actor.png", label="%s", labelloc=b, imagescale=false, fixedsize=true, width=0.9, height=1.5, fontsize=11];' % (name, name)

def build(title, ucs, uses, includes, fname):
    # ucs: list of (id, label, owner); uses: list of (actor, id); includes: list of (from, to)
    d = [HEAD]
    d.append('labelloc=t; label="%s"; fontsize=14;' % title)
    for a in ('Admin','Faculty','Student'):
        d.append(actor(a))
    d.append('subgraph cluster_sys { label="UARMS system"; style=rounded; color="#777777"; fontsize=11;')
    for uid,label,owner in ucs:
        dark,light = COL[owner]
        d.append('"%s" [shape=ellipse, style=filled, fillcolor="%s", color="%s", label="%s"];' % (uid, light, dark, label))
    d.append('}')
    for a,u in uses:
        if a == 'Admin': d.append('"Admin" -> "%s";' % u)
        else: d.append('"%s" -> "%s" [dir=none];' % (u, a))
    for f,t in includes:
        d.append('"%s" -> "%s" [style=dashed, arrowhead=vee, label="«include»", fontcolor="#333333"];' % (f,t))
    d.append('{rank=min; "Admin";} {rank=max; "Faculty"; "Student";}')
    d.append('}')
    open(fname+'.dot','w').write('\n'.join(d))
    subprocess.run(['dot','-Tpng','-Gdpi=130',fname+'.dot','-o',fname+'.png'],check=True)

# ---- Person A section ----
A = [('login','Log In','A'),('profile','View / Update<br/>Own Profile','A'),('pwd','Change Own<br/>Password','A'),
     ('capS','Capture Student<br/>(Admission form)','A'),('capF','Capture Faculty /<br/>Admin Staff','A'),
     ('crud','Search, View, Edit<br/>and Remove People','A'),('reset','Reset Password /<br/>Unlock Account','A'),
     ('audit','View Audit Log','A'),('acct','Create Login<br/>Account','A'),('rec','Record Audit<br/>Entry','A')]
uses = [('Admin',u) for u in ['login','profile','pwd','capS','capF','crud','reset','audit']] + \
       [(a,u) for a in ('Faculty','Student') for u in ['login','profile','pwd']]
inc = [('capS','acct'),('capF','acct'),('capS','rec'),('capF','rec'),('crud','rec'),('reset','rec'),('login','rec')]
build('Use case diagram - Module 1: People and Access (Person A)', [(i,l.replace('<br/>','\\n'),o) for i,l,o in A], uses, inc, 'usecase_a')

# ---- Whole system overview ----
S = A[:9] + [
 ('dept','Manage Departments,\\nProgrammes, Courses','B'),('sem','Manage Semesters\\nand Offerings','B'),
 ('reg','Register for\\nCourses','B'),('drop','Drop a Course','B'),('myreg','View My\\nRegistrations','B'),('cls','View Class List','B'),
 ('rules','Check Registration\\nRules','B'),
 ('grade','Assign / Edit Grades','C'),('lock','Lock Grades','C'),('mygr','View My Grades','C'),
 ('fees','Manage Fees\\nand Payments','C'),('myfee','View My Fee\\nStatement','C'),
 ('trans','Generate / View\\nTranscript','C'),('grad','Generate Graduating\\nList','C'),('sheet','Class Grade Sheet','C'),('owing','Outstanding\\nFees Report','C'),
 ('hist','Log Grade Change','C'),('gpa','Calculate GPA','C')]
S = [(i,l.replace('<br/>','\\n'),o) for i,l,o in S]
uses2 = [('Admin',u) for u in ['login','profile','pwd','capS','capF','crud','reset','audit','dept','sem','reg','drop','grade','lock','fees','trans','grad','sheet','owing']] + \
        [('Faculty',u) for u in ['login','profile','pwd','dept','cls','grade','sheet']] + \
        [('Student',u) for u in ['login','profile','pwd','dept','reg','drop','myreg','mygr','myfee','trans']]
inc2 = [('capS','acct'),('capF','acct'),('reg','rules'),('grade','hist'),('trans','gpa'),('grad','gpa')]
build('Use case diagram - UARMS overview (merged draft: A = blue, B = green, C = orange)', S, uses2, inc2, 'usecase_all')

def build_cols(title, ucs, uses, includes, fname):
    d=[HEAD.replace('rankdir=LR;','rankdir=LR; newrank=true; splines=polyline;')]
    d.append('labelloc=t; label="%s"; fontsize=14;' % title)
    for a in ('Admin','Faculty','Student'): d.append(actor(a))
    names={'A':'Module 1: People and Access','B':'Module 2: Academic Structure','C':'Module 3: Assessment, Fees, Reports'}
    for m in 'ABC':
        dark,light=COL[m]
        d.append('subgraph cluster_%s { label="%s"; style=rounded; color="%s"; fontsize=11; fontcolor="%s";' % (m,names[m],dark,dark))
        for uid,label,owner in ucs:
            if owner==m: d.append('"%s" [shape=ellipse, style=filled, fillcolor="%s", color="%s", label="%s"];' % (uid,light,dark,label))
        d.append('}')
    for m in 'ABC':
        ids=[u for u,_,o in ucs if o==m]
        d.append('{rank=same; %s}' % ' '.join('"%s"'%i for i in ids))
    # force column order A -> B -> C and actors at the ends
    d.append('"login" -> "dept" [style=invis, weight=20]; "dept" -> "grade" [style=invis, weight=20];')
    for a,u in uses:
        if a=='Admin': d.append('"Admin" -> "%s" [color="#999999"];' % u)
        else: d.append('"%s" -> "%s" [dir=none, color="%s"];' % (u,a,'#2255aa' if a=='Faculty' else '#aa5500'))
    for f,t in includes: d.append('"%s" -> "%s" [style=dashed, arrowhead=vee, label="«include»", fontcolor="#333333"];' % (f,t))
    d.append('{rank=min; "Admin";} {rank=max; "Faculty"; "Student";}')
    d.append('}')
    open(fname+'.dot','w').write('\n'.join(d))
    subprocess.run(['dot','-Tpng','-Gdpi=130',fname+'.dot','-o',fname+'.png'],check=True)
build_cols('Use case diagram - UARMS overview (merged draft)\nAdmin edges grey, Faculty edges blue, Student edges brown', S, uses2, inc2, 'usecase_all')
print('ok')
