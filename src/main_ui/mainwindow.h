#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QWidget>
#include <QPushButton>
#include <QTableWidget>
#include <QBoxLayout>
#include <QMenuBar>
#include <QMdiArea>
#include <QDockWidget>
#include <QMainWindow>
#include <QLabel>
#include "basedictionary.h"
#include "loaddistributor.h"

// Главный оконный контейнер приложения: меню, MDI-вкладки и панель команд активного справочника.
class MainWindow : public QMainWindow
{
    Q_OBJECT

private:
    QMdiArea* tabs;
    QDockWidget* leftPanel;
    QWidget* sidePanelContainer;
    QVBoxLayout* sidePanelLayout;
    static MainWindow* m_instance;

protected:
    void changeEvent(QEvent* event) override;

public:
    static MainWindow* instance() { return m_instance; }
    void updateSidePanel(QWidget* widget);

    template <typename T>
    void dictButton(QString windowName)
    {
        // Защита от многократного открытия идентичных вкладок
        const QList<QMdiSubWindow *> subWindows = tabs->subWindowList();
        for (QMdiSubWindow *sub : subWindows) {
            if (sub->windowTitle() == windowName) {
                tabs->setActiveSubWindow(sub); // Делаем существующее окно активным
                return;
            }
        }

        QMdiSubWindow* sub = new T(windowName);

        tabs->addSubWindow(sub);
        sub->setAttribute(Qt::WA_DeleteOnClose);
        sub->show();
    }

private slots:
    void addHumanButton();  // Добавление физлица
    void setTabbedView();
    void setSubWindowView();
    void cascadeWindows();
    void tileWindows();

public slots:

public:
    MainWindow(QWidget* parent = nullptr);

};

#endif // MAINWINDOW_H
