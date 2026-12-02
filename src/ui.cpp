#ifndef EHC_UI_CPP
#define EHC_UI_CPP

#include <QAbstractItemView>
#include <QApplication>
#include <QComboBox>
#include <QDate>
#include <QDateEdit>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QFrame>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QStackedWidget>
#include <QStatusBar>
#include <QTabWidget>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>
#include <QWidget>

#include <string>
#include <vector>

#include "services.cpp"

using namespace std;

namespace ehc {

struct Services {
    AuthenticationService& auth;
    PatientService& patients;
    DoctorService& doctors;
    AppointmentService& appointments;
    RecordService& records;
    PrescriptionService& prescriptions;
    BillingService& billing;
    ReportService& reports;
    DataService& data;

    Services(AuthenticationService& a, PatientService& p, DoctorService& d,
             AppointmentService& ap, RecordService& r, PrescriptionService& rx,
             BillingService& b, ReportService& rep, DataService& dat)
        : auth(a), patients(p), doctors(d), appointments(ap), records(r), prescriptions(rx),
          billing(b), reports(rep), data(dat) {}
};

namespace gui_detail {

inline QString qs(const string& s) { return QString::fromStdString(s); }
inline string stds(const QString& s) { return s.trimmed().toStdString(); }

inline QSpinBox* makeIntSpin(int minVal, int maxVal, int initial = 1) {
    QSpinBox* sb = new QSpinBox();
    sb->setRange(minVal, maxVal);
    sb->setValue(initial);
    return sb;
}

inline QDoubleSpinBox* makeMoneySpin(double maxVal = 1e9) {
    QDoubleSpinBox* sb = new QDoubleSpinBox();
    sb->setRange(0.0, maxVal);
    sb->setDecimals(2);
    sb->setSingleStep(50.0);
    return sb;
}

inline QDateEdit* makeDateEdit() {
    QDateEdit* de = new QDateEdit(QDate::currentDate());
    de->setDisplayFormat("dd/MM/yyyy");
    de->setCalendarPopup(true);
    return de;
}

inline Date toDomainDate(const QDateEdit* de) {
    QDate qd = de->date();
    return Date(qd.day(), qd.month(), qd.year());
}

inline QTableWidget* makeTable(const QStringList& headers) {
    QTableWidget* table = new QTableWidget(0, headers.size());
    table->setHorizontalHeaderLabels(headers);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setAlternatingRowColors(true);
    table->verticalHeader()->setVisible(false);
    table->horizontalHeader()->setStretchLastSection(true);
    return table;
}

inline void setRow(QTableWidget* table, int row, const QStringList& cells) {
    for (int c = 0; c < cells.size(); ++c) {
        QTableWidgetItem* item = new QTableWidgetItem(cells[c]);
        table->setItem(row, c, item);
    }
}

inline void finalizeTable(QTableWidget* table) {
    table->resizeColumnsToContents();
    for (int c = 0; c < table->columnCount() - 1; ++c) {
        if (table->columnWidth(c) < 85) table->setColumnWidth(c, 85);
    }
}

inline void showError(QWidget* parent, const QString& title, const string& message) {
    QMessageBox::warning(parent, title, qs(message));
}

inline void showWarningsStatus(QMainWindow* win, const vector<string>& warnings,
                               const QString& okText) {
    if (warnings.empty()) {
        win->statusBar()->showMessage(okText, 4000);
        return;
    }
    win->statusBar()->showMessage(
        QString("Loaded with %1 warning(s): %2")
            .arg(static_cast<int>(warnings.size()))
            .arg(qs(warnings[0])));
}

inline QString roleLabel(Role r) {
    switch (r) {
        case ROLE_ADMIN: return "Administrator";
        case ROLE_DOCTOR: return "Doctor";
        case ROLE_PATIENT: return "Patient";
    }
    return "Patient";
}

}  // namespace gui_detail

class HealthcareWindow : public QMainWindow {
public:
    explicit HealthcareWindow(const Services& services, QWidget* parent = nullptr)
        : QMainWindow(parent), s_(services) {
        setWindowTitle("E-Healthcare Management System");
        resize(1080, 700);
        applyStyle();

        stack_ = new QStackedWidget(this);
        setCentralWidget(stack_);

        buildSetupPage();
        buildLoginPage();

        Result<bool> needs = s_.auth.needsInitialSetup();
        if (!needs) {
            QMessageBox::critical(this, "Startup Error", gui_detail::qs(needs.error()));
            stack_->setCurrentWidget(loginPage_);
        } else if (needs.value()) {
            stack_->setCurrentWidget(setupPage_);
        } else {
            stack_->setCurrentWidget(loginPage_);
        }
        statusBar()->showMessage("Ready");
    }

private:
    void applyStyle() {
        qApp->setStyle("fusion");
        setStyleSheet(
            "QMainWindow { background: #f3f6f9; }"
            "QFrame#card { background: #ffffff; border: 1px solid #d5dde5; border-radius: 10px; }"
            "QLabel#title { font-size: 20px; font-weight: bold; color: #0f4c5c; }"
            "QLabel#subtitle { font-size: 13px; color: #52606d; }"
            "QPushButton { background: #0f6e8c; color: white; border: none; border-radius: 5px; "
            "              padding: 7px 14px; font-weight: 600; }"
            "QPushButton:hover { background: #0b566e; }"
            "QPushButton#secondary { background: #e4ebf1; color: #1f2933; }"
            "QPushButton#secondary:hover { background: #cfd9e2; }"
            "QPushButton#danger { background: #b42318; color: white; }"
            "QPushButton#danger:hover { background: #912018; }"
            "QTableWidget { background: #ffffff; gridline-color: #e4e9ef; border: 1px solid #d5dde5; }"
            "QHeaderView::section { background: #e9f0f5; color: #102a43; font-weight: 600; "
            "                       padding: 6px; border: none; border-bottom: 1px solid #cbd5e1; }"
            "QTabWidget::pane { border: 1px solid #d5dde5; background: #ffffff; border-radius: 4px; }"
            "QTabBar::tab { background: #e4ebf1; color: #334e68; padding: 8px 16px; margin-right: 2px; "
            "               border-top-left-radius: 4px; border-top-right-radius: 4px; }"
            "QTabBar::tab:selected { background: #ffffff; color: #0f4c5c; font-weight: 600; }");
    }

    // --------------------------------------------------------- Initial Setup
    void buildSetupPage() {
        setupPage_ = new QWidget();
        QVBoxLayout* outer = new QVBoxLayout(setupPage_);
        outer->addStretch();

        QFrame* card = new QFrame();
        card->setObjectName("card");
        card->setFixedWidth(440);
        QVBoxLayout* lay = new QVBoxLayout(card);
        lay->setContentsMargins(28, 28, 28, 28);
        lay->setSpacing(12);

        QLabel* title = new QLabel("First-Time Administrator Setup");
        title->setObjectName("title");
        QLabel* sub = new QLabel("No user accounts exist yet. Create the admin account to begin.");
        sub->setObjectName("subtitle");
        sub->setWordWrap(true);

        QLineEdit* userEdit = new QLineEdit();
        userEdit->setPlaceholderText("3-30 chars (letters, digits, _ . -)");
        QLineEdit* pw1Edit = new QLineEdit();
        pw1Edit->setEchoMode(QLineEdit::Password);
        pw1Edit->setPlaceholderText("At least 8 characters");
        QLineEdit* pw2Edit = new QLineEdit();
        pw2Edit->setEchoMode(QLineEdit::Password);

        QFormLayout* form = new QFormLayout();
        form->addRow("Admin Username:", userEdit);
        form->addRow("Password:", pw1Edit);
        form->addRow("Repeat Password:", pw2Edit);

        QPushButton* createBtn = new QPushButton("Create Administrator Account");
        connect(createBtn, &QPushButton::clicked, [this, userEdit, pw1Edit, pw2Edit]() {
            if (pw1Edit->text() != pw2Edit->text()) {
                QMessageBox::warning(this, "Setup", "The passwords do not match.");
                return;
            }
            Status s = s_.auth.createInitialAdmin(gui_detail::stds(userEdit->text()),
                                                pw1Edit->text().toStdString());
            if (!s) {
                gui_detail::showError(this, "Setup Error", s.message);
                return;
            }
            QMessageBox::information(this, "Setup Complete",
                                     "Administrator account created. Please log in.");
            pw1Edit->clear();
            pw2Edit->clear();
            stack_->setCurrentWidget(loginPage_);
        });

        lay->addWidget(title);
        lay->addWidget(sub);
        lay->addLayout(form);
        lay->addWidget(createBtn);

        QHBoxLayout* center = new QHBoxLayout();
        center->addStretch();
        center->addWidget(card);
        center->addStretch();
        outer->addLayout(center);
        outer->addStretch();

        stack_->addWidget(setupPage_);
    }

    // ------------------------------------------------------------ Login Page
    void buildLoginPage() {
        loginPage_ = new QWidget();
        QVBoxLayout* outer = new QVBoxLayout(loginPage_);
        outer->addStretch();

        QFrame* card = new QFrame();
        card->setObjectName("card");
        card->setFixedWidth(420);
        QVBoxLayout* lay = new QVBoxLayout(card);
        lay->setContentsMargins(28, 28, 28, 28);
        lay->setSpacing(14);

        QLabel* title = new QLabel("E-Healthcare Management System");
        title->setObjectName("title");
        QLabel* sub = new QLabel("Sign in with your Administrator, Doctor, or Patient account.");
        sub->setObjectName("subtitle");
        sub->setWordWrap(true);

        loginUserEdit_ = new QLineEdit();
        loginPwEdit_ = new QLineEdit();
        loginPwEdit_->setEchoMode(QLineEdit::Password);

        QFormLayout* form = new QFormLayout();
        form->addRow("Username:", loginUserEdit_);
        form->addRow("Password:", loginPwEdit_);

        QPushButton* loginBtn = new QPushButton("Login");
        QPushButton* aboutBtn = new QPushButton("About Project");
        aboutBtn->setObjectName("secondary");

        QHBoxLayout* btns = new QHBoxLayout();
        btns->addWidget(aboutBtn);
        btns->addStretch();
        btns->addWidget(loginBtn);

        connect(loginBtn, &QPushButton::clicked, [this]() { performLogin(); });
        connect(loginPwEdit_, &QLineEdit::returnPressed, [this]() { performLogin(); });
        connect(aboutBtn, &QPushButton::clicked, [this]() { showAbout(); });

        lay->addWidget(title);
        lay->addWidget(sub);
        lay->addLayout(form);
        lay->addLayout(btns);

        QHBoxLayout* center = new QHBoxLayout();
        center->addStretch();
        center->addWidget(card);
        center->addStretch();
        outer->addLayout(center);
        outer->addStretch();

        stack_->addWidget(loginPage_);
    }

    void performLogin() {
        Result<Session> res =
            s_.auth.login(gui_detail::stds(loginUserEdit_->text()), loginPwEdit_->text().toStdString());
        if (!res) {
            gui_detail::showError(this, "Login Failed", res.error());
            return;
        }
        loginPwEdit_->clear();
        session_ = res.value();
        openDashboard();
    }

    // ------------------------------------------------------------- Dashboard
    void openDashboard() {
        if (dashboardPage_) {
            stack_->removeWidget(dashboardPage_);
            delete dashboardPage_;
            dashboardPage_ = nullptr;
        }

        dashboardPage_ = new QWidget();
        QVBoxLayout* root = new QVBoxLayout(dashboardPage_);
        root->setContentsMargins(14, 12, 14, 12);
        root->setSpacing(10);

        // Top bar
        QFrame* topBar = new QFrame();
        topBar->setObjectName("card");
        QHBoxLayout* topLay = new QHBoxLayout(topBar);
        topLay->setContentsMargins(14, 10, 14, 10);

        QString userBanner = QString("Signed in as: %1 (%2)")
                                 .arg(gui_detail::qs(session_.username))
                                 .arg(gui_detail::roleLabel(session_.role));
        if (session_.isPatient()) {
            userBanner += QString("  |  Patient ID: %1").arg(session_.linkedPatientId);
        }
        QLabel* bannerLabel = new QLabel(userBanner);
        bannerLabel->setStyleSheet("font-weight: 600; color: #0f4c5c; font-size: 14px;");

        QPushButton* pwBtn = new QPushButton("Change Password");
        pwBtn->setObjectName("secondary");
        QPushButton* aboutBtn = new QPushButton("About");
        aboutBtn->setObjectName("secondary");
        QPushButton* logoutBtn = new QPushButton("Logout");
        logoutBtn->setObjectName("danger");

        connect(pwBtn, &QPushButton::clicked, [this]() { openChangePasswordDialog(); });
        connect(aboutBtn, &QPushButton::clicked, [this]() { showAbout(); });
        connect(logoutBtn, &QPushButton::clicked, [this]() { logout(); });

        topLay->addWidget(bannerLabel);
        topLay->addStretch();
        topLay->addWidget(pwBtn);
        topLay->addWidget(aboutBtn);
        topLay->addWidget(logoutBtn);
        root->addWidget(topBar);

        tabs_ = new QTabWidget();
        if (isAllowed(session_.role, PERM_VIEW_PATIENTS)) tabs_->addTab(buildPatientsTab(), "Patients");
        if (isAllowed(session_.role, PERM_VIEW_DOCTORS)) tabs_->addTab(buildDoctorsTab(), "Doctors");
        if (isAllowed(session_.role, PERM_VIEW_APPOINTMENTS))
            tabs_->addTab(buildAppointmentsTab(), "Appointments");
        if (isAllowed(session_.role, PERM_VIEW_RECORDS))
            tabs_->addTab(buildRecordsTab(), "Medical Records");
        if (isAllowed(session_.role, PERM_VIEW_PRESCRIPTIONS))
            tabs_->addTab(buildPrescriptionsTab(), "Prescriptions");
        if (isAllowed(session_.role, PERM_VIEW_BILLS)) tabs_->addTab(buildBillingTab(), "Billing");
        if (isAllowed(session_.role, PERM_VIEW_REPORTS) ||
            isAllowed(session_.role, PERM_MANAGE_USERS)) {
            tabs_->addTab(buildAdminToolsTab(), "Reports & Admin");
        }

        root->addWidget(tabs_);
        stack_->addWidget(dashboardPage_);
        stack_->setCurrentWidget(dashboardPage_);
        statusBar()->showMessage("Logged in as " + gui_detail::qs(session_.username), 4000);
    }

    void logout() {
        session_ = Session();
        stack_->setCurrentWidget(loginPage_);
        if (dashboardPage_) {
            stack_->removeWidget(dashboardPage_);
            delete dashboardPage_;
            dashboardPage_ = nullptr;
        }
        statusBar()->showMessage("Logged out", 3000);
    }

    // ---------------------------------------------------------- Patients Tab
    QWidget* buildPatientsTab() {
        QWidget* page = new QWidget();
        QVBoxLayout* lay = new QVBoxLayout(page);

        QTableWidget* table = gui_detail::makeTable(
            {"ID", "Name", "Age", "Gender", "Phone", "Email", "Blood", "Health Issue", "Emergency"});

        auto loadPatients = [this, table](const Result<vector<Patient> >& res) {
            if (!res) {
                gui_detail::showError(this, "Patients", res.error());
                return;
            }
            table->setRowCount(static_cast<int>(res.value().size()));
            for (size_t i = 0; i < res.value().size(); ++i) {
                const Patient& p = res.value()[i];
                gui_detail::setRow(
                    table, static_cast<int>(i),
                    {QString::number(p.id()), gui_detail::qs(p.name()), QString::number(p.age()),
                     gui_detail::qs(p.gender()), gui_detail::qs(p.phone()), gui_detail::qs(p.email()),
                     gui_detail::qs(p.bloodGroup()), gui_detail::qs(p.problem()),
                     gui_detail::qs(p.emergencyContact())});
            }
            gui_detail::finalizeTable(table);
            gui_detail::showWarningsStatus(
                this, res.warnings(),
                QString("Showing %1 patient(s)").arg(static_cast<int>(res.value().size())));
        };

        QHBoxLayout* bar = new QHBoxLayout();
        QPushButton* refreshBtn = new QPushButton("Refresh");
        refreshBtn->setObjectName("secondary");
        connect(refreshBtn, &QPushButton::clicked,
                [this, loadPatients]() { loadPatients(s_.patients.list(session_)); });
        bar->addWidget(refreshBtn);

        if (isAllowed(session_.role, PERM_ADD_PATIENT)) {
            QPushButton* addBtn = new QPushButton("+ Add Patient");
            connect(addBtn, &QPushButton::clicked, [this, loadPatients]() {
                if (openAddPatientDialog()) loadPatients(s_.patients.list(session_));
            });
            bar->addWidget(addBtn);
        }

        if (isAllowed(session_.role, PERM_SEARCH_PATIENTS)) {
            QPushButton* sortBtn = new QPushButton("Sort by ID");
            sortBtn->setObjectName("secondary");
            connect(sortBtn, &QPushButton::clicked,
                    [this, loadPatients]() { loadPatients(s_.patients.sortedById(session_)); });

            QComboBox* mode = new QComboBox();
            mode->addItems({"ID", "Name"});
            QLineEdit* query = new QLineEdit();
            query->setPlaceholderText("Search patients...");
            query->setMaximumWidth(200);
            QPushButton* searchBtn = new QPushButton("Search");
            connect(searchBtn, &QPushButton::clicked, [this, mode, query, table, loadPatients]() {
                if (mode->currentIndex() == 0) {
                    int id = 0;
                    if (!parseInt(gui_detail::stds(query->text()), id)) {
                        QMessageBox::warning(this, "Search", "Enter a valid numeric Patient ID.");
                        return;
                    }
                    Result<Found<Patient> > r = s_.patients.findById(session_, id);
                    if (!r) {
                        gui_detail::showError(this, "Search", r.error());
                        return;
                    }
                    vector<Patient> one;
                    if (r.value()) one.push_back(r.value().item);
                    loadPatients(Result<vector<Patient> >::success(one));
                } else {
                    loadPatients(s_.patients.searchByName(session_, gui_detail::stds(query->text())));
                }
            });

            bar->addWidget(sortBtn);
            bar->addStretch();
            bar->addWidget(mode);
            bar->addWidget(query);
            bar->addWidget(searchBtn);
        } else {
            bar->addStretch();
        }

        lay->addLayout(bar);
        lay->addWidget(table);
        loadPatients(s_.patients.list(session_));
        return page;
    }

    bool openAddPatientDialog() {
        QDialog dlg(this);
        dlg.setWindowTitle("Register Patient");
        dlg.setMinimumWidth(380);
        QFormLayout* form = new QFormLayout(&dlg);

        QSpinBox* id = gui_detail::makeIntSpin(1, 9999999);
        QLineEdit* name = new QLineEdit();
        QSpinBox* age = gui_detail::makeIntSpin(0, 150, 25);
        QLineEdit* gender = new QLineEdit();
        QLineEdit* phone = new QLineEdit();
        QLineEdit* email = new QLineEdit();
        QLineEdit* blood = new QLineEdit();
        QLineEdit* issue = new QLineEdit();
        QLineEdit* emerg = new QLineEdit();

        form->addRow("Patient ID:", id);
        form->addRow("Name:", name);
        form->addRow("Age:", age);
        form->addRow("Gender:", gender);
        form->addRow("Phone:", phone);
        form->addRow("Email:", email);
        form->addRow("Blood Group:", blood);
        form->addRow("Health Issue:", issue);
        form->addRow("Emergency No.:", emerg);

        QDialogButtonBox* buttons =
            new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
        form->addRow(buttons);
        connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
        connect(buttons, &QDialogButtonBox::accepted, [&]() {
            Patient p(id->value(), gui_detail::stds(name->text()), age->value(),
                      gui_detail::stds(gender->text()), gui_detail::stds(phone->text()),
                      gui_detail::stds(email->text()), gui_detail::stds(blood->text()),
                      gui_detail::stds(issue->text()), gui_detail::stds(emerg->text()));
            Status s = s_.patients.add(session_, p);
            if (!s) {
                gui_detail::showError(&dlg, "Validation / Save Error", s.message);
                return;
            }
            dlg.accept();
        });
        return dlg.exec() == QDialog::Accepted;
    }

    // ----------------------------------------------------------- Doctors Tab
    QWidget* buildDoctorsTab() {
        QWidget* page = new QWidget();
        QVBoxLayout* lay = new QVBoxLayout(page);

        QTableWidget* table = gui_detail::makeTable(
            {"ID", "Name", "Age", "Gender", "Phone", "Email", "Specialization", "Fee (Rs.)"});

        auto loadDoctors = [this, table](const Result<vector<Doctor> >& res) {
            if (!res) {
                gui_detail::showError(this, "Doctors", res.error());
                return;
            }
            table->setRowCount(static_cast<int>(res.value().size()));
            for (size_t i = 0; i < res.value().size(); ++i) {
                const Doctor& d = res.value()[i];
                gui_detail::setRow(
                    table, static_cast<int>(i),
                    {QString::number(d.id()), gui_detail::qs(d.name()), QString::number(d.age()),
                     gui_detail::qs(d.gender()), gui_detail::qs(d.phone()), gui_detail::qs(d.email()),
                     gui_detail::qs(d.specialization()), gui_detail::qs(formatMoney(d.consultationFee()))});
            }
            gui_detail::finalizeTable(table);
            gui_detail::showWarningsStatus(
                this, res.warnings(),
                QString("Showing %1 doctor(s)").arg(static_cast<int>(res.value().size())));
        };

        QHBoxLayout* bar = new QHBoxLayout();
        QPushButton* refreshBtn = new QPushButton("Refresh");
        refreshBtn->setObjectName("secondary");
        connect(refreshBtn, &QPushButton::clicked,
                [this, loadDoctors]() { loadDoctors(s_.doctors.list(session_)); });
        bar->addWidget(refreshBtn);

        if (isAllowed(session_.role, PERM_ADD_DOCTOR)) {
            QPushButton* addBtn = new QPushButton("+ Add Doctor");
            connect(addBtn, &QPushButton::clicked, [this, loadDoctors]() {
                if (openAddDoctorDialog()) loadDoctors(s_.doctors.list(session_));
            });
            bar->addWidget(addBtn);
        }

        if (isAllowed(session_.role, PERM_SEARCH_DOCTORS)) {
            QComboBox* mode = new QComboBox();
            mode->addItems({"ID", "Name", "Specialization"});
            QLineEdit* query = new QLineEdit();
            query->setPlaceholderText("Search doctors...");
            query->setMaximumWidth(200);
            QPushButton* searchBtn = new QPushButton("Search");
            connect(searchBtn, &QPushButton::clicked, [this, mode, query, loadDoctors]() {
                if (mode->currentIndex() == 0) {
                    int id = 0;
                    if (!parseInt(gui_detail::stds(query->text()), id)) {
                        QMessageBox::warning(this, "Search", "Enter a valid numeric Doctor ID.");
                        return;
                    }
                    Result<Found<Doctor> > r = s_.doctors.findById(session_, id);
                    if (!r) {
                        gui_detail::showError(this, "Search", r.error());
                        return;
                    }
                    vector<Doctor> one;
                    if (r.value()) one.push_back(r.value().item);
                    loadDoctors(Result<vector<Doctor> >::success(one));
                } else if (mode->currentIndex() == 1) {
                    loadDoctors(s_.doctors.searchByName(session_, gui_detail::stds(query->text())));
                } else {
                    loadDoctors(
                        s_.doctors.searchBySpecialization(session_, gui_detail::stds(query->text())));
                }
            });
            bar->addStretch();
            bar->addWidget(mode);
            bar->addWidget(query);
            bar->addWidget(searchBtn);
        } else {
            bar->addStretch();
        }

        lay->addLayout(bar);
        lay->addWidget(table);
        loadDoctors(s_.doctors.list(session_));
        return page;
    }

    bool openAddDoctorDialog() {
        QDialog dlg(this);
        dlg.setWindowTitle("Register Doctor");
        dlg.setMinimumWidth(380);
        QFormLayout* form = new QFormLayout(&dlg);

        QSpinBox* id = gui_detail::makeIntSpin(1, 9999999);
        QLineEdit* name = new QLineEdit();
        QSpinBox* age = gui_detail::makeIntSpin(0, 150, 35);
        QLineEdit* gender = new QLineEdit();
        QLineEdit* phone = new QLineEdit();
        QLineEdit* email = new QLineEdit();
        QLineEdit* spec = new QLineEdit();
        QDoubleSpinBox* fee = gui_detail::makeMoneySpin();

        form->addRow("Doctor ID:", id);
        form->addRow("Name:", name);
        form->addRow("Age:", age);
        form->addRow("Gender:", gender);
        form->addRow("Phone:", phone);
        form->addRow("Email:", email);
        form->addRow("Specialization:", spec);
        form->addRow("Consultation Fee (Rs.):", fee);

        QDialogButtonBox* buttons =
            new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
        form->addRow(buttons);
        connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
        connect(buttons, &QDialogButtonBox::accepted, [&]() {
            Doctor d(id->value(), gui_detail::stds(name->text()), age->value(),
                     gui_detail::stds(gender->text()), gui_detail::stds(phone->text()),
                     gui_detail::stds(email->text()), gui_detail::stds(spec->text()), fee->value());
            Status s = s_.doctors.add(session_, d);
            if (!s) {
                gui_detail::showError(&dlg, "Validation / Save Error", s.message);
                return;
            }
            dlg.accept();
        });
        return dlg.exec() == QDialog::Accepted;
    }

    // ------------------------------------------------------ Appointments Tab
    QWidget* buildAppointmentsTab() {
        QWidget* page = new QWidget();
        QVBoxLayout* lay = new QVBoxLayout(page);

        QTableWidget* table = gui_detail::makeTable(
            {"ID", "Patient ID", "Doctor ID", "Date", "Time", "Reason", "Status"});

        auto reload = [this, table]() {
            Result<vector<Appointment> > res = s_.appointments.list(session_);
            if (!res) {
                gui_detail::showError(this, "Appointments", res.error());
                return;
            }
            table->setRowCount(static_cast<int>(res.value().size()));
            for (size_t i = 0; i < res.value().size(); ++i) {
                const Appointment& a = res.value()[i];
                QString timeStr = QString("%1:00").arg(a.hour(), 2, 10, QChar('0'));
                gui_detail::setRow(
                    table, static_cast<int>(i),
                    {QString::number(a.id()), QString::number(a.patientId()),
                     QString::number(a.doctorId()), gui_detail::qs(a.date().toString()), timeStr,
                     gui_detail::qs(a.reason()), a.isCancelled() ? "CANCELLED" : "BOOKED"});
            }
            gui_detail::finalizeTable(table);
            gui_detail::showWarningsStatus(
                this, res.warnings(),
                QString("Showing %1 appointment(s)").arg(static_cast<int>(res.value().size())));
        };

        QHBoxLayout* bar = new QHBoxLayout();
        QPushButton* refreshBtn = new QPushButton("Refresh");
        refreshBtn->setObjectName("secondary");
        connect(refreshBtn, &QPushButton::clicked, reload);
        bar->addWidget(refreshBtn);

        if (isAllowed(session_.role, PERM_BOOK_APPOINTMENT)) {
            QPushButton* bookBtn = new QPushButton("+ Book Appointment");
            connect(bookBtn, &QPushButton::clicked, [this, reload]() {
                if (openBookAppointmentDialog()) reload();
            });
            bar->addWidget(bookBtn);
        }

        if (isAllowed(session_.role, PERM_CANCEL_APPOINTMENT)) {
            QPushButton* cancelBtn = new QPushButton("Cancel Selected");
            cancelBtn->setObjectName("danger");
            connect(cancelBtn, &QPushButton::clicked, [this, table, reload]() {
                int row = table->currentRow();
                if (row < 0) {
                    QMessageBox::information(this, "Cancel Appointment",
                                             "Select an appointment row first.");
                    return;
                }
                int id = table->item(row, 0)->text().toInt();
                Status s = s_.appointments.cancel(session_, id);
                if (!s) gui_detail::showError(this, "Cancel Appointment", s.message);
                else reload();
            });
            bar->addWidget(cancelBtn);
        }
        bar->addStretch();

        lay->addLayout(bar);
        lay->addWidget(table);
        reload();
        return page;
    }

    bool openBookAppointmentDialog() {
        QDialog dlg(this);
        dlg.setWindowTitle("Book Appointment");
        dlg.setMinimumWidth(360);
        QFormLayout* form = new QFormLayout(&dlg);

        QSpinBox* id = gui_detail::makeIntSpin(1, 9999999);
        QSpinBox* pid = gui_detail::makeIntSpin(
            1, 9999999, session_.isPatient() ? session_.linkedPatientId : 1);
        if (session_.isPatient()) pid->setEnabled(false);
        QSpinBox* did = gui_detail::makeIntSpin(1, 9999999);
        QDateEdit* date = gui_detail::makeDateEdit();
        QSpinBox* hour = gui_detail::makeIntSpin(0, 23, 10);
        QLineEdit* reason = new QLineEdit();

        form->addRow("Appointment ID:", id);
        form->addRow("Patient ID:", pid);
        form->addRow("Doctor ID:", did);
        form->addRow("Date:", date);
        form->addRow("Hour (0-23):", hour);
        form->addRow("Reason:", reason);

        QDialogButtonBox* buttons =
            new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
        form->addRow(buttons);
        connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
        connect(buttons, &QDialogButtonBox::accepted, [&]() {
            Appointment a(id->value(), pid->value(), did->value(), gui_detail::toDomainDate(date),
                          hour->value(), gui_detail::stds(reason->text()));
            Status s = s_.appointments.book(session_, a);
            if (!s) {
                gui_detail::showError(&dlg, "Booking Error", s.message);
                return;
            }
            dlg.accept();
        });
        return dlg.exec() == QDialog::Accepted;
    }

    // --------------------------------------------------- Medical Records Tab
    QWidget* buildRecordsTab() {
        QWidget* page = new QWidget();
        QVBoxLayout* lay = new QVBoxLayout(page);

        QTableWidget* table = gui_detail::makeTable(
            {"ID", "Patient ID", "Doctor ID", "Visit Date", "Diagnosis", "Treatment", "Test Result",
             "Notes"});

        QSpinBox* filterPid = gui_detail::makeIntSpin(0, 9999999, 0);
        filterPid->setSpecialValueText("All");

        auto reload = [this, table, filterPid]() {
            int pid = session_.isPatient() ? session_.linkedPatientId : filterPid->value();
            Result<vector<MedicalRecord> > res = s_.records.list(session_, pid);
            if (!res) {
                gui_detail::showError(this, "Medical Records", res.error());
                return;
            }
            table->setRowCount(static_cast<int>(res.value().size()));
            for (size_t i = 0; i < res.value().size(); ++i) {
                const MedicalRecord& r = res.value()[i];
                gui_detail::setRow(
                    table, static_cast<int>(i),
                    {QString::number(r.id()), QString::number(r.patientId()),
                     QString::number(r.doctorId()), gui_detail::qs(r.visitDate().toString()),
                     gui_detail::qs(r.diagnosis()), gui_detail::qs(r.treatment()),
                     gui_detail::qs(r.testResult()), gui_detail::qs(r.notes())});
            }
            gui_detail::finalizeTable(table);
            gui_detail::showWarningsStatus(
                this, res.warnings(),
                QString("Showing %1 medical record(s)").arg(static_cast<int>(res.value().size())));
        };

        QHBoxLayout* bar = new QHBoxLayout();
        QPushButton* refreshBtn = new QPushButton("Refresh");
        refreshBtn->setObjectName("secondary");
        connect(refreshBtn, &QPushButton::clicked, reload);
        bar->addWidget(refreshBtn);

        if (isAllowed(session_.role, PERM_ADD_RECORD)) {
            QPushButton* addBtn = new QPushButton("+ Add Record");
            connect(addBtn, &QPushButton::clicked, [this, reload]() {
                if (openAddRecordDialog()) reload();
            });
            bar->addWidget(addBtn);
        }

        if (!session_.isPatient()) {
            bar->addStretch();
            bar->addWidget(new QLabel("Filter Patient ID:"));
            bar->addWidget(filterPid);
            QPushButton* applyBtn = new QPushButton("Filter");
            applyBtn->setObjectName("secondary");
            connect(applyBtn, &QPushButton::clicked, reload);
            bar->addWidget(applyBtn);
        } else {
            filterPid->hide();
            bar->addStretch();
        }

        lay->addLayout(bar);
        lay->addWidget(table);
        reload();
        return page;
    }

    bool openAddRecordDialog() {
        QDialog dlg(this);
        dlg.setWindowTitle("Add Medical Record");
        dlg.setMinimumWidth(400);
        QFormLayout* form = new QFormLayout(&dlg);

        QSpinBox* id = gui_detail::makeIntSpin(1, 9999999);
        QSpinBox* pid = gui_detail::makeIntSpin(1, 9999999);
        QSpinBox* did = gui_detail::makeIntSpin(1, 9999999);
        QDateEdit* date = gui_detail::makeDateEdit();
        QLineEdit* diag = new QLineEdit();
        QLineEdit* treat = new QLineEdit();
        QLineEdit* test = new QLineEdit();
        QLineEdit* notes = new QLineEdit();

        form->addRow("Record ID:", id);
        form->addRow("Patient ID:", pid);
        form->addRow("Doctor ID:", did);
        form->addRow("Visit Date:", date);
        form->addRow("Diagnosis:", diag);
        form->addRow("Treatment:", treat);
        form->addRow("Test Result:", test);
        form->addRow("Doctor Notes:", notes);

        QDialogButtonBox* buttons =
            new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
        form->addRow(buttons);
        connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
        connect(buttons, &QDialogButtonBox::accepted, [&]() {
            MedicalRecord r(id->value(), pid->value(), did->value(), gui_detail::toDomainDate(date),
                            gui_detail::stds(diag->text()), gui_detail::stds(treat->text()),
                            gui_detail::stds(test->text()), gui_detail::stds(notes->text()));
            Status s = s_.records.add(session_, r);
            if (!s) {
                gui_detail::showError(&dlg, "Validation / Save Error", s.message);
                return;
            }
            dlg.accept();
        });
        return dlg.exec() == QDialog::Accepted;
    }

    // ----------------------------------------------------- Prescriptions Tab
    QWidget* buildPrescriptionsTab() {
        QWidget* page = new QWidget();
        QVBoxLayout* lay = new QVBoxLayout(page);

        QTableWidget* table = gui_detail::makeTable(
            {"ID", "Patient ID", "Doctor ID", "Date", "Medicine", "Dosage", "Frequency",
             "Days", "Instructions"});

        QSpinBox* filterPid = gui_detail::makeIntSpin(0, 9999999, 0);
        filterPid->setSpecialValueText("All");

        auto reload = [this, table, filterPid]() {
            int pid = session_.isPatient() ? session_.linkedPatientId : filterPid->value();
            Result<vector<Prescription> > res = s_.prescriptions.list(session_, pid);
            if (!res) {
                gui_detail::showError(this, "Prescriptions", res.error());
                return;
            }
            table->setRowCount(static_cast<int>(res.value().size()));
            for (size_t i = 0; i < res.value().size(); ++i) {
                const Prescription& p = res.value()[i];
                gui_detail::setRow(
                    table, static_cast<int>(i),
                    {QString::number(p.id()), QString::number(p.patientId()),
                     QString::number(p.doctorId()), gui_detail::qs(p.date().toString()),
                     gui_detail::qs(p.medicine().name()), gui_detail::qs(p.medicine().dosage()),
                     gui_detail::qs(p.medicine().frequency()),
                     QString::number(p.medicine().durationDays()),
                     gui_detail::qs(p.instructions())});
            }
            gui_detail::finalizeTable(table);
            gui_detail::showWarningsStatus(
                this, res.warnings(),
                QString("Showing %1 prescription(s)").arg(static_cast<int>(res.value().size())));
        };

        QHBoxLayout* bar = new QHBoxLayout();
        QPushButton* refreshBtn = new QPushButton("Refresh");
        refreshBtn->setObjectName("secondary");
        connect(refreshBtn, &QPushButton::clicked, reload);
        bar->addWidget(refreshBtn);

        if (isAllowed(session_.role, PERM_CREATE_PRESCRIPTION)) {
            QPushButton* addBtn = new QPushButton("+ Create Prescription");
            connect(addBtn, &QPushButton::clicked, [this, reload]() {
                if (openCreatePrescriptionDialog()) reload();
            });
            bar->addWidget(addBtn);
        }

        if (!session_.isPatient()) {
            bar->addStretch();
            bar->addWidget(new QLabel("Filter Patient ID:"));
            bar->addWidget(filterPid);
            QPushButton* applyBtn = new QPushButton("Filter");
            applyBtn->setObjectName("secondary");
            connect(applyBtn, &QPushButton::clicked, reload);
            bar->addWidget(applyBtn);
        } else {
            filterPid->hide();
            bar->addStretch();
        }

        lay->addLayout(bar);
        lay->addWidget(table);
        reload();
        return page;
    }

    bool openCreatePrescriptionDialog() {
        QDialog dlg(this);
        dlg.setWindowTitle("Create Prescription");
        dlg.setMinimumWidth(400);
        QFormLayout* form = new QFormLayout(&dlg);

        QSpinBox* id = gui_detail::makeIntSpin(1, 9999999);
        QSpinBox* pid = gui_detail::makeIntSpin(1, 9999999);
        QSpinBox* did = gui_detail::makeIntSpin(1, 9999999);
        QDateEdit* date = gui_detail::makeDateEdit();
        QLineEdit* med = new QLineEdit();
        QLineEdit* dosage = new QLineEdit();
        QLineEdit* freq = new QLineEdit();
        QSpinBox* days = gui_detail::makeIntSpin(1, 3650, 5);
        QLineEdit* instr = new QLineEdit();

        form->addRow("Prescription ID:", id);
        form->addRow("Patient ID:", pid);
        form->addRow("Doctor ID:", did);
        form->addRow("Date:", date);
        form->addRow("Medicine Name:", med);
        form->addRow("Dosage:", dosage);
        form->addRow("Frequency:", freq);
        form->addRow("Duration (days):", days);
        form->addRow("Instructions:", instr);

        QDialogButtonBox* buttons =
            new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
        form->addRow(buttons);
        connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
        connect(buttons, &QDialogButtonBox::accepted, [&]() {
            Prescription p(id->value(), pid->value(), did->value(), gui_detail::toDomainDate(date),
                           Medicine(gui_detail::stds(med->text()), gui_detail::stds(dosage->text()),
                                    gui_detail::stds(freq->text()), days->value()),
                           gui_detail::stds(instr->text()));
            Status s = s_.prescriptions.create(session_, p);
            if (!s) {
                gui_detail::showError(&dlg, "Validation / Save Error", s.message);
                return;
            }
            dlg.accept();
        });
        return dlg.exec() == QDialog::Accepted;
    }

    // ----------------------------------------------------------- Billing Tab
    QWidget* buildBillingTab() {
        QWidget* page = new QWidget();
        QVBoxLayout* lay = new QVBoxLayout(page);

        QTableWidget* table = gui_detail::makeTable(
            {"Bill ID", "Patient ID", "Consult", "Medicine", "Tests", "Room", "Discount",
             "Tax %", "Total (Rs.)", "Status"});

        QSpinBox* filterPid = gui_detail::makeIntSpin(0, 9999999, 0);
        filterPid->setSpecialValueText("All");

        auto reload = [this, table, filterPid]() {
            int pid = session_.isPatient() ? session_.linkedPatientId : filterPid->value();
            Result<vector<Bill> > res = s_.billing.list(session_, pid);
            if (!res) {
                gui_detail::showError(this, "Billing", res.error());
                return;
            }
            table->setRowCount(static_cast<int>(res.value().size()));
            for (size_t i = 0; i < res.value().size(); ++i) {
                const Bill& b = res.value()[i];
                gui_detail::setRow(
                    table, static_cast<int>(i),
                    {QString::number(b.id()), QString::number(b.patientId()),
                     gui_detail::qs(formatMoney(b.consultation())),
                     gui_detail::qs(formatMoney(b.medicineCharge())),
                     gui_detail::qs(formatMoney(b.testCharge())),
                     gui_detail::qs(formatMoney(b.roomCharge())),
                     gui_detail::qs(formatMoney(b.discount())),
                     gui_detail::qs(formatMoney(b.tax())),
                     gui_detail::qs(formatMoney(b.total())),
                     b.status() == BILL_PAID ? "PAID" : "UNPAID"});
            }
            gui_detail::finalizeTable(table);
            gui_detail::showWarningsStatus(
                this, res.warnings(),
                QString("Showing %1 bill(s)").arg(static_cast<int>(res.value().size())));
        };

        QHBoxLayout* bar = new QHBoxLayout();
        QPushButton* refreshBtn = new QPushButton("Refresh");
        refreshBtn->setObjectName("secondary");
        connect(refreshBtn, &QPushButton::clicked, reload);
        bar->addWidget(refreshBtn);

        if (isAllowed(session_.role, PERM_GENERATE_BILL)) {
            QPushButton* genBtn = new QPushButton("+ Generate Bill");
            connect(genBtn, &QPushButton::clicked, [this, reload]() {
                if (openGenerateBillDialog()) reload();
            });
            bar->addWidget(genBtn);
        }

        if (!session_.isPatient()) {
            bar->addStretch();
            bar->addWidget(new QLabel("Filter Patient ID:"));
            bar->addWidget(filterPid);
            QPushButton* applyBtn = new QPushButton("Filter");
            applyBtn->setObjectName("secondary");
            connect(applyBtn, &QPushButton::clicked, reload);
            bar->addWidget(applyBtn);
        } else {
            filterPid->hide();
            bar->addStretch();
        }

        lay->addLayout(bar);
        lay->addWidget(table);
        reload();
        return page;
    }

    bool openGenerateBillDialog() {
        QDialog dlg(this);
        dlg.setWindowTitle("Generate Bill");
        dlg.setMinimumWidth(360);
        QFormLayout* form = new QFormLayout(&dlg);

        QSpinBox* id = gui_detail::makeIntSpin(1, 9999999);
        QSpinBox* pid = gui_detail::makeIntSpin(1, 9999999);
        QDoubleSpinBox* consult = gui_detail::makeMoneySpin();
        QDoubleSpinBox* med = gui_detail::makeMoneySpin();
        QDoubleSpinBox* tests = gui_detail::makeMoneySpin();
        QDoubleSpinBox* room = gui_detail::makeMoneySpin();
        QDoubleSpinBox* discount = gui_detail::makeMoneySpin();
        QDoubleSpinBox* tax = gui_detail::makeMoneySpin(100.0);

        form->addRow("Bill ID:", id);
        form->addRow("Patient ID:", pid);
        form->addRow("Consultation (Rs.):", consult);
        form->addRow("Medicine (Rs.):", med);
        form->addRow("Tests (Rs.):", tests);
        form->addRow("Room Charges (Rs.):", room);
        form->addRow("Discount (Rs.):", discount);
        form->addRow("Tax (%):", tax);

        QDialogButtonBox* buttons =
            new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
        form->addRow(buttons);
        connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
        connect(buttons, &QDialogButtonBox::accepted, [&]() {
            Bill input(id->value(), pid->value(), consult->value(), med->value(), tests->value(),
                       room->value(), discount->value(), tax->value());
            Result<Bill> res = s_.billing.generate(session_, input);
            if (!res) {
                gui_detail::showError(&dlg, "Billing Error", res.error());
                return;
            }
            QMessageBox::information(&dlg, "Bill Generated", gui_detail::qs(res.value().describe()));
            dlg.accept();
        });
        return dlg.exec() == QDialog::Accepted;
    }

    // --------------------------------------------------- Reports & Admin Tab
    QWidget* buildAdminToolsTab() {
        QWidget* page = new QWidget();
        QGridLayout* grid = new QGridLayout(page);
        grid->setSpacing(14);

        // System Report box
        QGroupBox* reportBox = new QGroupBox("System Statistics");
        QVBoxLayout* reportLay = new QVBoxLayout(reportBox);
        QLabel* reportText = new QLabel();
        reportText->setStyleSheet("font-family: Consolas, monospace; font-size: 13px;");
        reportText->setTextInteractionFlags(Qt::TextSelectableByMouse);
        QPushButton* refreshReport = new QPushButton("Refresh Report");

        auto loadReport = [this, reportText]() {
            Result<SystemReport> r = s_.reports.generate(session_);
            if (!r) {
                reportText->setText("Error: " + gui_detail::qs(r.error()));
                return;
            }
            const SystemReport& rep = r.value();
            QString txt = QString("Patients         : %1\n"
                                  "Doctors          : %2\n"
                                  "Appointments     : %3\n"
                                  "Medical Records  : %4\n"
                                  "Prescriptions    : %5\n"
                                  "Bills            : %6\n"
                                  "Total Bill Value : Rs. %7")
                              .arg(rep.patients)
                              .arg(rep.doctors)
                              .arg(rep.appointments)
                              .arg(rep.records)
                              .arg(rep.prescriptions)
                              .arg(rep.bills)
                              .arg(gui_detail::qs(formatMoney(rep.totalBillValue)));
            if (!rep.warnings.empty()) {
                txt += QString("\n\nWarnings (%1 malformed row(s) skipped):")
                           .arg(static_cast<int>(rep.warnings.size()));
                for (size_t i = 0; i < rep.warnings.size(); ++i)
                    txt += "\n  - " + gui_detail::qs(rep.warnings[i]);
            }
            reportText->setText(txt);
        };
        connect(refreshReport, &QPushButton::clicked, loadReport);
        reportLay->addWidget(reportText);
        reportLay->addStretch();
        reportLay->addWidget(refreshReport, 0, Qt::AlignLeft);
        loadReport();

        // User Accounts box
        QGroupBox* userBox = new QGroupBox("Create User Account");
        QFormLayout* userForm = new QFormLayout(userBox);
        QComboBox* roleCombo = new QComboBox();
        roleCombo->addItems({"Administrator", "Doctor", "Patient"});
        QSpinBox* linkedPid = gui_detail::makeIntSpin(1, 9999999);
        linkedPid->setEnabled(false);
        QLineEdit* uname = new QLineEdit();
        QLineEdit* pw1 = new QLineEdit();
        pw1->setEchoMode(QLineEdit::Password);
        QLineEdit* pw2 = new QLineEdit();
        pw2->setEchoMode(QLineEdit::Password);
        QPushButton* createUserBtn = new QPushButton("Create User");

        connect(roleCombo, &QComboBox::currentIndexChanged,
                [linkedPid](int idx) { linkedPid->setEnabled(idx == 2); });

        connect(createUserBtn, &QPushButton::clicked,
                [this, roleCombo, linkedPid, uname, pw1, pw2]() {
                    if (pw1->text() != pw2->text()) {
                        QMessageBox::warning(this, "User Accounts", "The passwords do not match.");
                        return;
                    }
                    Role r = ROLE_ADMIN;
                    if (roleCombo->currentIndex() == 1) r = ROLE_DOCTOR;
                    else if (roleCombo->currentIndex() == 2) r = ROLE_PATIENT;
                    int pid = (r == ROLE_PATIENT) ? linkedPid->value() : 0;

                    Status s = s_.auth.addUser(session_, gui_detail::stds(uname->text()),
                                              pw1->text().toStdString(), r, pid);
                    if (!s) {
                        gui_detail::showError(this, "User Accounts", s.message);
                        return;
                    }
                    QMessageBox::information(this, "User Accounts", "User account created.");
                    uname->clear();
                    pw1->clear();
                    pw2->clear();
                });

        userForm->addRow("Role:", roleCombo);
        userForm->addRow("Linked Patient ID:", linkedPid);
        userForm->addRow("Username:", uname);
        userForm->addRow("Password:", pw1);
        userForm->addRow("Repeat Password:", pw2);
        userForm->addRow("", createUserBtn);

        // Settings & Backup box
        QGroupBox* dataBox = new QGroupBox("Settings & Data Backup");
        QVBoxLayout* dataLay = new QVBoxLayout(dataBox);
        Result<string> loc = s_.data.location(session_);
        QLabel* locLabel =
            new QLabel("Data folder: " + (loc ? gui_detail::qs(loc.value()) : gui_detail::qs(loc.error())));
        locLabel->setWordWrap(true);
        QPushButton* backupBtn = new QPushButton("Create Timestamped Backup");
        connect(backupBtn, &QPushButton::clicked, [this]() {
            Result<string> b = s_.data.createBackup(session_);
            if (!b) {
                gui_detail::showError(this, "Backup Failed", b.error());
                return;
            }
            QMessageBox::information(this, "Backup Created",
                                     "Backup files created with prefix:\n" + gui_detail::qs(b.value()));
        });
        dataLay->addWidget(locLabel);
        dataLay->addWidget(backupBtn, 0, Qt::AlignLeft);

        grid->addWidget(reportBox, 0, 0);
        grid->addWidget(userBox, 0, 1);
        grid->addWidget(dataBox, 1, 0, 1, 2);
        grid->setColumnStretch(0, 1);
        grid->setColumnStretch(1, 1);
        return page;
    }

    // ------------------------------------------------------- Shared Dialogs
    void openChangePasswordDialog() {
        QDialog dlg(this);
        dlg.setWindowTitle("Change Password");
        dlg.setMinimumWidth(340);
        QFormLayout* form = new QFormLayout(&dlg);

        QLineEdit* cur = new QLineEdit();
        cur->setEchoMode(QLineEdit::Password);
        QLineEdit* next = new QLineEdit();
        next->setEchoMode(QLineEdit::Password);
        QLineEdit* again = new QLineEdit();
        again->setEchoMode(QLineEdit::Password);

        form->addRow("Current Password:", cur);
        form->addRow("New Password:", next);
        form->addRow("Repeat New:", again);

        QDialogButtonBox* buttons =
            new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
        form->addRow(buttons);
        connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
        connect(buttons, &QDialogButtonBox::accepted, [&]() {
            if (next->text() != again->text()) {
                QMessageBox::warning(&dlg, "Change Password", "The new passwords do not match.");
                return;
            }
            Status s = s_.auth.changeOwnPassword(session_, cur->text().toStdString(),
                                                 next->text().toStdString());
            if (!s) {
                gui_detail::showError(&dlg, "Change Password", s.message);
                return;
            }
            QMessageBox::information(&dlg, "Change Password", "Password changed.");
            dlg.accept();
        });
        dlg.exec();
    }

    void showAbout() {
        QMessageBox::about(
            this, "About E-Healthcare Management System",
            "<h3>E-Healthcare Management System</h3>"
            "<p>Desktop C++ healthcare management application with layered OOP design, "
            "role-based access control, PBKDF2-HMAC-SHA256 authentication, and persistent "
            "<code>.dat</code> file storage.</p>"
            "<p><b>Modules:</b> Patients, Doctors, Appointments, Medical Records, "
            "Prescriptions, Billing, Reports, User Accounts, and Backups.</p>");
    }

    Services s_;
    Session session_;
    QStackedWidget* stack_ = nullptr;
    QWidget* setupPage_ = nullptr;
    QWidget* loginPage_ = nullptr;
    QWidget* dashboardPage_ = nullptr;
    QTabWidget* tabs_ = nullptr;
    QLineEdit* loginUserEdit_ = nullptr;
    QLineEdit* loginPwEdit_ = nullptr;
};

}  // namespace ehc

#endif
