#pragma once
// PeopleAdminForm.h - Admin-only CRUD, paginated search, password reset and soft-delete for Students, Faculty, AdminStaff.
#include <stdexcept>
#include <vector>
#include "../Common/IDatabase.h"
#include "../Common/UarmsException.h"
#include "../Common/cpp\Common\UserContext.h"
#include "AdminStaffRepository.h"
#include "AuditLogger.h"
#include "AuthService.h"
#include "Config.h"
#include "FacultyRepository.h"
#include "PasswordHasher.h"
#include "SqlHelpers.h"
#include "StudentRepository.h"
#include "TransactionManager.h"
#include "WinFormsHelpers.h"

namespace uarms
{
    namespace people
    {
        namespace ui
        {

            using namespace System;
            using namespace System::Drawing;
            using namespace System::Windows::Forms;

        public
            ref class PeopleAdminForm : public Form
            {
            public:
                PeopleAdminForm(IDatabase &db, const UserContext &ctx)
                    : m_db(db), m_ctx(ctx), m_page(1), m_total(0), m_selectedId(0)
                {
                    m_ctx.requireAdmin("manage people records");
                    InitializeComponent();
                    loadList();
                }

            private:
                IDatabase &m_db;
                const UserContext &m_ctx;
                int m_page;
                int m_total;
                int m_selectedId;

                ComboBox ^ cmbType;
                TextBox ^ txtSearch;
                DataGridView ^ grid;
                Label ^ lblPage;
                Button ^ btnPrev;
                Button ^ btnNext;

                TextBox ^ txtFirst;
                TextBox ^ txtMiddle;
                TextBox ^ txtLast;
                TextBox ^ txtEmail;
                TextBox ^ txtPhone;
                TextBox ^ txtDob;
                TextBox ^ txtGender;
                TextBox ^ txtAddress;
                TextBox ^ txtNationality;
                TextBox ^ txtEmergName;
                TextBox ^ txtEmergPhone;
                TextBox ^ txtExtra1;   // programme_id / department_id / job_title
                TextBox ^ txtExtra2;   // admission_date / academic_rank / office
                TextBox ^ txtExtra3;   // previous_school / qualification / hire_date
                ComboBox ^ cmbStatus;  // Student status
                TextBox ^ txtHireDate; // Faculty hire_date
                Label ^ lblExtra1;
                Label ^ lblExtra2;
                Label ^ lblExtra3;
                Label ^ lblExtra4;

                void InitializeComponent()
                {
                    this->Text = "UARMS - People Management (Admin)";
                    this->ClientSize = Drawing::Size(980, 620);
                    this->StartPosition = FormStartPosition::CenterParent;

                    Label ^ lblKind = gcnew Label();
                    lblKind->Text = "Record Type:";
                    lblKind->Location = Point(15, 18);
                    lblKind->AutoSize = true;

                    cmbType = gcnew ComboBox();
                    cmbType->DropDownStyle = ComboBoxStyle::DropDownList;
                    cmbType->Items->AddRange(gcnew array<Object ^>{"Students", "Faculty", "Admin Staff"});
                    cmbType->SelectedIndex = 0;
                    cmbType->Location = Point(100, 15);
                    cmbType->Width = 140;
                    cmbType->SelectedIndexChanged += gcnew EventHandler(this, &PeopleAdminForm::onTypeChanged);

                    txtSearch = gcnew TextBox();
                    txtSearch->Location = Point(255, 15);
                    txtSearch->Width = 220;

                    Button ^ btnSearch = gcnew Button();
                    btnSearch->Text = "Search";
                    btnSearch->Location = Point(485, 14);
                    btnSearch->Click += gcnew EventHandler(this, &PeopleAdminForm::onSearch);

                    grid = gcnew DataGridView();
                    grid->Location = Point(15, 50);
                    grid->Size = Drawing::Size(550, 505);
                    grid->ReadOnly = true;
                    grid->AllowUserToAddRows = false;
                    grid->SelectionMode = DataGridViewSelectionMode::FullRowSelect;
                    grid->MultiSelect = false;
                    grid->AutoSizeColumnsMode = DataGridViewAutoSizeColumnsMode::Fill;
                    grid->SelectionChanged += gcnew EventHandler(this, &PeopleAdminForm::onSelectionChanged);

                    btnPrev = gcnew Button();
                    btnPrev->Text = "< Prev";
                    btnPrev->Location = Point(15, 565);
                    btnPrev->Click += gcnew EventHandler(this, &PeopleAdminForm::onPrev);

                    lblPage = gcnew Label();
                    lblPage->Location = Point(105, 570);
                    lblPage->Size = Drawing::Size(200, 20);

                    btnNext = gcnew Button();
                    btnNext->Text = "Next >";
                    btnNext->Location = Point(315, 565);
                    btnNext->Click += gcnew EventHandler(this, &PeopleAdminForm::onNext);

                    // Right panel: form fields
                    int rx = 585;
                    int y = 18;
                    auto addField = [&](String ^ caption, TextBox ^ % box)
                    {
                        Label ^ l = gcnew Label();
                        l->Text = caption;
                        l->Location = Point(rx, y + 3);
                        l->Size = Drawing::Size(130, 20);
                        box = gcnew TextBox();
                        box->Location = Point(rx + 135, y);
                        box->Width = 240;
                        this->Controls->Add(l);
                        this->Controls->Add(box);
                        y += 28;
                        return l;
                    };

                    addField("First Name*:", txtFirst);
                    addField("Middle Name:", txtMiddle);
                    addField("Last Name*:", txtLast);
                    addField("Email*:", txtEmail);
                    addField("Phone:", txtPhone);
                    addField("DOB (YYYY-MM-DD):", txtDob);
                    addField("Gender:", txtGender);
                    addField("Address:", txtAddress);
                    addField("Nationality:", txtNationality);
                    addField("Emergency Name:", txtEmergName);
                    addField("Emergency Phone:", txtEmergPhone);
                    lblExtra1 = addField("Programme ID:", txtExtra1);
                    lblExtra2 = addField("Admission Date:", txtExtra2);
                    lblExtra3 = addField("Previous School:", txtExtra3);

                    lblExtra4 = gcnew Label();
                    lblExtra4->Text = "Status:";
                    lblExtra4->Location = Point(rx, y + 3);
                    lblExtra4->Size = Drawing::Size(130, 20);
                    cmbStatus = gcnew ComboBox();
                    cmbStatus->DropDownStyle = ComboBoxStyle::DropDownList;
                    cmbStatus->Items->AddRange(gcnew array<Object ^>{"ACTIVE", "DEFERRED", "WITHDRAWN", "GRADUATED"});
                    cmbStatus->SelectedIndex = 0;
                    cmbStatus->Location = Point(rx + 135, y);
                    cmbStatus->Width = 240;
                    txtHireDate = gcnew TextBox();
                    txtHireDate->Location = Point(rx + 135, y);
                    txtHireDate->Width = 240;
                    txtHireDate->Visible = false;
                    this->Controls->AddRange(gcnew array<Control ^>{lblExtra4, cmbStatus, txtHireDate});
                    y += 38;

                    Button ^ btnNew = gcnew Button();
                    btnNew->Text = "Clear / New";
                    btnNew->Location = Point(rx, y);
                    btnNew->Size = Drawing::Size(115, 30);
                    btnNew->Click += gcnew EventHandler(this, &PeopleAdminForm::onClear);

                    Button ^ btnSave = gcnew Button();
                    btnSave->Text = "Save (Create / Update)";
                    btnSave->Location = Point(rx + 125, y);
                    btnSave->Size = Drawing::Size(150, 30);
                    btnSave->Click += gcnew EventHandler(this, &PeopleAdminForm::onSave);

                    Button ^ btnResetPw = gcnew Button();
                    btnResetPw->Text = "Reset Password";
                    btnResetPw->Location = Point(rx, y + 38);
                    btnResetPw->Size = Drawing::Size(135, 30);
                    btnResetPw->Click += gcnew EventHandler(this, &PeopleAdminForm::onResetPassword);

                    Button ^ btnDelete = gcnew Button();
                    btnDelete->Text = "Deactivate";
                    btnDelete->Location = Point(rx + 145, y + 38);
                    btnDelete->Size = Drawing::Size(130, 30);
                    btnDelete->Click += gcnew EventHandler(this, &PeopleAdminForm::onDeactivate);

                    this->Controls->AddRange(gcnew array<Control ^>{
                        lblKind, cmbType, txtSearch, btnSearch, grid, btnPrev, lblPage, btnNext,
                        btnNew, btnSave, btnResetPw, btnDelete});
                }

                Role currentRole()
                {
                    switch (cmbType->SelectedIndex)
                    {
                    case 1:
                        return Role::FACULTY;
                    case 2:
                        return Role::ADMIN;
                    default:
                        return Role::STUDENT;
                    }
                }

                void updateExtraLabels()
                {
                    Role r = currentRole();
                    if (r == Role::STUDENT)
                    {
                        lblExtra1->Text = "Programme ID:";
                        lblExtra2->Text = "Admission Date:";
                        lblExtra3->Text = "Previous School:";
                        lblExtra4->Text = "Status:";
                        lblExtra4->Visible = true;
                        cmbStatus->Visible = true;
                        txtHireDate->Visible = false;
                    }
                    else if (r == Role::FACULTY)
                    {
                        lblExtra1->Text = "Department ID:";
                        lblExtra2->Text = "Academic Rank:";
                        lblExtra3->Text = "Qualification:";
                        lblExtra4->Text = "Hire Date:";
                        lblExtra4->Visible = true;
                        cmbStatus->Visible = false;
                        txtHireDate->Visible = true;
                    }
                    else
                    {
                        lblExtra1->Text = "Job Title:";
                        lblExtra2->Text = "Office:";
                        lblExtra3->Text = "Hire Date:";
                        lblExtra4->Visible = false;
                        cmbStatus->Visible = false;
                        txtHireDate->Visible = false;
                    }
                }

                void clearForm()
                {
                    m_selectedId = 0;
                    txtFirst->Clear();
                    txtMiddle->Clear();
                    txtLast->Clear();
                    txtEmail->Clear();
                    txtPhone->Clear();
                    txtDob->Clear();
                    txtGender->Clear();
                    txtAddress->Clear();
                    txtNationality->Clear();
                    txtEmergName->Clear();
                    txtEmergPhone->Clear();
                    txtExtra1->Clear();
                    txtExtra2->Clear();
                    txtExtra3->Clear();
                    txtHireDate->Clear();
                    cmbStatus->SelectedIndex = 0;
                }

                void loadList()
                {
                    try
                    {
                        grid->Columns->Clear();
                        grid->Rows->Clear();
                        grid->Columns->Add("id", "ID");
                        grid->Columns->Add("number", "Number");
                        grid->Columns->Add("name", "Name");
                        grid->Columns->Add("email", "Email");
                        grid->Columns->Add("extra", currentRole() == Role::STUDENT ? "Status" : "Role Info");

                        std::string kw = toNative(txtSearch->Text->Trim());
                        Role r = currentRole();
                        if (r == Role::STUDENT)
                        {
                            StudentRepository repo(m_db);
                            for (const auto &s : repo.search(kw, m_page, m_total))
                            {
                                grid->Rows->Add(s.getId(), toManaged(s.getIdentifier()),
                                                toManaged(s.getFullName()), toManaged(s.getEmail()), toManaged(s.getStatus()));
                            }
                        }
                        else if (r == Role::FACULTY)
                        {
                            FacultyRepository repo(m_db);
                            for (const auto &f : repo.search(kw, m_page, m_total))
                            {
                                grid->Rows->Add(f.getId(), toManaged(f.getIdentifier()),
                                                toManaged(f.getFullName()), toManaged(f.getEmail()), toManaged(f.getAcademicRank()));
                            }
                        }
                        else
                        {
                            AdminStaffRepository repo(m_db);
                            for (const auto &a : repo.search(kw, m_page, m_total))
                            {
                                grid->Rows->Add(a.getId(), toManaged(a.getIdentifier()),
                                                toManaged(a.getFullName()), toManaged(a.getEmail()), toManaged(a.getJobTitle()));
                            }
                        }
                        int pages = (m_total + PAGE_SIZE - 1) / PAGE_SIZE;
                        if (pages < 1)
                            pages = 1;
                        lblPage->Text = String::Format("Page {0} of {1} ({2} total)", m_page, pages, m_total);
                        btnPrev->Enabled = (m_page > 1);
                        btnNext->Enabled = (m_page < pages);
                    }
                    catch (const UarmsException &e)
                    {
                        showError("Search Error", e.what());
                    }
                }

                void fillCommon(Person &p)
                {
                    p.setFirstName(toNative(txtFirst->Text->Trim()));
                    p.setMiddleName(toNative(txtMiddle->Text->Trim()));
                    p.setLastName(toNative(txtLast->Text->Trim()));
                    p.setEmail(toNative(txtEmail->Text->Trim()));
                    p.setPhone(toNative(txtPhone->Text->Trim()));
                    p.setDateOfBirth(toNative(txtDob->Text->Trim()));
                    p.setGender(toNative(txtGender->Text->Trim()));
                    p.setAddress(toNative(txtAddress->Text->Trim()));
                    p.setNationality(toNative(txtNationality->Text->Trim()));
                    p.setEmergencyContactName(toNative(txtEmergName->Text->Trim()));
                    p.setEmergencyContactPhone(toNative(txtEmergPhone->Text->Trim()));
                }

                void loadCommon(const Person &p)
                {
                    m_selectedId = p.getId();
                    txtFirst->Text = toManaged(p.getFirstName());
                    txtMiddle->Text = toManaged(p.getMiddleName());
                    txtLast->Text = toManaged(p.getLastName());
                    txtEmail->Text = toManaged(p.getEmail());
                    txtPhone->Text = toManaged(p.getPhone());
                    txtDob->Text = toManaged(p.getDateOfBirth());
                    txtGender->Text = toManaged(p.getGender());
                    txtAddress->Text = toManaged(p.getAddress());
                    txtNationality->Text = toManaged(p.getNationality());
                    txtEmergName->Text = toManaged(p.getEmergencyContactName());
                    txtEmergPhone->Text = toManaged(p.getEmergencyContactPhone());
                }

                void onTypeChanged(Object ^, EventArgs ^)
                {
                    m_page = 1;
                    clearForm();
                    updateExtraLabels();
                    loadList();
                }
                void onSearch(Object ^, EventArgs ^)
                {
                    m_page = 1;
                    loadList();
                }
                void onPrev(Object ^, EventArgs ^)
                {
                    if (m_page > 1)
                    {
                        --m_page;
                        loadList();
                    }
                }
                void onNext(Object ^, EventArgs ^)
                {
                    ++m_page;
                    loadList();
                }
                void onClear(Object ^, EventArgs ^)
                {
                    grid->ClearSelection();
                    clearForm();
                }

                void onSelectionChanged(Object ^, EventArgs ^)
                {
                    if (grid->SelectedRows->Count == 0)
                        return;
                    int id = Convert::ToInt32(grid->SelectedRows[0]->Cells[0]->Value);
                    try
                    {
                        Role r = currentRole();
                        if (r == Role::STUDENT)
                        {
                            auto s = StudentRepository(m_db).findById(id);
                            if (!s.has_value())
                                return;
                            loadCommon(*s);
                            txtExtra1->Text = s->getProgrammeId() > 0 ? s->getProgrammeId().ToString() : "";
                            txtExtra2->Text = toManaged(s->getAdmissionDate());
                            txtExtra3->Text = toManaged(s->getPreviousSchool());
                            cmbStatus->SelectedItem = toManaged(s->getStatus());
                        }
                        else if (r == Role::FACULTY)
                        {
                            auto f = FacultyRepository(m_db).findById(id);
                            if (!f.has_value())
                                return;
                            loadCommon(*f);
                            txtExtra1->Text = f->getDepartmentId() > 0 ? f->getDepartmentId().ToString() : "";
                            txtExtra2->Text = toManaged(f->getAcademicRank());
                            txtExtra3->Text = toManaged(f->getHighestQualification());
                            txtHireDate->Text = toManaged(f->getHireDate());
                        }
                        else
                        {
                            auto a = AdminStaffRepository(m_db).findById(id);
                            if (!a.has_value())
                                return;
                            loadCommon(*a);
                            txtExtra1->Text = toManaged(a->getJobTitle());
                            txtExtra2->Text = toManaged(a->getOffice());
                            txtExtra3->Text = toManaged(a->getHireDate());
                        }
                    }
                    catch (const UarmsException &e)
                    {
                        showError("Load Error", e.what());
                    }
                }

                void onSave(Object ^, EventArgs ^)
                {
                    try
                    {
                        AuditLogger audit(m_db);
                        AuthService auth(m_db, audit);
                        Role r = currentRole();
                        bool isNew = (m_selectedId == 0);
                        std::string tempPass = PasswordHasher::generateTemporaryPassword();
                        std::string createdUsername;
                        int savedId = m_selectedId;

                        TransactionManager tx(m_db);
                        ScopedTransaction guard(tx);

                        if (r == Role::STUDENT)
                        {
                            Student s;
                            s.setId(m_selectedId);
                            fillCommon(s);
                            std::string progText = toNative(txtExtra1->Text->Trim());
                            s.setProgrammeId(progText.empty() ? 0 : std::stoi(progText));
                            s.setAdmissionDate(toNative(txtExtra2->Text->Trim()));
                            s.setPreviousSchool(toNative(txtExtra3->Text->Trim()));
                            s.setStatus(toNative(cmbStatus->SelectedItem->ToString()));
                            StudentRepository repo(m_db);
                            if (isNew)
                            {
                                savedId = repo.create(s);
                                createdUsername = repo.findById(savedId)->getIdentifier();
                                auth.createAccount(Role::STUDENT, savedId, createdUsername, tempPass);
                            }
                            else
                            {
                                repo.update(s);
                            }
                        }
                        else if (r == Role::FACULTY)
                        {
                            Faculty f;
                            f.setId(m_selectedId);
                            fillCommon(f);
                            std::string deptText = toNative(txtExtra1->Text->Trim());
                            f.setDepartmentId(deptText.empty() ? 0 : std::stoi(deptText));
                            f.setAcademicRank(toNative(txtExtra2->Text->Trim()));
                            f.setHighestQualification(toNative(txtExtra3->Text->Trim()));
                            f.setHireDate(toNative(txtHireDate->Text->Trim()));
                            FacultyRepository repo(m_db);
                            if (isNew)
                            {
                                savedId = repo.create(f);
                                createdUsername = repo.findById(savedId)->getIdentifier();
                                auth.createAccount(Role::FACULTY, savedId, createdUsername, tempPass);
                            }
                            else
                            {
                                repo.update(f);
                            }
                        }
                        else
                        {
                            AdminStaff a;
                            a.setId(m_selectedId);
                            fillCommon(a);
                            a.setJobTitle(toNative(txtExtra1->Text->Trim()));
                            a.setOffice(toNative(txtExtra2->Text->Trim()));
                            a.setHireDate(toNative(txtExtra3->Text->Trim()));
                            AdminStaffRepository repo(m_db);
                            if (isNew)
                            {
                                savedId = repo.create(a);
                                createdUsername = repo.findById(savedId)->getIdentifier();
                                auth.createAccount(Role::ADMIN, savedId, createdUsername, tempPass);
                            }
                            else
                            {
                                repo.update(a);
                            }
                        }

                        guard.commit();

                        const char *entity = (r == Role::STUDENT) ? "student" : (r == Role::FACULTY ? "faculty" : "admin_staff");
                        audit.log(static_cast<int>(m_ctx.userId()), isNew ? "CREATE" : "UPDATE", entity, savedId);

                        if (isNew)
                        {
                            showInfo("Created", "Record created.\nUsername: " + createdUsername + "\nTemporary Password: " + tempPass);
                        }
                        else
                        {
                            showInfo("Updated", "Record updated.");
                        }
                        clearForm();
                        loadList();
                    }
                    catch (const std::exception &e)
                    {
                        showError("Save Error", e.what());
                    }
                }

                void onResetPassword(Object ^, EventArgs ^)
                {
                    if (m_selectedId == 0)
                    {
                        showError("Reset Password", "Select a person first.");
                        return;
                    }
                    try
                    {
                        AuditLogger audit(m_db);
                        AuthService auth(m_db, audit);
                        std::string tempPass = PasswordHasher::generateTemporaryPassword();
                        if (auth.resetPassword(currentRole(), m_selectedId, tempPass))
                        {
                            audit.log(static_cast<int>(m_ctx.userId()), "UPDATE", "user", m_selectedId, "admin password reset");
                            showInfo("Password Reset", "Temporary password: " + tempPass);
                        }
                        else
                        {
                            showError("Password Reset", "No active login found for this person.");
                        }
                    }
                    catch (const UarmsException &e)
                    {
                        showError("Password Reset Error", e.what());
                    }
                }

                void onDeactivate(Object ^, EventArgs ^)
                {
                    if (m_selectedId == 0)
                    {
                        showError("Deactivate", "Select a person first.");
                        return;
                    }
                    if (MessageBox::Show("Deactivate this person and disable their login?", "Confirm",
                                         MessageBoxButtons::YesNo, MessageBoxIcon::Warning) != Forms::DialogResult::Yes)
                    {
                        return;
                    }
                    try
                    {
                        Role r = currentRole();
                        bool ok = false;
                        if (r == Role::STUDENT)
                            ok = StudentRepository(m_db).deactivate(m_selectedId);
                        else if (r == Role::FACULTY)
                            ok = FacultyRepository(m_db).deactivate(m_selectedId);
                        else
                            ok = AdminStaffRepository(m_db).deactivate(m_selectedId);

                        if (ok)
                        {
                            const char *entity = (r == Role::STUDENT) ? "student" : (r == Role::FACULTY ? "faculty" : "admin_staff");
                            AuditLogger(m_db).log(static_cast<int>(m_ctx.userId()), "DELETE", entity, m_selectedId, "deactivated");
                            clearForm();
                            loadList();
                        }
                    }
                    catch (const UarmsException &e)
                    {
                        showError("Deactivate Error", e.what());
                    }
                }
            };

        } // namespace ui
    } // namespace people
} // namespace uarms
