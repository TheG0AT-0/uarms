// main.cpp - C++/CLI WinForms entry point for UARMS.
#include "../Common/MySqlDatabase.h"
#include "../Common/UarmsException.h"
#include "LoginForm.h"
#include "MainForm.h"
#include "WinFormsHelpers.h"

using namespace System;
using namespace System::Windows::Forms;

[STAThread]
int main(array<String^>^ /*args*/) {
    Application::EnableVisualStyles();
    Application::SetCompatibleTextRenderingDefault(false);

    try {
        MySqlDatabase db = MySqlDatabase::fromConfigFile("uarms_db.config");

        uarms::people::ui::LoginForm^ login = gcnew uarms::people::ui::LoginForm(db);
        if (login->ShowDialog() == DialogResult::OK) {
            UserContext ctx = login->authenticatedUser();
            Application::Run(gcnew uarms::people::ui::MainForm(db, ctx));
        }
    } catch (const UarmsException& e) {
        uarms::people::ui::showError("UARMS Startup Error", e.what());
        return 1;
    }
    return 0;
}
