#include "mainwindow.h"

#include "hoursdictionary.h"
#include "postloaddictionary.h"
#include "dbconnector.h"
#include "workconditionsdictionary.h"
#include "departmentsdictionary.h"
#include "groupdictionary.h"
#include "powerdictionary.h"
#include "financingsourcesdictionary.h"
#include "learningplandictionary.h"
#include "specializationdictionary.h"
#include "userdictionary.h"
#include "disciplinedictionary.h"
#include "loaddistributor.h"
#include "lecturerdictionary.h"
#include "titledictionary.h"
#include <QEvent>
#include <QCryptographicHash>

MainWindow* MainWindow::m_instance = nullptr;

// Связываем: (КТО, КАКОЙ СИГНАЛ, КОМУ ОТВЕТИТЬ, КАКИМ СЛОТОМ)
// QObject::connect(btn, SIGNAL(clicked()), this, SLOT(onBtnClicked()));

// Поэтапно собираем главное окно: меню, MDI-зону, обработчики вкладок и боковую панель.
MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent)
{
    m_instance = this;
    /* ПОДГОТОВКА */
    DbConnector* connector = DbConnector::instance();

    /* ОКНО ПРИЛОЖЕНИЯ */

    setWindowTitle("Клиент");
    resize(1280, 720);

    /* МАКЕТ */

    auto menuBar = this->menuBar();

    /* ВЕРХНЕЕ МЕНЮ ПРИЛОЖЕНИЯ */

    // Меню добавлений
    auto additionsMenu = new QMenu("Добавить");
    additionsMenu->addAction("Добавить физическое лицо", this, SLOT(addHumanButton()));
    menuBar->addMenu(additionsMenu);

    // Справочники сгруппированы по предметной области; внутри групп пункты идут по алфавиту.
    auto dictionariesMenu = new QMenu("Справочники");
    auto peopleMenu = dictionariesMenu->addMenu("Люди и роли");
    peopleMenu->addAction("Должности", this, [this]() {
        this->dictButton<PostLoadDictionary>("Справочник должностей");
    });
    peopleMenu->addAction("Преподаватели", this, [this]() {
        this->dictButton<LecturerDictionary>("Справочник преподавателей");
    });
    peopleMenu->addAction("Физические лица", this, [this]() {
        this->dictButton<UserDictionary>("Справочник физических лиц");
    });
    peopleMenu->addAction("Ученые степени", this, [this]() {
        this->dictButton<PowerDictionary>("Справочник ученых степеней");
    });
    peopleMenu->addAction("Ученые звания", this, [this]() {
        this->dictButton<TitleDictionary>("Справочник ученых званий");
    });

    auto educationMenu = dictionariesMenu->addMenu("Учебный процесс");
    educationMenu->addAction("Дисциплины", this, [this]() {
        this->dictButton<DisciplineDictionary>("Справочник дисциплин");
    });
    educationMenu->addAction("Группы", this, [this]() {
        this->dictButton<GroupDictionary>("Справочник групп");
    });
    educationMenu->addAction("Направления подготовки", this, [this]() {
        this->dictButton<SpecializationDictionary>("Справочник направлений подготовки");
    });
    educationMenu->addAction("Учебные планы", this, [this]() {
        this->dictButton<LearningPlanDictionary>("Справочник учебных планов");
    });
    educationMenu->addAction("Часы", this, [this]() {
        this->dictButton<HoursDictionary>("Справочник часов");
    });

    auto organizationMenu = dictionariesMenu->addMenu("Организация");
    organizationMenu->addAction("Кафедры", this, [this]() {
        this->dictButton<DepartmentsDictionary>("Справочник кафедр");
    });
    organizationMenu->addAction("Условия трудоустройства", this, [this]() {
        this->dictButton<WorkConditionsDictionary>("Справочник условий трудоустройства");
    });

    auto serviceMenu = dictionariesMenu->addMenu("Служебные и финансовые");
    serviceMenu->addAction("Источники финансирования", this, [this]() {
        this->dictButton<FinancingSourcesDictionary>("Справочник источников финансирования");
    });

    menuBar->addMenu(dictionariesMenu);

    auto loadMenu = new QMenu("Нагрузка");
    loadMenu->addAction("Распределение нагрузки", this, [this]() {
        this->dictButton<LoadDistributor>("Распределение учебной нагрузки");
    });
    menuBar->addMenu(loadMenu);

    auto viewMenu = new QMenu("Вид");
    viewMenu->addAction("Режим вкладок", this, SLOT(setTabbedView()));
    viewMenu->addAction("Оконный режим", this, SLOT(setSubWindowView()));
    viewMenu->addSeparator();
    viewMenu->addAction("Расположить каскадом", this, SLOT(cascadeWindows()));
    viewMenu->addAction("Расположить плиткой", this, SLOT(tileWindows()));
    menuBar->addMenu(viewMenu);

    /* ЦЕНТРАЛЬНАЯ ЗОНА */

    tabs = new QMdiArea(this);
    setCentralWidget(tabs);
    tabs->setTabsClosable(true);

    connect(tabs, &QMdiArea::subWindowActivated, this, [this](QMdiSubWindow *window) {
        if (window) {
            BaseDictionary *dict = qobject_cast<BaseDictionary*>(window);
            LoadDistributor *dist = qobject_cast<LoadDistributor*>(window);
            if (dict) {
                updateSidePanel(nullptr);
            } else if (dist) {
                updateSidePanel(nullptr);
            } else {
                updateSidePanel(nullptr);
            }
        } else {
            updateSidePanel(nullptr);
        }
    });

    // Режим вкладок по умолчанию
    tabs->setViewMode(QMdiArea::TabbedView);

    /* ЛЕВАЯ ПАНЕЛЬ */

    leftPanel = new QDockWidget("Панель управления", this);
    addDockWidget(Qt::LeftDockWidgetArea, leftPanel);
    leftPanel->setFeatures(QDockWidget::NoDockWidgetFeatures);
    
    leftPanel->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Preferred);

    sidePanelContainer = new QWidget(leftPanel);
    sidePanelLayout = new QVBoxLayout(sidePanelContainer);
    sidePanelLayout->setAlignment(Qt::AlignTop);
    
    sidePanelLayout->setSizeConstraint(QLayout::SetFixedSize);
    
    leftPanel->setWidget(sidePanelContainer);
    leftPanel->hide();
}

void MainWindow::updateSidePanel(QWidget* widget)
{
    QLayoutItem *item;
    while ((item = sidePanelLayout->takeAt(0)) != nullptr) {
        if (item->widget()) {
            item->widget()->setParent(nullptr);
            item->widget()->hide();
        }
        delete item;
    }
    
    if (widget) {
        sidePanelLayout->addWidget(widget);
        widget->show();
        leftPanel->show();
    } else {
        leftPanel->hide();
    }
}

void MainWindow::changeEvent(QEvent* event)
{
    if (event->type() == QEvent::ActivationChange) {
        if (isActiveWindow()) {
             QMdiSubWindow *activeSub = tabs->activeSubWindow();
             if (activeSub) {
                 BaseDictionary *dict = qobject_cast<BaseDictionary*>(activeSub);
                 LoadDistributor *dist = qobject_cast<LoadDistributor*>(activeSub);
                 if (dict) {
                      updateSidePanel(nullptr);
                 } else if (dist) {
                     updateSidePanel(nullptr);
                 } else {
                     updateSidePanel(nullptr);
                 }
             }
        }
    }
    QMainWindow::changeEvent(event);
}

void MainWindow::addHumanButton()
{
    auto connector = DbConnector::instance();
    auto rolesData = connector->execute("SELECT role_id, role_name FROM ROLE;");

    QStringList roleNames;
    QList<QVariant> roleIds;
    for (const auto& row : rolesData) {
        roleIds << row["role_id"];
        roleNames << row["role_name"].toString();
    }

    QList<FieldInfo> fields = {
        {"Фамилия", FieldType::Text},
        {"Имя", FieldType::Text},
        {"Отчество", FieldType::Text},
        {"Роль", FieldType::List, roleNames, roleIds},
        {"Email", FieldType::Text},
        {"Пароль", FieldType::Password}
    };

    UniversalEntityForm form(fields, "Добавление пользователя", this);

    if (form.exec() == QDialog::Accepted) {
        QList<QVariant> values = form.getValues();

        QString rawPassword = values[5].toString();
        QString hashedPassword = QString(QCryptographicHash::hash(rawPassword.toUtf8(), QCryptographicHash::Sha256).toHex());
        
        QList<QVariant> insertArgs = {
            values[3],
            values[1],
            values[0],
            values[2],
            values[4],
            hashedPassword
        };

        bool ok = connector->executeSafe(
            "INSERT INTO USER (role, name, surname, third_name, email, password) VALUES (?, ?, ?, ?, ?, ?);",
            insertArgs
        );

        if (ok) {
            qDebug() << "Пользователь успешно добавлен";
        } else {
            qDebug() << "Ошибка при добавлении пользователя";
        }
    }
}

void MainWindow::setTabbedView()
{
    tabs->setViewMode(QMdiArea::TabbedView);
}

void MainWindow::setSubWindowView()
{
    tabs->setViewMode(QMdiArea::SubWindowView);
}

void MainWindow::cascadeWindows()
{
    tabs->cascadeSubWindows();
}

void MainWindow::tileWindows()
{
    tabs->tileSubWindows();
}
