#include "test_load_rows_builder.h"
#include "testutil.h"

#include "loadrowsbuilder.h"

#include <QList>

namespace {

// Конструктор тестовой базовой строки: пара (дисциплина, группа) с часами и планом.
LoadRow baseRow(int bundleId, bool expanded, int planId, int discId, int groupId,
                double lectures, double total, int lecturerId, const QString &fio)
{
    LoadRow row;
    row.disciplineId = discId;
    row.groupId = groupId;
    row.hoursId = 0;
    row.learningPlanId = planId;
    row.bundleId = bundleId;
    row.isBundleSummary = false;
    row.isBundleExpanded = expanded;
    row.disciplineName = QString("Дисциплина %1").arg(discId);
    row.institute = "Институт";
    row.course = 1;
    row.semester = 1;
    row.groupName = QString("Группа %1").arg(groupId);
    row.lectures = lectures;
    row.seminars = 0;
    row.labs = 0;
    row.tests = 0;
    row.consult = 0;
    row.exam = 0;
    row.total = total;
    row.lecturerId = lecturerId;
    row.lecturerName = fio;
    return row;
}

} // namespace

void runLoadRowsBuilderTests()
{
    // 1. Часы сводной строки считаются по уникальным парам (план, дисциплина):
    //    при231 и при232 (план 1, одна дисциплина) + ивт231 (план 2, другая дисциплина).
    QList<LoadRow> items;
    items.append(baseRow(1, false, 1, 10, 101, 2.0, 3.0, 5, "Иванов И. И."));
    items.append(baseRow(1, false, 1, 10, 102, 2.0, 3.0, 5, "Иванов И. И."));
    items.append(baseRow(1, false, 2, 20, 103, 4.0, 6.0, 5, "Иванов И. И."));

    LoadRow summary = LoadRowsBuilder::makeBundleSummary(items, false);
    check(summary.isBundleSummary, "сводная строка помечена как агрегатор");
    check(summary.bundleId == 1, "агрегатор сохраняет идентификатор объединения");
    check(!summary.isBundleExpanded, "свёрнутое объединение помечено флагом");
    check(summary.groupName.contains("3"), "в названии агрегатора число строк объединения");
    check(summary.lectures == 6.0, "лекции: план1 учитывается один раз (2) + план2 (4)");
    check(summary.total == 9.0, "всего: план1 учитывается один раз (3) + план2 (6)");

    // 2. Две дисциплины одного плана в объединении: каждая дисциплина учитывается отдельно.
    QList<LoadRow> twoDiscs;
    twoDiscs.append(baseRow(2, false, 1, 10, 101, 2.0, 3.0, 5, "Иванов И. И."));
    twoDiscs.append(baseRow(2, false, 1, 20, 101, 5.0, 7.0, 5, "Иванов И. И."));
    LoadRow summary2 = LoadRowsBuilder::makeBundleSummary(twoDiscs, false);
    check(summary2.lectures == 7.0, "лекции двух дисциплин одного плана складываются");
    check(summary2.total == 10.0, "всего двух дисциплин одного плана складывается");

    // 3. Преподаватели: общий — показываем; разные — «разные».
    QList<LoadRow> mixed;
    mixed.append(baseRow(3, false, 1, 10, 101, 1.0, 1.0, 5, "Иванов И. И."));
    mixed.append(baseRow(3, false, 2, 20, 102, 1.0, 1.0, 8, "Петров П. П."));
    LoadRow summary3 = LoadRowsBuilder::makeBundleSummary(mixed, false);
    check(summary3.lecturerId == 0, "у агрегатора с разными преподавателями идентификатор пуст");
    check(summary3.lecturerName == "разные", "разные преподаватели отображаются как «разные»");

    // 4. buildDisplayRows: свёрнутое объединение — одна строка-агрегатор.
    QList<LoadRow> collapsed;
    collapsed.append(baseRow(0, false, 1, 1, 1, 1.0, 1.0, 5, "А"));
    collapsed.append(baseRow(1, false, 1, 10, 101, 2.0, 3.0, 5, "Иванов И. И."));
    collapsed.append(baseRow(1, false, 2, 20, 103, 4.0, 6.0, 5, "Иванов И. И."));
    collapsed.append(baseRow(0, false, 1, 2, 2, 1.0, 1.0, 5, "А"));
    QList<LoadRow> display = LoadRowsBuilder::buildDisplayRows(collapsed);
    check(display.size() == 3, "свёрнутое объединение даёт одну строку вместо двух");
    check(display[1].isBundleSummary && display[1].bundleId == 1, "средняя строка — агрегатор объединения");
    check(display[0].bundleId == 0 && display[2].bundleId == 0, "обычные строки не затронуты");

    // 5. buildDisplayRows: развёрнутое объединение — агрегатор, затем исходные строки.
    QList<LoadRow> expandedRows;
    expandedRows.append(baseRow(1, true, 1, 10, 101, 2.0, 3.0, 5, "Иванов И. И."));
    expandedRows.append(baseRow(1, true, 2, 20, 103, 4.0, 6.0, 5, "Иванов И. И."));
    display = LoadRowsBuilder::buildDisplayRows(expandedRows);
    check(display.size() == 3, "развёрнутое объединение даёт агрегатор и исходные строки");
    check(display[0].isBundleSummary && display[0].isBundleExpanded, "первая строка — развёрнутый агрегатор");
    check(!display[1].isBundleSummary && display[1].bundleId == 1, "исходные строки идут после агрегатора");
    check(display[1].groupId == 101 && display[2].groupId == 103, "исходные строки сохраняют порядок");

    // 6. «Осиротевшее» объединение (меньше двух строк) показывается как обычная строка.
    QList<LoadRow> orphan;
    orphan.append(baseRow(7, false, 1, 10, 101, 2.0, 3.0, 5, "Иванов И. И."));
    display = LoadRowsBuilder::buildDisplayRows(orphan);
    check(display.size() == 1, "осиротевшее объединение даёт одну строку");
    check(display[0].bundleId == 0 && !display[0].isBundleSummary,
          "осиротевшее объединение отображается как обычная строка");
}
