#pragma once
// AuditLogForm.h - Admin-only paginated audit log viewer.
#include <vector>
#include "../Common/IDatabase.h"
#include "../Common/UarmsException.h"
#include "../Common/cpp\Common\UserContext.h"
#include "AuditLogger.h"
#include "Config.h"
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
            ref class AuditLogForm : public Form
            {
            public:
                AuditLogForm(IDatabase &db, const UserContext &ctx) : m_db(db), m_ctx(ctx), m_page(1), m_total(0)
                {
                    m_ctx.requireAdmin("view the audit log");
                    InitializeComponent();
                    loadPage();
                }

            private:
                IDatabase &m_db;
                const UserContext &m_ctx;
                int m_page;
                int m_total;

                ListBox ^ lstLogs;
                Label ^ lblPage;
                Button ^ btnPrev;
                Button ^ btnNext;

                void InitializeComponent()
                {
                    this->Text = "UARMS - Audit Log";
                    this->ClientSize = Drawing::Size(760, 440);
                    this->StartPosition = FormStartPosition::CenterParent;

                    lstLogs = gcnew ListBox();
                    lstLogs->Font = gcnew Drawing::Font("Consolas", 9.0f);
                    lstLogs->Location = Point(15, 15);
                    lstLogs->Size = Drawing::Size(730, 365);

                    btnPrev = gcnew Button();
                    btnPrev->Text = "< Previous";
                    btnPrev->Location = Point(15, 392);
                    btnPrev->Click += gcnew EventHandler(this, &AuditLogForm::onPrev);

                    lblPage = gcnew Label();
                    lblPage->Location = Point(105, 397);
                    lblPage->Size = Drawing::Size(200, 20);

                    btnNext = gcnew Button();
                    btnNext->Text = "Next >";
                    btnNext->Location = Point(315, 392);
                    btnNext->Click += gcnew EventHandler(this, &AuditLogForm::onNext);

                    this->Controls->AddRange(gcnew array<Control ^>{lstLogs, btnPrev, lblPage, btnNext});
                }

                void loadPage()
                {
                    try
                    {
                        AuditLogger audit(m_db);
                        auto lines = audit.readPage(m_page, m_total);
                        lstLogs->Items->Clear();
                        for (const auto &line : lines)
                        {
                            lstLogs->Items->Add(toManaged(line));
                        }
                        int pages = (m_total + PAGE_SIZE - 1) / PAGE_SIZE;
                        if (pages < 1)
                            pages = 1;
                        lblPage->Text = String::Format("Page {0} of {1} ({2} events)", m_page, pages, m_total);
                        btnPrev->Enabled = (m_page > 1);
                        btnNext->Enabled = (m_page < pages);
                    }
                    catch (const UarmsException &e)
                    {
                        showError("Audit Log Error", e.what());
                    }
                }

                void onPrev(Object ^, EventArgs ^)
                {
                    if (m_page > 1)
                    {
                        --m_page;
                        loadPage();
                    }
                }
                void onNext(Object ^, EventArgs ^)
                {
                    ++m_page;
                    loadPage();
                }
            };

        } // namespace ui
    } // namespace people
} // namespace uarms
