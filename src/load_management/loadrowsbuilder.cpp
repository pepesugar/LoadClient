#include "loadrowsbuilder.h"

#include <QHash>
#include <QSet>

namespace LoadRowsBuilder {

LoadRow makeBundleSummary(const QList<LoadRow> &items, bool expanded)
{
    LoadRow summary;
    if (items.isEmpty()) return summary;

    // Базовые поля берём из первой строки (курс и семестр у всех строк объединения совпадают).
    const LoadRow &first = items.first();
    summary.disciplineName = first.disciplineName;
    summary.institute = first.institute;
    summary.course = first.course;
    summary.semester = first.semester;
    summary.groupName = QString("Объединение (%1)").arg(items.size());
    summary.bundleId = first.bundleId;
    summary.isBundleSummary = true;
    summary.isBundleExpanded = expanded;
    summary.hoursId = 0;
    summary.learningPlanId = 0;

    // Часы: сумма по уникальным парам (учебный план, дисциплина).
    QSet<QPair<int, int>> seen;
    double lectures = 0, seminars = 0, labs = 0, tests = 0, consult = 0, exam = 0, total = 0;
    for (const LoadRow &item : items) {
        QPair<int, int> key(item.learningPlanId, item.disciplineId);
        if (seen.contains(key)) continue;
        seen.insert(key);
        lectures += item.lectures;
        seminars += item.seminars;
        labs += item.labs;
        tests += item.tests;
        consult += item.consult;
        exam += item.exam;
        total += item.total;
    }
    summary.lectures = lectures;
    summary.seminars = seminars;
    summary.labs = labs;
    summary.tests = tests;
    summary.consult = consult;
    summary.exam = exam;
    summary.total = total;

    // Преподаватель: если у всех строк общий — показываем его, иначе помечаем как разные.
    bool sameLecturer = true;
    for (const LoadRow &item : items) {
        if (item.lecturerId != first.lecturerId) {
            sameLecturer = false;
            break;
        }
    }
    if (sameLecturer) {
        summary.lecturerId = first.lecturerId;
        summary.lecturerName = first.lecturerName;
    } else {
        summary.lecturerId = 0;
        summary.lecturerName = QString("разные");
    }

    return summary;
}

QList<LoadRow> buildDisplayRows(const QList<LoadRow> &baseRows)
{
    // Собираем элементы каждого объединения, сохраняя порядок следования.
    QHash<int, QList<LoadRow>> bundles;
    for (const LoadRow &row : baseRows) {
        if (row.bundleId != 0) bundles[row.bundleId].append(row);
    }

    QList<LoadRow> result;
    QSet<int> emittedBundles; // объединения, уже выведенные в результат

    // Однопроходная сборка: агрегатор занимает место первой строки объединения.
    for (const LoadRow &row : baseRows) {
        if (row.bundleId == 0) {
            result.append(row);
            continue;
        }
        if (emittedBundles.contains(row.bundleId)) continue;

        emittedBundles.insert(row.bundleId);
        const QList<LoadRow> items = bundles.value(row.bundleId);

        // Объединение «осиротело» (меньше двух строк) — показываем как обычную строку.
        if (items.size() < 2) {
            LoadRow plain = row;
            plain.bundleId = 0;
            plain.isBundleSummary = false;
            plain.isBundleExpanded = false;
            result.append(plain);
            continue;
        }

        const bool expanded = items.first().isBundleExpanded;
        result.append(makeBundleSummary(items, expanded));
        if (expanded) {
            result.append(items);
        }
    }

    return result;
}

} // namespace LoadRowsBuilder
