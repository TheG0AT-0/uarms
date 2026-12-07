#pragma once
// MyProfileForm.h - Self-service profile view/update and password change for Student & Faculty.
#include "../Common/IDatabase.h"
#include "../Common/UarmsException.h"
#include "../Common/cpp\Common\UserContext.h"
#include "AuditLogger.h"
#include "AuthService.h"
#include "FacultyRepository.h"
#include "StudentRepository.h"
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
            ref class MyProfileForm : public Form
            {
            public:
                MyProfileForm(IDatabase &db, const UserContext &ctx) : m_db(db), m_ctx(ctx)
                {
                    InitializeComponent();
                    loadProfile();
                }

            private:
                IDatabase &m_db;
                const UserContext &m_ctx;

                Label ^ lblSummary;
                TextBox ^ txtPhone;
                TextBox ^ txtAddress;
                TextBox ^ txtEmergencyName;
                TextBox ^ txtEmergencyPhone;
                TextBox ^ txtOldPass;
                TextBox ^ txtNewPass;

                void InitializeComponent()
                {
                    this->Text = "UARMS - My Profile";
                    this->ClientSize = Drawing::Size(460, 410);
                    this->FormBorderStyle = Forms::FormBorderStyle::FixedDialog;
                    this->MaximizeBox = false;
                    this->StartPosition = FormStartPosition::CenterParent;

                    lblSummary = gcnew Label();
                    lblSummary->Location = Point(20, 15);
                    lblSummary->Size = Drawing::Size(420, 55);
                    lblSummary->Font = gcnew Drawing::Font("Segoe UI", 9.5f, FontStyle::Bold);

                    int y = 80;
                    auto addRow = [&](String ^ label, TextBox ^ % box, bool password)
                    {
                        Label ^ l = gcnew Label();
                        l->Text = label;
                        l->Location = Point(20, y + 3);
                        l->AutoSize = true;
                        box = gcnew TextBox();
                        box->Location = Point(170, y);
                        box->Width = 260;
                        if (password)
                            box->UseSystemPasswordChar = true;
                        this->Controls->Add(l);
                        this->Controls->Add(box);
                        y += 32;
                    };

                    addRow("Phone:", txtPhone, false);
                    addRow("Address:", txtAddress, false);
                    addRow("Emergency Contact:", txtEmergencyName, false);
                    addRow("Emergency Phone:", txtEmergencyPhone, false);

                    Button ^ btnSaveContact = gcnew Button();
                    btnSaveContact->Text = "Update Contact Details";
                    btnSaveContact->Location = Point(170, y);
                    btnSaveContact->Size = Drawing::Size(160, 28);
                    btnSaveContact->Click += gcnew EventHandler(this, &MyProfileForm::onSaveContact);
                    this->Controls->Add(btnSaveContact);
                    y += 45;

                    addRow("Current Password:", txtOldPass, true);
                    addRow("New Password:", txtNewPass, true);

                    Button ^ btnChangePass = gcnew Button();
                    btnChangePass->Text = "Change Password";
                    btnChangePass->Location = Point(170, y);
                    btnChangePass->Size = Drawing::Size(160, 28);
                    btnChangePass->Click += gcnew EventHandler(this, &MyProfileForm::onChangePassword);

                    this->Controls->Add(lblSummary);
                    this->Controls->Add(btnChangePass);
                }

                void loadProfile()
                {
                    try
                    {
                        if (m_ctx.isStudent())
                        {
                            StudentRepository repo(m_db);
                            auto s = repo.findById(static_cast<int>(m_ctx.studentId()));
                            if (!s.has_value())
                                throw NotFoundException("Student profile not found.");
                            lblSummary->Text = toManaged(s->getFullName() + " (" + s->getIdentifier() + ")\nStatus: " +
                                                         s->getStatus() + "  |  Email: " + s->getEmail());
                            txtPhone->Text = toManaged(s->getPhone());
                            txtAddress->Text = toManaged(s->getAddress());
                            txtEmergencyName->Text = toManaged(s->getEmergencyContactName());
                            txtEmergencyPhone->Text = toManaged(s->getEmergencyContactPhone());
                        }
                        else if (m_ctx.isFaculty())
                        {
                            FacultyRepository repo(m_db);
                            auto f = repo.findById(static_cast<int>(m_ctx.facultyId()));
                            if (!f.has_value())
                                throw NotFoundException("Faculty profile not found.");
                            lblSummary->Text = toManaged(f->getFullName() + " (" + f->getIdentifier() + ")\nRank: " +
                                                         f->getAcademicRank() + "  |  Email: " + f->getEmail());
                            txtPhone->Text = toManaged(f->getPhone());
                            txtAddress->Text = toManaged(f->getAddress());
                            txtEmergencyName->Text = toManaged(f->getEmergencyContactName());
                            txtEmergencyPhone->Text = toManaged(f->getEmergencyContactPhone());
                        }
                        else
                        {
                            lblSummary->Text = "Administrator Account (use People Management to edit admin records).";
                            txtPhone->Enabled = false;
                            txtAddress->Enabled = false;
                            txtEmergencyName->Enabled = false;
                            txtEmergencyPhone->Enabled = false;
                        }
                    }
                    catch (const UarmsException &e)
                    {
                        showError("Profile Error", e.what());
                    }
                }

                void onSaveContact(Object ^, EventArgs ^)
                {
                    try
                    {
                        AuditLogger audit(m_db);
                        if (m_ctx.isStudent())
                        {
                            StudentRepository repo(m_db);
                            auto s = repo.findById(static_cast<int>(m_ctx.studentId()));
                            if (!s.has_value())
                                throw NotFoundException("Student record not found.");
                            s->setPhone(toNative(txtPhone->Text));
                            s->setAddress(toNative(txtAddress->Text));
                            s->setEmergencyContactName(toNative(txtEmergencyName->Text));
                            s->setEmergencyContactPhone(toNative(txtEmergencyPhone->Text));
                            repo.update(*s);
                            audit.log(static_cast<int>(m_ctx.userId()), "UPDATE", "student", s->getId(), "self-service contact update");
                            showInfo("Profile", "Contact details updated.");
                        }
                        else if (m_ctx.isFaculty())
                        {
                            FacultyRepository repo(m_db);
                            auto f = repo.findById(static_cast<int>(m_ctx.facultyId()));
                            if (!f.has_value())
                                throw NotFoundException("Faculty record not found.");
                            f->setPhone(toNative(txtPhone->Text));
                            f->setAddress(toNative(txtAddress->Text));
                            f->setEmergencyContactName(toNative(txtEmergencyName->Text));
                            f->setEmergencyContactPhone(toNative(txtEmergencyPhone->Text));
                            repo.update(*f);
                            audit.log(static_cast<int>(m_ctx.userId()), "UPDATE", "faculty", f->getId(), "self-service contact update");
                            showInfo("Profile", "Contact details updated.");
                        }
                    }
                    catch (const UarmsException &e)
                    {
                        showError("Update Error", e.what());
                    }
                }

                void onChangePassword(Object ^, EventArgs ^)
                {
                    try
                    {
                        AuditLogger audit(m_db);
                        AuthService auth(m_db, audit);
                        std::string msg;
                        if (auth.changePassword(static_cast<int>(m_ctx.userId()),
                                                toNative(txtOldPass->Text), toNative(txtNewPass->Text), msg))
                        {
                            txtOldPass->Clear();
                            txtNewPass->Clear();
                            showInfo("Password", "Password changed successfully.");
                        }
                        else
                        {
                            showError("Password", msg);
                        }
                    }
                    catch (const UarmsException &e)
                    {
                        showError("Password Error", e.what());
                    }
                }
            };

        } // namespace ui
    } // namespace people
} // namespace uarms
