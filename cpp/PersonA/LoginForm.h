#pragma once
// LoginForm.h - WinForms login screen that authenticates via AuthService and produces a UserContext.
#include <optional>
#include "../Common/IDatabase.h"
#include "../Common/UarmsException.h"
#include "../Common/cpp\Common\UserContext.h"
#include "AuditLogger.h"
#include "AuthService.h"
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
            ref class LoginForm : public Form
            {
            public:
                LoginForm(IDatabase &db) : m_db(db), m_context(nullptr)
                {
                    InitializeComponent();
                }

                ~LoginForm()
                {
                    if (m_context)
                    {
                        delete m_context;
                        m_context = nullptr;
                    }
                }

                /** Valid after DialogResult::OK; caller must copy before closing LoginForm. */
                const UserContext &authenticatedUser() const
                {
                    return *m_context;
                }

            private:
                IDatabase &m_db;
                UserContext *m_context;

                TextBox ^ txtUsername;
                TextBox ^ txtPassword;
                Label ^ lblStatus;
                Button ^ btnLogin;
                Button ^ btnCancel;

                void InitializeComponent()
                {
                    this->Text = "UARMS - Login";
                    this->ClientSize = Drawing::Size(380, 230);
                    this->FormBorderStyle = Forms::FormBorderStyle::FixedDialog;
                    this->MaximizeBox = false;
                    this->MinimizeBox = false;
                    this->StartPosition = FormStartPosition::CenterScreen;

                    Label ^ lblTitle = gcnew Label();
                    lblTitle->Text = "University Academic Record Management System";
                    lblTitle->Font = gcnew Drawing::Font("Segoe UI", 10, FontStyle::Bold);
                    lblTitle->Location = Point(20, 15);
                    lblTitle->AutoSize = true;

                    Label ^ lblUser = gcnew Label();
                    lblUser->Text = "Username:";
                    lblUser->Location = Point(20, 58);
                    lblUser->AutoSize = true;

                    txtUsername = gcnew TextBox();
                    txtUsername->Location = Point(120, 55);
                    txtUsername->Width = 230;

                    Label ^ lblPass = gcnew Label();
                    lblPass->Text = "Password:";
                    lblPass->Location = Point(20, 95);
                    lblPass->AutoSize = true;

                    txtPassword = gcnew TextBox();
                    txtPassword->Location = Point(120, 92);
                    txtPassword->Width = 230;
                    txtPassword->UseSystemPasswordChar = true;

                    lblStatus = gcnew Label();
                    lblStatus->ForeColor = Color::Firebrick;
                    lblStatus->Location = Point(20, 128);
                    lblStatus->Size = Drawing::Size(330, 36);

                    btnLogin = gcnew Button();
                    btnLogin->Text = "Login";
                    btnLogin->Location = Point(175, 175);
                    btnLogin->Size = Drawing::Size(85, 30);
                    btnLogin->Click += gcnew EventHandler(this, &LoginForm::onLoginClick);

                    btnCancel = gcnew Button();
                    btnCancel->Text = "Exit";
                    btnCancel->Location = Point(265, 175);
                    btnCancel->Size = Drawing::Size(85, 30);
                    btnCancel->DialogResult = Forms::DialogResult::Cancel;

                    this->AcceptButton = btnLogin;
                    this->CancelButton = btnCancel;
                    this->Controls->AddRange(gcnew array<Control ^>{
                        lblTitle, lblUser, txtUsername, lblPass, txtPassword, lblStatus, btnLogin, btnCancel});
                }

                void onLoginClick(Object ^, EventArgs ^)
                {
                    lblStatus->Text = "";
                    std::string username = toNative(txtUsername->Text->Trim());
                    std::string password = toNative(txtPassword->Text);

                    if (username.empty() || password.empty())
                    {
                        lblStatus->Text = "Please enter both username and password.";
                        return;
                    }

                    try
                    {
                        AuditLogger audit(m_db);
                        AuthService auth(m_db, audit);
                        std::string message;
                        auto ctx = auth.loginContext(username, password, message);
                        if (!ctx.has_value())
                        {
                            lblStatus->Text = toManaged(message);
                            txtPassword->Clear();
                            txtPassword->Focus();
                            return;
                        }
                        if (m_context)
                            delete m_context;
                        m_context = new UserContext(*ctx);
                        this->DialogResult = Forms::DialogResult::OK;
                        this->Close();
                    }
                    catch (const UarmsException &e)
                    {
                        lblStatus->Text = toManaged(e.what());
                    }
                }
            };

        } // namespace ui
    } // namespace people
} // namespace uarms
