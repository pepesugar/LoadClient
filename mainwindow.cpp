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

// Связываем: (КТО, КАКОЙ СИГНАЛ, КОМУ ОТВЕТИТЬ, КАКИМ СЛОТОМ)
// QObject::connect(btn, SIGNAL(clicked()), this, SLOT(onBtnClicked()));

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent)
{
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
    dictionariesMenu->addAction("Источники финансирования", this, [this]() {
        this->dictButton<FinancingSourcesDictionary>("Справочник источников финансирования");
    });
    dictionariesMenu->addAction("Учебные планы", this, [this]() {
        this->dictButton<LearningPlanDictionary>("Справочник учебных планов");
    });
    dictionariesMenu->addAction("Направления подготовки", this, [this]() {
        this->dictButton<SpecializationDictionary>("Справочник направлений подготовки");
    });

    menuBar->addMenu(dictionariesMenu);

    /* ЦЕНТРАЛЬНАЯ ЗОНА */

    tabs = new QMdiArea(this);
    setCentralWidget(tabs);
    tabs->setTabsClosable(true);

    // Режим вкладок по умолчанию
    tabs->setViewMode(QMdiArea::TabbedView);

    /* ЛЕВАЯ ПАНЕЛЬ */

    auto leftPanel = new QDockWidget(this);
    addDockWidget(Qt::LeftDockWidgetArea, leftPanel);
    leftPanel->setFeatures(QDockWidget::NoDockWidgetFeatures);

    auto label = new QLabel(leftPanel);
}

void MainWindow::addHumanButton()
{

}
