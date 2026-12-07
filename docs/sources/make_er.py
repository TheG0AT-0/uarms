import subprocess, html, collections
OWNER = {}
for t in "students faculty admin_staff users audit_log".split(): OWNER[t]='A'
for t in "departments programmes courses programme_courses semesters course_offerings enrollments".split(): OWNER[t]='B'
for t in "grades grade_scale grade_history fee_structure fee_payments graduation_classes".split(): OWNER[t]='C'
COL = {'A':('#1F5FA8','#DCE9F7'), 'B':('#2E7D4F','#DDEFE3'), 'C':('#B35A00','#FBE8D2')}

def q(sql):
    out = subprocess.run(['mysql','-uroot','-N','-B','uarms_db','-e',sql],capture_output=True,text=True,check=True).stdout
    return [l.split('\t') for l in out.rstrip('\n').split('\n') if l]

cols = q("SELECT table_name, column_name, column_type, is_nullable, column_key FROM information_schema.columns "
         "WHERE table_schema='uarms_db' AND table_name IN (SELECT table_name FROM information_schema.tables WHERE table_schema='uarms_db' AND table_type='BASE TABLE') "
         "ORDER BY table_name, ordinal_position")
fks = q("SELECT table_name, column_name, referenced_table_name, referenced_column_name FROM information_schema.key_column_usage "
        "WHERE table_schema='uarms_db' AND referenced_table_name IS NOT NULL ORDER BY table_name, column_name")
uniq = set((t,c) for t,c,k in [(r[0],r[1],r[4]) for r in cols] if k=='UNI')
nullable = {(r[0],r[1]) for r in cols if r[3]=='YES'}
fkcols = {(t,c) for t,c,_,_ in fks}
tables = collections.OrderedDict()
for t,c,ty,nl,key in cols: tables.setdefault(t,[]).append((c,ty,nl,key))
SKIP = {'created_at','updated_at'}

def node(t):
    dark, light = COL[OWNER[t]]
    rows = ''.join(
        '<TR><TD ALIGN="LEFT" BGCOLOR="%s"><FONT POINT-SIZE="9">%s</FONT></TD><TD ALIGN="LEFT" BGCOLOR="%s"><FONT POINT-SIZE="9">%s%s</FONT></TD><TD ALIGN="LEFT" BGCOLOR="%s"><FONT POINT-SIZE="8" COLOR="#555555">%s</FONT></TD></TR>' % (
            light, ('PK' if key=='PRI' else ('FK' if (t,c) in fkcols else '&nbsp;')),
            light, ('<B>%s</B>' % c if key=='PRI' else html.escape(c)), (' (unique)' if key=='UNI' and (t,c) not in fkcols else ''),
            light, html.escape(ty.replace('enum','enum').replace("'",'')[:46]))
        for c,ty,nl,key in tables[t] if c not in SKIP)
    return ('"%s" [shape=plain label=<<TABLE BORDER="1" CELLBORDER="0" CELLSPACING="0" CELLPADDING="3" COLOR="%s">'
            '<TR><TD COLSPAN="3" BGCOLOR="%s"><FONT COLOR="white"><B>%s</B></FONT></TD></TR>%s</TABLE>>];') % (t, dark, dark, t, rows)

dot = ['digraph ER { labelloc=t; fontsize=18; label="UARMS database diagram (uarms_db, MySQL 8, 18 tables)"; rankdir=LR; nodesep=0.35; ranksep=1.1; splines=true; fontname="DejaVu Sans"; node [fontname="DejaVu Sans"]; edge [fontname="DejaVu Sans", fontsize=8, color="#444444"];']
for t in tables: dot.append(node(t))
for t,c,rt,rc in fks:
    one_to_one = (t,c) in uniq
    opt = (t,c) in nullable
    head = ('teeodot' if opt else 'teetee') if one_to_one else ('crowodot' if opt else 'crow')
    dot.append('"%s" -> "%s" [dir=both, arrowtail=tee, arrowhead=%s, label="%s"];' % (rt, t, head, c))
# legend
dot.append('legend [shape=plain label=<<TABLE BORDER="1" CELLBORDER="0" CELLSPACING="2" CELLPADDING="4" COLOR="#999999">'
  '<TR><TD COLSPAN="3"><B>Legend</B></TD></TR>'
  '<TR><TD BGCOLOR="%s"><FONT COLOR="white" POINT-SIZE="9">Person A: People and Access</FONT></TD>'
  '<TD BGCOLOR="%s"><FONT COLOR="white" POINT-SIZE="9">Person B: Academic Structure</FONT></TD>'
  '<TD BGCOLOR="%s"><FONT COLOR="white" POINT-SIZE="9">Person C: Assessment, Fees, Reports</FONT></TD></TR>'
  '<TR><TD COLSPAN="3"><FONT POINT-SIZE="8">Crow foot = many, bar = one, circle = optional. Every table also has created_at and updated_at.</FONT></TD></TR></TABLE>>];' % (COL['A'][0],COL['B'][0],COL['C'][0]))
dot.append('}')
open('er.dot','w').write('\n'.join(dot))
