#include "mainwindow.h"

#include "postloaddictionary.h"
#include "sqliteconnector.h"
#include "workconditionsdictionary.h"
#include "departmentsdictionary.h"
#include "groupdictionary.h"
#include "powerdictionary.h"
#include "financingsourcesdictionary.h"
#include "learningplandictionary.h"
#include "specializationdictionary.h"
#include "userdictionary.h"
#include "loaddistributor.h"
#include "lecturerdictionary.h"
#include "titledictionary.h"
#include "disciplinedictionary.h"
#include "learningformdictionary.h"
#include "attestformdictionary.h"
#include <QEvent>

MainWindow* MainWindow::m_instance = nullptr;

// Связываем: (КТО, КАКОЙ СИГНАЛ, КОМУ ОТВЕТИТЬ, КАКИМ СЛОТОМ)
// QObject::connect(btn, SIGNAL(clicked()), this, SLOT(onBtnClicked()));

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent)
{
    m_instance = this;
    /* ПОДГОТОВКА */
    SQLiteConnector* connector = SQLiteConnector::instance();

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

    // Меню справочников
    auto dictionariesMenu = new QMenu("Справочники");
    dictionariesMenu->addAction("Должности", this, [this]() {
        this->dictButton<PostLoadDictionary>("Справочник должностей");
    });
    dictionariesMenu->addAction("Условия трудоустройства", this, [this]() {
        this->dictButton<WorkConditionsDictionary>("Справочник условий трудоустройства");
    });
    dictionariesMenu->addAction("Кафедры", this, [this]() {
        this->dictButton<DepartmentsDictionary>("Справочник кафедр");
    });
    dictionariesMenu->addAction("Группы", this, [this]() {
        this->dictButton<GroupDictionary>("Справочник групп");
    });
    dictionariesMenu->addAction("Ученые степени", this, [this]() {
        this->dictButton<PowerDictionary>("Справочник ученых степеней");
    });
    dictionariesMenu->addAction("Ученые звания", this, [this]() {
        this->dictButton<TitleDictionary>("Справочник ученых званий");
    });
    dictionariesMenu->addAction("Источники финансирования", this, [this]() {
        this->dictButton<FinancingSourcesDictionary>("Справочник источников финансирования");
    });
    dictionariesMenu->addAction("Учебные планы", this, [this]() {
        this->dictButton<LearningPlanDictionary>("Справочник учебных планов");
    });
    dictionariesMenu->addAction("Формы обучения", this, [this]() {
        this->dictButton<LearningFormDictionary>("Справочник форм обучения");
    });
    dictionariesMenu->addAction("Дисциплины", this, [this]() {
        this->dictButton<DisciplineDictionary>("Справочник дисциплин");
    });
    dictionariesMenu->addAction("Направления подготовки", this, [this]() {
        this->dictButton<SpecializationDictionary>("Справочник направлений подготовки");
    });
    dictionariesMenu->addAction("Физические лица", this, [this]() {
        this->dictButton<UserDictionary>("Справочник физических лиц");
    });
    dictionariesMenu->addAction("Преподаватели", this, [this]() {
        this->dictButton<LecturerDictionary>("Справочник преподавателей");
    });
    dictionariesMenu->addAction("Формы аттестации", this, [this]() {
        this->dictButton<AttestFormDictionary>("Справочник форм аттестации");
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
                updateSidePanel(dict->getSidePanelButtons());
            } else if (dist) {
                updateSidePanel(dist->getSidePanelButtons());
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

    auto leftPanel = new QDockWidget("Панель управления", this);
    addDockWidget(Qt::LeftDockWidgetArea, leftPanel);
    leftPanel->setFeatures(QDockWidget::NoDockWidgetFeatures);
    
    leftPanel->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Preferred);

    sidePanelContainer = new QWidget(leftPanel);
    sidePanelLayout = new QVBoxLayout(sidePanelContainer);
    sidePanelLayout->setAlignment(Qt::AlignTop);
    
    sidePanelLayout->setSizeConstraint(QLayout::SetFixedSize);
    
    leftPanel->setWidget(sidePanelContainer);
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
                     updateSidePanel(dict->getSidePanelButtons());
                 } else if (dist) {
                     updateSidePanel(dist->getSidePanelButtons());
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
    auto connector = SQLiteConnector::instance();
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
