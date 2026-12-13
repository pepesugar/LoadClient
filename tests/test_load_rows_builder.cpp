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
    row.partId = 0;
    row.isPart = false;
    row.hasParts = false;
    return row;
}

// Строка-дубликат, созданная операцией «Размножить»: вынесенные часы пары (дисциплина, группа).
LoadRow partRow(int partId, int discId, int groupId, double lectures, double labs, double total,
                int lecturerId, const QString &fio)
{
    LoadRow row = baseRow(0, false, 1, discId, groupId, lectures, total, lecturerId, fio);
    row.labs = labs;
    row.partId = partId;
    row.isPart = true;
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

    // 7. applyParts: часы дубликата вычитаются из исходной строки, дубликат идёт следом.
    //    План: лекции 36, лабораторные 18 (всего 54); в дубликат вынесены лабораторные 18.
    QList<LoadRow> base;
    base.append(baseRow(0, false, 1, 10, 101, 36.0, 36.0, 5, "Иванов И. И."));
    base.last().labs = 18.0;
    base.last().total = 54.0;
    QList<LoadRow> parts;
    parts.append(partRow(1, 10, 101, 0.0, 18.0, 18.0, 0, ""));
    QList<LoadRow> rows = LoadRowsBuilder::applyParts(base, parts);
    check(rows.size() == 2, "дубликат добавляет одну строку к исходной");
    check(rows[0].hasParts && !rows[0].isPart && rows[0].partId == 0, "исходная строка помечена как разделённая");
    check(rows[0].lectures == 36.0, "лекции исходной строки не изменились");
    check(rows[0].labs == 0.0, "лабораторные исходной строки вынесены в дубликат");
    check(rows[0].total == 36.0, "всего исходной строки пересчитано");
    check(rows[1].isPart && rows[1].partId == 1 && !rows[1].hasParts, "дубликат помечен и идентифицирован");
    check(rows[1].labs == 18.0 && rows[1].total == 18.0, "часы дубликата равны вынесенным");

    // 8. applyParts: несколько дубликатов упорядочиваются по созданию, часы исходной — план минус сумма.
    parts.clear();
    parts.append(partRow(3, 10, 101, 10.0, 0.0, 10.0, 7, "Сидоров С. С."));
    parts.append(partRow(1, 10, 101, 18.0, 0.0, 18.0, 6, "Петров П. П."));
    rows = LoadRowsBuilder::applyParts(base, parts);
    check(rows.size() == 3, "два дубликата дают три строки");
    check(rows[1].partId == 1 && rows[2].partId == 3, "дубликаты идут в порядке создания");
    check(rows[0].lectures == 8.0, "лекции исходной строки: 36 − 18 − 10");
    check(rows[0].labs == 18.0 && rows[0].total == 26.0, "лабораторные остались в исходной строке");

    // 9. applyParts: погрешность вычитания не даёт отрицательных и «хвостатых» часов.
    QList<LoadRow> fractional;
    fractional.append(baseRow(0, false, 1, 11, 102, 10.1, 10.1, 0, ""));
    QList<LoadRow> fractionalParts;
    fractionalParts.append(partRow(1, 11, 102, 3.3, 0.0, 3.3, 0, ""));
    fractionalParts.append(partRow(2, 11, 102, 6.8, 0.0, 6.8, 0, ""));
    rows = LoadRowsBuilder::applyParts(fractional, fractionalParts);
    check(rows[0].lectures == 0.0, "10.1 − 3.3 − 6.8 даёт ровно ноль");
    check(rows[0].total == 0.0, "всего исходной строки обнуляется вместе с часами");

    // 10. applyParts: без дубликатов строки не меняются.
    fractionalParts.clear();
    rows = LoadRowsBuilder::applyParts(base, fractionalParts);
    check(rows.size() == 1 && !rows[0].hasParts && !rows[0].isPart, "без дубликатов строка остаётся обычной");
    check(rows[0].labs == 18.0 && rows[0].total == 54.0, "без дубликатов часы не меняются");

    // 11. applyParts: дубликат без исходной строки не пропадает, а встаёт в конец списка.
    parts.clear();
    parts.append(partRow(5, 99, 999, 4.0, 0.0, 4.0, 0, ""));
    rows = LoadRowsBuilder::applyParts(base, parts);
    check(rows.size() == 2 && rows[1].partId == 5 && rows[1].isPart, "дубликат без исходной строки добавлен в конец");
    check(!rows[0].hasParts && rows[0].total == 54.0, "чужой дубликат не влияет на другие строки");

    // 12. Часы объединения с размноженной парой: семья учитывается целиком, план — один раз.
    //     Пара (план 1, дисциплина 10): исходная 18 + дубликат 18 = полные 36; вторая пара — 4.
    QList<LoadRow> splitBundle;
    LoadRow splitSource = baseRow(1, false, 1, 10, 101, 18.0, 18.0, 5, "Иванов И. И.");
    splitSource.hasParts = true;
    splitBundle.append(splitSource);
    LoadRow splitPart = partRow(1, 10, 101, 18.0, 0.0, 18.0, 8, "Петров П. П.");
    splitPart.bundleId = 1;
    splitBundle.append(splitPart);
    splitBundle.append(baseRow(1, false, 2, 20, 103, 4.0, 4.0, 5, "Иванов И. И."));
    LoadRow splitSummary = LoadRowsBuilder::makeBundleSummary(splitBundle, false);
    check(splitSummary.lectures == 40.0, "часы объединения с размноженной парой: полная семья + вторая пара");

    // 13. Объединение исходной строки и её дубликата (две строки одной пары) — валидное объединение.
    QList<LoadRow> orphanFamily;
    orphanFamily.append(baseRow(7, false, 1, 10, 101, 18.0, 18.0, 5, "А"));
    LoadRow orphanPart = partRow(1, 10, 101, 18.0, 0.0, 18.0, 8, "Б");
    orphanPart.bundleId = 7;
    orphanFamily.append(orphanPart);
    display = LoadRowsBuilder::buildDisplayRows(orphanFamily);
    check(display.size() == 1, "объединение исходной строки и дубликата свёрнуто в одну строку");
    check(display[0].isBundleSummary && display[0].bundleId == 7,
          "объединение из двух строк одной пары отображается агрегатором");

    // 14. applyParts: дубликат наследует объединение своей пары.
    QList<LoadRow> bundleBase;
    bundleBase.append(baseRow(3, false, 1, 12, 105, 20.0, 20.0, 0, ""));
    QList<LoadRow> bundleParts;
    LoadRow bundlePart = partRow(2, 12, 105, 5.0, 0.0, 5.0, 0, "");
    bundlePart.bundleId = 3;
    bundleParts.append(bundlePart);
    rows = LoadRowsBuilder::applyParts(bundleBase, bundleParts);
    check(rows.size() == 2 && rows[1].bundleId == 3, "дубликат наследует объединение пары");
    check(rows[0].bundleId == 3, "исходная строка сохраняет объединение");

    // 15. absoluteSemester: курс и семестр сводятся в сквозной номер семестра.
    LoadRow semesterRow = baseRow(0, false, 1, 1, 1, 0.0, 0.0, 0, "");
    semesterRow.course = 2;
    semesterRow.semester = 1;
    check(LoadRowsBuilder::absoluteSemester(semesterRow) == 3, "2 курс 1 семестр → 3 семестр");
    semesterRow.semester = 2;
    check(LoadRowsBuilder::absoluteSemester(semesterRow) == 4, "2 курс 2 семестр → 4 семестр");
    semesterRow.course = 1;
    semesterRow.semester = 2;
    check(LoadRowsBuilder::absoluteSemester(semesterRow) == 2, "1 курс 2 семестр → 2 семестр");
    semesterRow.course = 2;
    semesterRow.semester = 3;
    check(LoadRowsBuilder::absoluteSemester(semesterRow) == 3, "уже сквозной семестр (3) не пересчитывается");
    semesterRow.course = 0;
    semesterRow.semester = 1;
    check(LoadRowsBuilder::absoluteSemester(semesterRow) == 1, "без курса семестр показывается как есть");
}
