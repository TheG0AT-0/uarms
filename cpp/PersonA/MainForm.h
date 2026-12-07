#pragma once
// MainForm.h - Role-routed main menu window. Only exposes screens allowed for UserContext::role().
#include "../Common/IDatabase.h"
#include "../Common/cpp\Common\UserContext.h"
#include "AuditLogForm.h"
#include "MyProfileForm.h"
#include "PeopleAdminForm.h"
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
            ref class MainForm : public Form
            {
            public:
                MainForm(IDatabase &db, const UserContext &ctx) : m_db(db), m_ctx(ctx)
                {
                    InitializeComponent();
                }

            private:
                IDatabase &m_db;
                const UserContext &m_ctx;

                void InitializeComponent()
                {
                    this->Text = "UARMS - Main Menu (" + toManaged(m_ctx.roleName()) + ")";
                    this->ClientSize = Drawing::Size(440, 380);
                    this->FormBorderStyle = Forms::FormBorderStyle::FixedDialog;
                    this->MaximizeBox = false;
                    this->StartPosition = FormStartPosition::CenterScreen;

                    Label ^ lblHeader = gcnew Label();
                    lblHeader->Text = "Logged in as " + toManaged(m_ctx.roleName()) +
                                      " (User ID: " + m_ctx.userId().ToString() + ")";
                    lblHeader->Font = gcnew Drawing::Font("Segoe UI", 10.5f, FontStyle::Bold);
                    lblHeader->Location = Point(25, 20);
                    lblHeader->AutoSize = true;
                    this->Controls->Add(lblHeader);

                    int y = 65;
                    auto addButton = [&](String ^ text, EventHandler ^ handler)
                    {
                        Button ^ btn = gcnew Button();
                        btn->Text = text;
                        btn->Location = Point(25, y);
                        btn->Size = Drawing::Size(390, 34);
                        btn->Click += handler;
                        this->Controls->Add(btn);
                        y += 42;
                        return btn;
                    };

                    if (m_ctx.isAdmin())
                    {
                        addButton("People Management (Students, Faculty, Admin Staff)",
                                  gcnew EventHandler(this, &MainForm::onPeopleAdmin));
                        addButton("View Audit Log", gcnew EventHandler(this, &MainForm::onAuditLog));
                        addButton("Academics & Registration (Person B - plug-in)",
                                  gcnew EventHandler(this, &MainForm::onNotWired));
                        addButton("Reports, Transcripts & Fees (Person C - plug-in)",
                                  gcnew EventHandler(this, &MainForm::onNotWired));
                    }
                    else if (m_ctx.isFaculty())
                    {
                        addButton("My Profile & Change Password", gcnew EventHandler(this, &MainForm::onMyProfile));
                        addButton("My Class Lists (Person B - plug-in)", gcnew EventHandler(this, &MainForm::onNotWired));
                        addButton("Enter / Edit Grades (Person C - plug-in)", gcnew EventHandler(this, &MainForm::onNotWired));
                    }
                    else
                    {
                        addButton("My Profile & Change Password", gcnew EventHandler(this, &MainForm::onMyProfile));
                        addButton("Course Registration (Person B - plug-in)", gcnew EventHandler(this, &MainForm::onNotWired));
                        addButton("My Grades, Fees & Transcript (Person C - plug-in)",
                                  gcnew EventHandler(this, &MainForm::onNotWired));
                    }

                    addButton("Logout / Exit", gcnew EventHandler(this, &MainForm::onExit));
                }

                void onPeopleAdmin(Object ^, EventArgs ^)
                {
                    PeopleAdminForm ^ dlg = gcnew PeopleAdminForm(m_db, m_ctx);
                    dlg->ShowDialog(this);
                }

                void onAuditLog(Object ^, EventArgs ^)
                {
                    AuditLogForm ^ dlg = gcnew AuditLogForm(m_db, m_ctx);
                    dlg->ShowDialog(this);
                }

                void onMyProfile(Object ^, EventArgs ^)
                {
                    MyProfileForm ^ dlg = gcnew MyProfileForm(m_db, m_ctx);
                    dlg->ShowDialog(this);
                }

                void onNotWired(Object ^, EventArgs ^)
                {
                    showInfo("Module Integration", "Attach Person B's or Person C's WinForms form here, passing IDatabase& and UserContext.");
                }

                void onExit(Object ^, EventArgs ^)
                {
                    this->Close();
                }
            };

        } // namespace ui
    } // namespace people
} // namespace uarms
