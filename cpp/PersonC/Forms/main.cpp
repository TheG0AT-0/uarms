// main.cpp - entry point of the UARMS Person C demo application.
#include "MainForm.h"

using namespace System;
using namespace System::Windows::Forms;

[STAThread]
int main(array<String^>^ args) {
    Application::EnableVisualStyles();
    Application::SetCompatibleTextRenderingDefault(false);
    Application::Run(gcnew uarms_forms::MainForm());
    delete uarms_forms::db();          // closes the database connection
    uarms_forms::db() = nullptr;
    return 0;
}
