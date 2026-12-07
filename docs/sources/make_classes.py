import subprocess, html
FONT='DejaVu Sans'
def cls(name, attrs, methods, stereo=None, abstract=False, color='#1F5FA8', light='#DCE9F7', ext=False):
    def lines(items):
        if not items: return '<TR><TD ALIGN="LEFT"><FONT POINT-SIZE="9">&nbsp;</FONT></TD></TR>'
        return ''.join('<TR><TD ALIGN="LEFT" BALIGN="LEFT"><FONT POINT-SIZE="9">%s</FONT></TD></TR>' % html.escape(i) for i in items)
    title = ('<I>%s</I>' % name) if abstract else name
    st = '<TR><TD><FONT POINT-SIZE="8">&laquo;%s&raquo;</FONT></TD></TR>' % stereo if stereo else ''
    border = 'STYLE="dashed"' if ext else ''
    return ('"%s" [shape=plain, label=<<TABLE BORDER="1" CELLBORDER="0" CELLSPACING="0" CELLPADDING="3" COLOR="%s" BGCOLOR="%s" %s>'
            '%s<TR><TD><B>%s</B></TD></TR><HR/>%s<HR/>%s</TABLE>>];') % (name, color, light, border, st, title, lines(attrs), lines(methods))

def render(fname, title, nodes, edges, extra=''):
    d = ['digraph C { rankdir=BT; nodesep=0.5; ranksep=0.75; splines=true; labelloc=t; fontsize=14; label="%s"; fontname="%s";' % (title, FONT),
         'node [fontname="%s"]; edge [fontname="%s", fontsize=9, color="#333333"];' % (FONT, FONT), extra]
    d += nodes + edges + ['}']
    open(fname+'.dot','w').write('\n'.join(d))
    subprocess.run(['dot','-Tpng','-Gdpi=130',fname+'.dot','-o',fname+'.png'],check=True)

INH = 'arrowhead=empty'
ASSOC = 'arrowhead=none'
DEP = 'style=dashed, arrowhead=vee'
COMP = 'dir=both, arrowtail=diamond, arrowhead=none'     # filled diamond at the owner (tail)
AGG = 'dir=both, arrowtail=odiamond, arrowhead=none'

# ---------- Figure 1: domain classes ----------
n=[]
n.append(cls('Person',
  ['- m_id : int','- m_identifier : string','- m_firstName : string','- m_middleName : string','- m_lastName : string',
   '- m_dateOfBirth : string','- m_gender : string','- m_email : string','- m_phone : string','- m_address : string',
   '- m_nationality : string','- m_emergencyContactName : string','- m_emergencyContactPhone : string','- m_isActive : bool'],
  ['+ getRole() : string  {abstract}','+ displayProfile(out) : void  {abstract}','+ getFullName() : string',
   '+ getId(), getIdentifier(), getEmail() ...  (accessors)','+ setFirstName(value) / setLastName(value)','+ setEmail(value)  (validates)',
   '+ setPhone(), setAddress(), setActive() ...  (mutators)','# displayCommonFields(out) : void'], abstract=True))
n.append(cls('Student',['- m_programmeId : int','- m_admissionDate : string','- m_previousSchool : string','- m_status : string'],
  ['+ getRole() : string','+ displayProfile(out) : void','+ setStatus(value) : void','+ isValidStatus(value) : bool  {static}','+ getProgrammeId(), getStatus() ...']))
n.append(cls('Faculty',['- m_departmentId : int','- m_academicRank : string','- m_highestQualification : string','- m_hireDate : string'],
  ['+ getRole() : string','+ displayProfile(out) : void','+ getDepartmentId(), getAcademicRank() ...']))
n.append(cls('AdminStaff',['- m_jobTitle : string','- m_office : string','- m_hireDate : string'],
  ['+ getRole() : string','+ displayProfile(out) : void','+ getJobTitle(), getOffice() ...']))
n.append(cls('User',['- m_userId : int','- m_username : string','- m_role : Role','- m_personId : int'],
  ['+ getUserId() : int','+ getUsername() : string','+ getRole() : Role','+ getPersonId() : int','+ getRoleName() : string',
   '+ roleFromString(text) : Role  {static}','+ roleToString(role) : string  {static}']))
n.append(cls('Role',['ADMIN','FACULTY','STUDENT'],[],stereo='enumeration',color='#555555',light='#EEEEEE'))
n.append(cls('Programme',['(Person B) programme_id, name, ...'],[],color='#2E7D4F',light='#DDEFE3',ext=True))
n.append(cls('Department',['(Person B) department_id, name, ...'],[],color='#2E7D4F',light='#DDEFE3',ext=True))
n.append(cls('Enrollment',['(Person B) enrollment_id, status, ...'],[],color='#2E7D4F',light='#DDEFE3',ext=True))
e=[]
for sub in ('Student','Faculty','AdminStaff'):
    e.append('"%s" -> "Person" [%s];' % (sub, INH))
e.append('"User" -> "Person" [%s, headlabel="1", taillabel="0..1", label="logs in as\\n(personId)", labeldistance=2.2];' % ASSOC)
e.append('"User" -> "Role" [%s, label="has"];' % ASSOC)
e.append('"Student" -> "Programme" [%s, headlabel="0..1", taillabel="*", label="studies in"];' % ASSOC)
e.append('"Faculty" -> "Department" [%s, headlabel="0..1", taillabel="*", label="belongs to"];' % ASSOC)
e.append('"Enrollment" -> "Student" [%s, headlabel="1", taillabel="*", label="registers"];' % ASSOC)
render('class_a1','Class diagram 1 - People domain classes (Person A)', n, e, 'newrank=true;')

# ---------- Figure 2: services and screens ----------
n=[]
n.append(cls('DatabaseManager',['- m_connection : sql::Connection','- m_transactionDepth : int'],
  ['+ prepare(sql) : PreparedStatement','+ beginTransaction() : void','+ commit() : void','+ rollback() : void','+ guarded(work) : T'],color='#555555',light='#EEEEEE'))
n.append(cls('DbException',['- m_errorCode : int','- m_sqlState : string'],['+ getErrorCode() : int','+ getSqlState() : string','+ isDuplicateKey() : bool','+ isForeignKeyViolation() : bool'],color='#555555',light='#EEEEEE'))
n.append(cls('AuditLogger',['- m_db : DatabaseManager&'],['+ log(userId, action, entityType, entityId, details) : void','+ readPage(page, total) : vector<string>']))
n.append(cls('AuthService',['- m_db : DatabaseManager&','- m_audit : AuditLogger&'],
  ['+ login(username, password, message) : optional<User>','+ changePassword(userId, old, new, message) : bool','+ createAccount(role, personId, username, password) : int',
   '+ resetPassword(role, personId, newPassword) : bool','+ findUsername(role, personId) : string']))
n.append(cls('PasswordHasher',[],['+ hash(password) : string  {static}','+ verify(password, stored) : bool  {static}','+ isAcceptable(password, reason) : bool  {static}','+ generateTemporaryPassword() : string  {static}']))
n.append(cls('Sha256',[],['+ hashHex(data) : string  {static}']))
for r,ent in (('StudentRepository','Student'),('FacultyRepository','Faculty'),('AdminStaffRepository','AdminStaff')):
    n.append(cls(r,['- m_db : DatabaseManager&'],['+ create(%s) : int' % ent.lower(),'+ findById(id) : optional<%s>' % ent,'+ search(keyword, page, total) : vector<%s>' % ent,'+ update(%s) : bool' % ent.lower(),'+ deactivate(id) : bool']))
n.append(cls('PeopleAdminMenu',['- m_admin : User','- m_students : StudentRepository','- m_faculty : FacultyRepository','- m_adminStaff : AdminStaffRepository'],
  ['+ run() : void','- captureStudent(), browseStudents(), editStudent(), removeStudent()','- captureFaculty(), browseFaculty(), editFaculty(), removeFaculty()','- captureAdminStaff(), browseAdminStaff(), ...','- resetPasswordScreen() : void','- auditScreen() : void']))
n.append(cls('SelfServiceMenu',['- m_user : User','- m_students : StudentRepository','- m_faculty : FacultyRepository','- m_adminStaff : AdminStaffRepository'],
  ['+ run() : void','- showProfile() : void','- updateContactDetails() : void','- changePassword() : void','- loadPerson() : unique_ptr<Person>']))
n.append(cls('ConsoleIO',[],['+ readLine(prompt) : string  {static}','+ readInt(prompt, low, high) : int','+ readDate(prompt, current) : string','+ readEmail(prompt, current) : string','+ readPassword(prompt) : string','+ confirm(prompt) : bool','+ isValidDate(text) : bool']))
n.append(cls('Router (main.cpp)',[],['+ main() : int','- adminSession(), facultySession(), studentSession()'],stereo='login and role router'))
n.append(cls('Module entry points',[],['academic::runAcademicAdminMenu(db)','academic::runRegistrationMenu(db, studentId)','academic::runClassListMenu(db, facultyId)','assessment::runGradingMenu(db, facultyId)','assessment::runReportsMenu(db)','assessment::runStudentRecordsMenu(db, studentId)'],stereo='Persons B and C',color='#2E7D4F',light='#DDEFE3',ext=True))
n.append(cls('Person hierarchy',['Student, Faculty, AdminStaff, User','(Class diagram 1)'],[],color='#999999',light='#FFFFFF',ext=True))
e=[]
for r in ('StudentRepository','FacultyRepository','AdminStaffRepository','AuditLogger','AuthService'):
    e.append('"%s" -> "DatabaseManager" [%s, label="uses"];' % (r,DEP))
e.append('"AuthService" -> "AuditLogger" [%s];' % AGG)
e.append('"AuthService" -> "PasswordHasher" [%s];' % DEP)
e.append('"PasswordHasher" -> "Sha256" [%s];' % DEP)
e.append('"DatabaseManager" -> "DbException" [%s, label="throws"];' % DEP)
for m in ('PeopleAdminMenu','SelfServiceMenu'):
    for r in ('StudentRepository','FacultyRepository','AdminStaffRepository'):
        e.append('"%s" -> "%s" [%s];' % (m,r,COMP))
    e.append('"%s" -> "AuthService" [%s];' % (m,AGG))
    e.append('"%s" -> "ConsoleIO" [%s];' % (m,DEP))
e.append('"PeopleAdminMenu" -> "AuditLogger" [%s];' % AGG)
e.append('"SelfServiceMenu" -> "AuditLogger" [%s];' % AGG)
for r in ('StudentRepository','FacultyRepository','AdminStaffRepository'):
    e.append('"%s" -> "Person hierarchy" [%s, label="creates"];' % (r,DEP))
e.append('"Router (main.cpp)" -> "AuthService" [%s, label="login"];' % DEP)
e.append('"Router (main.cpp)" -> "PeopleAdminMenu" [%s];' % DEP)
e.append('"Router (main.cpp)" -> "SelfServiceMenu" [%s];' % DEP)
e.append('"Router (main.cpp)" -> "Module entry points" [%s, label="routes by role"];' % DEP)
render('class_a2','Class diagram 2 - Services, repositories and screens (Person A)', n, e)
print('done')
