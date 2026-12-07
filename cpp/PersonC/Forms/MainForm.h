// MainForm.h - Person C screens (Results & Fees), built in code so no designer files are needed.
// Layers: this form -> services (GradeService, TranscriptService, FeeService, GraduationService)
//         -> IDatabase -> MySqlDatabase. The form never contains SQL (except the sign-in list below).
#pragma once
#include <exception>
#include <string>
#include <vector>
#include "FormUtil.h"
#include "../cpp\Common\UserContext.h"
#include "../RowUtil.h"
#include "../GradeService.h"
#include "../TranscriptService.h"
#include "../FeeService.h"
#include "../GraduationService.h"
#include "../GraduatingListReport.h"
#include "../../Common/UarmsException.h"

namespace uarms_forms
{

    using namespace System;
    using namespace System::Drawing;
    using namespace System::Windows::Forms;
    using namespace System::Collections::Generic;

public
    ref class MainForm : public Form
    {
    public:
        MainForm() : user_(nullptr), sheetOffering_(0), sheetPage_(1), gradPage_(1)
        {
            users_ = gcnew List<array<String ^> ^>();
            buildUi();
            connectToDatabase();
        }
        ~MainForm()
        {
            delete user_;
            user_ = nullptr;
        }

    private:
        // ---------- state ----------
        UserContext *user_; // who is signed in (null until "Sign in")
        long sheetOffering_;
        long sheetPage_;
        long gradPage_;
        List<array<String ^> ^> ^ users_; // per combo item: user_id, role, student_id, faculty_id

        // ---------- sign-in bar ----------
        ComboBox ^ cboUser_;
        Button ^ btnSignIn_;
        Label ^ lblStatus_;
        TabControl ^ tabs_;

        // ---------- grades tab ----------
        TextBox ^ txtOffering_;
        DataGridView ^ gridSheet_;
        Label ^ lblSheetPage_;
        TextBox ^ txtScore_;
        TextBox ^ txtReason_;

        // ---------- transcript tab ----------
        TextBox ^ txtTrStudent_;
        RichTextBox ^ rtbTranscript_;

        // ---------- fees tab ----------
        TextBox ^ txtFeeStudent_;
        DataGridView ^ gridFees_;
        RichTextBox ^ rtbStatement_;
        TextBox ^ txtPayFee_;
        TextBox ^ txtPayAmount_;
        TextBox ^ txtPayRef_;

        // ---------- graduating list tab ----------
        DataGridView ^ gridGrad_;
        Label ^ lblGradPage_;

        // =====================================================================
        //  UI construction helpers
        // =====================================================================
        Label ^ mkLabel(String ^ text, int x, int y)
        {
            Label ^ l = gcnew Label();
            l->Text = text;
            l->Location = Point(x, y + 4);
            l->AutoSize = true;
            return l;
        }
        TextBox ^ mkText(int x, int y, int w)
        {
            TextBox ^ t = gcnew TextBox();
            t->Location = Point(x, y);
            t->Width = w;
            return t;
        }
        Button ^ mkButton(String ^ text, int x, int y, int w)
        {
            Button ^ b = gcnew Button();
            b->Text = text;
            b->Location = Point(x, y - 1);
            b->Width = w;
            b->Height = 26;
            return b;
        }
        DataGridView ^ mkGrid()
        {
            DataGridView ^ g = gcnew DataGridView();
            g->ReadOnly = true;
            g->AllowUserToAddRows = false;
            g->AllowUserToDeleteRows = false;
            g->RowHeadersVisible = false;
            g->MultiSelect = false;
            g->SelectionMode = DataGridViewSelectionMode::FullRowSelect;
            g->AutoSizeColumnsMode = DataGridViewAutoSizeColumnsMode::Fill;
            g->BackgroundColor = SystemColors::Window;
            return g;
        }
        RichTextBox ^ mkReportBox()
        {
            RichTextBox ^ r = gcnew RichTextBox();
            r->ReadOnly = true;
            r->Font = gcnew System::Drawing::Font("Consolas", 10); // fixed width so report columns line up
            r->WordWrap = false;
            r->BackColor = SystemColors::Window;
            return r;
        }
        Panel ^ mkPanel(DockStyle dock, int height)
        {
            Panel ^ p = gcnew Panel();
            p->Dock = dock;
            p->Height = height;
            return p;
        }

        void buildUi()
        {
            this->Text = "UARMS - Results & Fees (Person C)";
            this->Size = System::Drawing::Size(1000, 680);
            this->StartPosition = FormStartPosition::CenterScreen;

            tabs_ = gcnew TabControl();
            tabs_->Dock = DockStyle::Fill;
            tabs_->TabPages->Add(buildGradesTab());
            tabs_->TabPages->Add(buildTranscriptTab());
            tabs_->TabPages->Add(buildFeesTab());
            tabs_->TabPages->Add(buildGraduationTab());

            // Sign-in bar (stands in for Person A's login until it is merged)
            Panel ^ bar = mkPanel(DockStyle::Top, 38);
            bar->BackColor = Color::FromArgb(235, 238, 245);
            cboUser_ = gcnew ComboBox();
            cboUser_->DropDownStyle = ComboBoxStyle::DropDownList;
            cboUser_->Location = Point(80, 7);
            cboUser_->Width = 200;
            btnSignIn_ = mkButton("Sign in", 290, 8, 80);
            btnSignIn_->Click += gcnew EventHandler(this, &MainForm::onSignIn);
            lblStatus_ = mkLabel("Not connected", 390, 6);
            bar->Controls->Add(mkLabel("Sign in as:", 8, 6));
            bar->Controls->Add(cboUser_);
            bar->Controls->Add(btnSignIn_);
            bar->Controls->Add(lblStatus_);

            // Fill control first, then the Top bar (WinForms docking order)
            this->Controls->Add(tabs_);
            this->Controls->Add(bar);
        }

        // ---------- Grades ----------
        TabPage ^ buildGradesTab()
        {
            TabPage ^ page = gcnew TabPage("Grade entry");
            Panel ^ top = mkPanel(DockStyle::Top, 38);
            txtOffering_ = mkText(95, 7, 70);
            Button ^ btnLoad = mkButton("Load mark sheet", 175, 8, 120);
            Button ^ btnPrev = mkButton("< Prev", 310, 8, 60);
            Button ^ btnNext = mkButton("Next >", 375, 8, 60);
            lblSheetPage_ = mkLabel("", 445, 6);
            btnLoad->Click += gcnew EventHandler(this, &MainForm::onLoadSheet);
            btnPrev->Click += gcnew EventHandler(this, &MainForm::onSheetPrev);
            btnNext->Click += gcnew EventHandler(this, &MainForm::onSheetNext);
            top->Controls->Add(mkLabel("Offering ID:", 8, 6));
            top->Controls->Add(txtOffering_);
            top->Controls->Add(btnLoad);
            top->Controls->Add(btnPrev);
            top->Controls->Add(btnNext);
            top->Controls->Add(lblSheetPage_);

            gridSheet_ = mkGrid();
            gridSheet_->Dock = DockStyle::Fill;
            gridSheet_->Columns->Add("enr", "Enrollment ID");
            gridSheet_->Columns->Add("num", "Student No");
            gridSheet_->Columns->Add("name", "Name");
            gridSheet_->Columns->Add("score", "Score");
            gridSheet_->Columns->Add("letter", "Letter");

            Panel ^ bottom = mkPanel(DockStyle::Bottom, 44);
            txtScore_ = mkText(135, 10, 60);
            txtReason_ = mkText(260, 10, 200);
            Button ^ btnSave = mkButton("Save grade for selected row", 475, 11, 190);
            btnSave->Click += gcnew EventHandler(this, &MainForm::onSaveGrade);
            bottom->Controls->Add(mkLabel("Score (0-100):", 8, 9));
            bottom->Controls->Add(txtScore_);
            bottom->Controls->Add(mkLabel("Reason:", 205, 9));
            bottom->Controls->Add(txtReason_);
            bottom->Controls->Add(btnSave);

            page->Controls->Add(gridSheet_);
            page->Controls->Add(top);
            page->Controls->Add(bottom);
            return page;
        }

        // ---------- Transcript ----------
        TabPage ^ buildTranscriptTab()
        {
            TabPage ^ page = gcnew TabPage("Transcript");
            Panel ^ top = mkPanel(DockStyle::Top, 38);
            txtTrStudent_ = mkText(80, 7, 70);
            Button ^ btnShow = mkButton("Show transcript", 165, 8, 120);
            Button ^ btnSave = mkButton("Save to file...", 295, 8, 110);
            btnShow->Click += gcnew EventHandler(this, &MainForm::onShowTranscript);
            btnSave->Click += gcnew EventHandler(this, &MainForm::onSaveTranscript);
            top->Controls->Add(mkLabel("Student ID:", 8, 6));
            top->Controls->Add(txtTrStudent_);
            top->Controls->Add(btnShow);
            top->Controls->Add(btnSave);

            rtbTranscript_ = mkReportBox();
            rtbTranscript_->Dock = DockStyle::Fill;
            page->Controls->Add(rtbTranscript_);
            page->Controls->Add(top);
            return page;
        }

        // ---------- Fees ----------
        TabPage ^ buildFeesTab()
        {
            TabPage ^ page = gcnew TabPage("Fees");
            Panel ^ top = mkPanel(DockStyle::Top, 38);
            txtFeeStudent_ = mkText(80, 7, 70);
            Button ^ btnShow = mkButton("Show balances & statement", 165, 8, 190);
            Button ^ btnSave = mkButton("Save statement...", 365, 8, 120);
            btnShow->Click += gcnew EventHandler(this, &MainForm::onShowFees);
            btnSave->Click += gcnew EventHandler(this, &MainForm::onSaveStatement);
            top->Controls->Add(mkLabel("Student ID:", 8, 6));
            top->Controls->Add(txtFeeStudent_);
            top->Controls->Add(btnShow);
            top->Controls->Add(btnSave);

            gridFees_ = mkGrid();
            gridFees_->Dock = DockStyle::Top;
            gridFees_->Height = 130;
            gridFees_->Columns->Add("fee", "Fee ID");
            gridFees_->Columns->Add("year", "Academic year");
            gridFees_->Columns->Add("due", "Amount due");
            gridFees_->Columns->Add("paid", "Amount paid");
            gridFees_->Columns->Add("bal", "Balance");

            Panel ^ pay = mkPanel(DockStyle::Bottom, 44);
            txtPayFee_ = mkText(60, 10, 50);
            txtPayAmount_ = mkText(190, 10, 80);
            txtPayRef_ = mkText(335, 10, 130);
            Button ^ btnPay = mkButton("Record payment", 480, 11, 130);
            btnPay->Click += gcnew EventHandler(this, &MainForm::onRecordPayment);
            pay->Controls->Add(mkLabel("Fee ID:", 8, 9));
            pay->Controls->Add(txtPayFee_);
            pay->Controls->Add(mkLabel("Amount (GHS):", 118, 9));
            pay->Controls->Add(txtPayAmount_);
            pay->Controls->Add(mkLabel("Reference:", 278, 9));
            pay->Controls->Add(txtPayRef_);
            pay->Controls->Add(btnPay);

            rtbStatement_ = mkReportBox();
            rtbStatement_->Dock = DockStyle::Fill;
            page->Controls->Add(rtbStatement_);
            page->Controls->Add(gridFees_);
            page->Controls->Add(top);
            page->Controls->Add(pay);
            return page;
        }

        // ---------- Graduating list ----------
        TabPage ^ buildGraduationTab()
        {
            TabPage ^ page = gcnew TabPage("Graduating list");
            Panel ^ top = mkPanel(DockStyle::Top, 38);
            Button ^ btnLoad = mkButton("Load list", 8, 8, 90);
            Button ^ btnPrev = mkButton("< Prev", 108, 8, 60);
            Button ^ btnNext = mkButton("Next >", 173, 8, 60);
            Button ^ btnSave = mkButton("Save full report...", 243, 8, 140);
            lblGradPage_ = mkLabel("", 395, 6);
            btnLoad->Click += gcnew EventHandler(this, &MainForm::onLoadGraduates);
            btnPrev->Click += gcnew EventHandler(this, &MainForm::onGradPrev);
            btnNext->Click += gcnew EventHandler(this, &MainForm::onGradNext);
            btnSave->Click += gcnew EventHandler(this, &MainForm::onSaveGraduates);
            top->Controls->Add(btnLoad);
            top->Controls->Add(btnPrev);
            top->Controls->Add(btnNext);
            top->Controls->Add(btnSave);
            top->Controls->Add(lblGradPage_);

            gridGrad_ = mkGrid();
            gridGrad_->Dock = DockStyle::Fill;
            gridGrad_->Columns->Add("num", "Student No");
            gridGrad_->Columns->Add("name", "Name");
            gridGrad_->Columns->Add("prog", "Programme");
            gridGrad_->Columns->Add("cr", "Credits earned");
            gridGrad_->Columns->Add("gpa", "CGPA");
            gridGrad_->Columns->Add("cls", "Class");
            page->Controls->Add(gridGrad_);
            page->Controls->Add(top);
            return page;
        }

        // =====================================================================
        //  Shared behaviour
        // =====================================================================
        void showError(const std::exception &ex)
        {
            MessageBox::Show(ms(ex.what()), "UARMS", MessageBoxButtons::OK, MessageBoxIcon::Warning);
        }
        void showManagedError(Exception ^ e)
        {
            MessageBox::Show(e->Message, "UARMS", MessageBoxButtons::OK, MessageBoxIcon::Warning);
        }
        /** True when connected and signed in; otherwise tells the user what is missing. */
        bool ready()
        {
            if (db() == nullptr)
            {
                MessageBox::Show("Not connected to the database. Check uarms_db.config next to the .exe, then restart.",
                                 "UARMS", MessageBoxButtons::OK, MessageBoxIcon::Warning);
                return false;
            }
            if (user_ == nullptr)
            {
                MessageBox::Show("Choose a user at the top and press Sign in first.", "UARMS",
                                 MessageBoxButtons::OK, MessageBoxIcon::Information);
                return false;
            }
            return true;
        }
        bool readId(TextBox ^ box, String ^ what, long &id)
        {
            if (!parseId(box->Text, id))
            {
                MessageBox::Show("Enter a whole number for " + what + ".", "UARMS",
                                 MessageBoxButtons::OK, MessageBoxIcon::Information);
                return false;
            }
            return true;
        }
        String ^ configPath()
        {
            String ^ beside = System::IO::Path::Combine(Application::StartupPath, "uarms_db.config");
            if (System::IO::File::Exists(beside))
                return beside;
            return System::IO::Path::Combine(System::IO::Directory::GetCurrentDirectory(), "uarms_db.config");
        }

        void connectToDatabase()
        {
            try
            {
                if (db() == nullptr)
                    db() = new MySqlDatabase(MySqlDatabase::fromConfigFile(toStd(configPath())));
                loadUsers();
                lblStatus_->Text = "Connected to uarms_db";
                lblStatus_->ForeColor = Color::DarkGreen;
            }
            catch (const std::exception &ex)
            {
                lblStatus_->Text = "NOT connected";
                lblStatus_->ForeColor = Color::Firebrick;
                showError(ex);
            }
            catch (Exception ^ e)
            {
                lblStatus_->Text = "NOT connected";
                showManagedError(e);
            }
        }

        void loadUsers()
        {
            // The only SQL in the forms: a lookup that stands in for Person A's login screen.
            std::vector<Row> rows = db()->query(
                "SELECT user_id, username, role, student_id, faculty_id FROM users WHERE is_active = 1 ORDER BY user_id");
            users_->Clear();
            cboUser_->Items->Clear();
            for (const Row &r : rows)
            {
                array<String ^> ^ u = gcnew array<String ^>{
                    ms(rowutil::str(r, "user_id")), ms(rowutil::str(r, "role")),
                    ms(rowutil::str(r, "student_id")), ms(rowutil::str(r, "faculty_id"))};
                users_->Add(u);
                cboUser_->Items->Add(ms(rowutil::str(r, "username") + " (" + rowutil::str(r, "role") + ")"));
            }
            if (cboUser_->Items->Count > 0)
                cboUser_->SelectedIndex = 0;
        }

        void onSignIn(Object ^ sender, EventArgs ^ e)
        {
            try
            {
                int i = cboUser_->SelectedIndex;
                if (i < 0)
                    return;
                array<String ^> ^ u = users_[i];
                long userId = 0, studentId = 0, facultyId = 0;
                parseId(u[0], userId);
                parseId(u[2], studentId); // stays 0 when the column is NULL
                parseId(u[3], facultyId);
                Role role = UserContext::parseRole(toStd(u[1]));
                delete user_;
                user_ = new UserContext(userId, role, studentId, facultyId);
                lblStatus_->Text = "Signed in: " + cboUser_->Text;
                if (user_->isStudent())
                { // a student only ever needs their own id
                    txtTrStudent_->Text = studentId.ToString();
                    txtFeeStudent_->Text = studentId.ToString();
                }
            }
            catch (const std::exception &ex)
            {
                showError(ex);
            }
        }

        // =====================================================================
        //  Grades
        // =====================================================================
        void onLoadSheet(Object ^ sender, EventArgs ^ e)
        {
            long id;
            if (!readId(txtOffering_, "the offering ID", id))
                return;
            sheetOffering_ = id;
            sheetPage_ = 1;
            refreshSheet();
        }
        void onSheetPrev(Object ^ sender, EventArgs ^ e)
        {
            if (sheetPage_ > 1)
            {
                --sheetPage_;
                refreshSheet();
            }
        }
        void onSheetNext(Object ^ sender, EventArgs ^ e)
        {
            if (sheetOffering_ != 0)
            {
                ++sheetPage_;
                refreshSheet();
            }
        }

        void refreshSheet()
        {
            if (!ready() || sheetOffering_ == 0)
                return;
            try
            {
                GradeService svc(*db());
                std::vector<Grade> rows = svc.markSheet(*user_, sheetOffering_, static_cast<std::size_t>(sheetPage_));
                long total = svc.markSheetCount(*user_, sheetOffering_);
                long pages = (total + 19) / 20;
                if (pages < 1)
                    pages = 1;
                if (rows.empty() && sheetPage_ > 1)
                {
                    --sheetPage_;
                    return;
                } // ran past the last page
                gridSheet_->Rows->Clear();
                for (const Grade &g : rows)
                {
                    gridSheet_->Rows->Add(gcnew array<Object ^>{
                        ms(std::to_string(g.enrollmentId())), ms(g.studentNumber()), ms(g.studentName()),
                        g.isGraded() ? fmt2(g.score()) : String::Empty, ms(g.letter())});
                }
                lblSheetPage_->Text = "Page " + sheetPage_.ToString() + " of " + pages.ToString() +
                                      "  (" + total.ToString() + " students)";
            }
            catch (const std::exception &ex)
            {
                showError(ex);
            }
        }

        void onSaveGrade(Object ^ sender, EventArgs ^ e)
        {
            if (!ready())
                return;
            if (gridSheet_->CurrentRow == nullptr)
            {
                MessageBox::Show("Select a student row in the mark sheet first.", "UARMS");
                return;
            }
            double score;
            if (!parseNumber(txtScore_->Text, score))
            {
                MessageBox::Show("Enter the score as a number, e.g. 85 or 72.5.", "UARMS");
                return;
            }
            try
            {
                long enrollmentId = 0;
                parseId(gridSheet_->CurrentRow->Cells[0]->Value->ToString(), enrollmentId);
                String ^ reason = txtReason_->Text->Trim();
                if (reason->Length == 0)
                    reason = "Entered from grade form";
                GradeService svc(*db());
                svc.assignGrade(*user_, enrollmentId, score, toStd(reason));
                txtScore_->Clear();
                refreshSheet();
                lblStatus_->Text = "Grade saved";
            }
            catch (const std::exception &ex)
            {
                showError(ex);
            }
        }

        // =====================================================================
        //  Transcript  (a Report* is used polymorphically for display and saving)
        // =====================================================================
        void onShowTranscript(Object ^ sender, EventArgs ^ e)
        {
            if (!ready())
                return;
            long id;
            if (!readId(txtTrStudent_, "the student ID", id))
                return;
            try
            {
                TranscriptService svc(*db());
                TranscriptReport report = svc.report(*user_, id);
                const Report &base = report;
                rtbTranscript_->Text = ms(base.render());
            }
            catch (const std::exception &ex)
            {
                showError(ex);
            }
        }
        void onSaveTranscript(Object ^ sender, EventArgs ^ e)
        {
            if (!ready())
                return;
            long id;
            if (!readId(txtTrStudent_, "the student ID", id))
                return;
            try
            {
                TranscriptService svc(*db());
                TranscriptReport report = svc.report(*user_, id);
                saveReport(report, "transcript_" + id.ToString() + ".txt");
            }
            catch (const std::exception &ex)
            {
                showError(ex);
            }
        }

        /** Asks where to save, then lets the report write itself (Report::saveToFile). */
        void saveReport(const Report &report, String ^ suggestedName)
        {
            SaveFileDialog ^ dlg = gcnew SaveFileDialog();
            dlg->Filter = "Text file (*.txt)|*.txt";
            dlg->FileName = suggestedName;
            if (dlg->ShowDialog() == System::Windows::Forms::DialogResult::OK)
            {
                report.saveToFile(toStd(dlg->FileName));
                MessageBox::Show("Saved to " + dlg->FileName, "UARMS");
            }
        }

        // =====================================================================
        //  Fees
        // =====================================================================
        void onShowFees(Object ^ sender, EventArgs ^ e)
        {
            if (!ready())
                return;
            long id;
            if (!readId(txtFeeStudent_, "the student ID", id))
                return;
            showFees(id);
        }
        void showFees(long studentId)
        {
            try
            {
                FeeService svc(*db());
                std::vector<FeeBalance> list = svc.balances(*user_, studentId);
                gridFees_->Rows->Clear();
                for (const FeeBalance &b : list)
                {
                    gridFees_->Rows->Add(gcnew array<Object ^>{
                        ms(std::to_string(b.feeId)), ms(b.academicYear),
                        fmt2(b.amountDue), fmt2(b.amountPaid), fmt2(b.balance)});
                }
                FeeStatementReport report = svc.statement(*user_, studentId);
                const Report &base = report;
                rtbStatement_->Text = ms(base.render());
            }
            catch (const std::exception &ex)
            {
                showError(ex);
            }
        }
        void onSaveStatement(Object ^ sender, EventArgs ^ e)
        {
            if (!ready())
                return;
            long id;
            if (!readId(txtFeeStudent_, "the student ID", id))
                return;
            try
            {
                FeeService svc(*db());
                FeeStatementReport report = svc.statement(*user_, id);
                saveReport(report, "fee_statement_" + id.ToString() + ".txt");
            }
            catch (const std::exception &ex)
            {
                showError(ex);
            }
        }
        void onRecordPayment(Object ^ sender, EventArgs ^ e)
        {
            if (!ready())
                return;
            long studentId, feeId;
            if (!readId(txtFeeStudent_, "the student ID", studentId))
                return;
            if (!readId(txtPayFee_, "the fee ID", feeId))
                return;
            double amount;
            if (!parseNumber(txtPayAmount_->Text, amount))
            {
                MessageBox::Show("Enter the amount as a number, e.g. 400 or 250.50.", "UARMS");
                return;
            }
            try
            {
                FeePayment payment(studentId, feeId, amount, toStd(txtPayRef_->Text->Trim()));
                FeeService svc(*db());
                long paymentId = svc.recordPayment(*user_, payment);
                MessageBox::Show("Payment recorded (payment ID " + paymentId.ToString() + ").", "UARMS");
                txtPayAmount_->Clear();
                txtPayRef_->Clear();
                showFees(studentId);
            }
            catch (const std::exception &ex)
            {
                showError(ex);
            }
        }

        // =====================================================================
        //  Graduating list
        // =====================================================================
        void onLoadGraduates(Object ^ sender, EventArgs ^ e)
        {
            gradPage_ = 1;
            refreshGraduates();
        }
        void onGradPrev(Object ^ sender, EventArgs ^ e)
        {
            if (gradPage_ > 1)
            {
                --gradPage_;
                refreshGraduates();
            }
        }
        void onGradNext(Object ^ sender, EventArgs ^ e)
        {
            ++gradPage_;
            refreshGraduates();
        }

        void refreshGraduates()
        {
            if (!ready())
                return;
            try
            {
                GraduationService svc(*db());
                std::vector<GraduateRecord> rows = svc.graduates(*user_, static_cast<std::size_t>(gradPage_));
                long total = svc.graduateCount(*user_);
                long pages = (total + 19) / 20;
                if (pages < 1)
                    pages = 1;
                if (rows.empty() && gradPage_ > 1)
                {
                    --gradPage_;
                    return;
                }
                gridGrad_->Rows->Clear();
                for (const GraduateRecord &g : rows)
                {
                    gridGrad_->Rows->Add(gcnew array<Object ^>{
                        ms(g.studentNumber()), ms(g.name()), ms(g.programme()),
                        fmt2(g.creditsEarned()), fmt2(g.cgpa()), ms(g.graduatingClass())});
                }
                lblGradPage_->Text = "Page " + gradPage_.ToString() + " of " + pages.ToString() +
                                     "  (" + total.ToString() + " qualified students)";
            }
            catch (const std::exception &ex)
            {
                showError(ex);
            }
        }
        void onSaveGraduates(Object ^ sender, EventArgs ^ e)
        {
            if (!ready())
                return;
            try
            {
                GraduationService svc(*db());
                GraduatingListReport report(svc.allGraduates(*user_));
                saveReport(report, "graduating_list.txt");
            }
            catch (const std::exception &ex)
            {
                showError(ex);
            }
        }
    };

} // namespace uarms_forms
