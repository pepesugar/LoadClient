#include "loadrowsbuilder.h"

#include <QHash>
#include <QSet>

#include <algorithm>
#include <cmath>

namespace {

// Погрешность сравнения часов: ниже неё значение считается нулевым.
constexpr double kHoursEps = 1e-9;

// Остаток часов после вычитания: округление убирает погрешность вещественной арифметики,
// а небольшой или отрицательный остаток считается нулём.
double hoursRemainder(double plan, double taken)
{
    const double value = std::round((plan - taken) * 1e6) / 1e6;
    return value > kHoursEps ? value : 0.0;
}

} // namespace

namespace LoadRowsBuilder {

int absoluteSemester(const LoadRow &row)
{
    if (row.course <= 0 || row.semester <= 0) return row.semester;
    if (row.semester > 2) return row.semester;
    return (row.course - 1) * 2 + row.semester;
}

QList<LoadRow> applyParts(const QList<LoadRow> &baseRows, const QList<LoadRow> &partRows)
{
    // Дубликаты группируем по паре «дисциплина × группа» и упорядочиваем по времени создания.
    using PairKey = QPair<int, int>;
    QHash<PairKey, QList<LoadRow>> partsByPair;
    for (const LoadRow &part : partRows) {
        if (part.partId <= 0) continue;
        partsByPair[PairKey(part.disciplineId, part.groupId)].append(part);
    }
    for (QList<LoadRow> &parts : partsByPair) {
        std::sort(parts.begin(), parts.end(), [](const LoadRow &a, const LoadRow &b) {
            return a.partId < b.partId;
        });
    }

    QList<LoadRow> result;
    QSet<PairKey> emittedPairs; // пары, исходная строка которых уже выведена

    for (LoadRow row : baseRows) {
        const PairKey key(row.disciplineId, row.groupId);
        emittedPairs.insert(key);
        row.isPart = false;
        row.partId = 0;

        const QList<LoadRow> parts = partsByPair.value(key);
        row.hasParts = !parts.isEmpty();
        if (row.hasParts) {
            // Из плановых часов исходной строки вычитаем часы, вынесенные в дубликаты.
            LoadRow taken{};
            for (const LoadRow &part : parts) {
                taken.lectures += part.lectures;
                taken.seminars += part.seminars;
                taken.labs += part.labs;
                taken.tests += part.tests;
                taken.consult += part.consult;
                taken.exam += part.exam;
            }
            row.lectures = hoursRemainder(row.lectures, taken.lectures);
            row.seminars = hoursRemainder(row.seminars, taken.seminars);
            row.labs = hoursRemainder(row.labs, taken.labs);
            row.tests = hoursRemainder(row.tests, taken.tests);
            row.consult = hoursRemainder(row.consult, taken.consult);
            row.exam = hoursRemainder(row.exam, taken.exam);
            row.total = row.lectures + row.seminars + row.labs + row.tests + row.consult + row.exam;
        }
        result.append(row);

        // Дубликаты идут сразу за исходной строкой. Все дубликаты пары — плоский список:
        // дубликат, созданный из другого дубликата, относится к той же паре и встаёт последним.
        // Принадлежность к объединению у дубликата та же, что у его пары.
        for (LoadRow part : parts) {
            part.isPart = true;
            part.hasParts = false;
            part.isBundleSummary = false;
            result.append(part);
        }
    }

    // Дубликат, у которого нет исходной строки, не должен пропадать из таблицы молча.
    for (auto it = partsByPair.cbegin(); it != partsByPair.cend(); ++it) {
        if (emittedPairs.contains(it.key())) continue;
        for (const LoadRow &part : it.value()) {
            LoadRow orphan = part;
            orphan.isPart = true;
            orphan.hasParts = false;
            result.append(orphan);
        }
    }

    return result;
}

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
    summary.partId = 0;
    summary.isPart = false;
    summary.hasParts = false;

    // Часы: каждая уникальная пара (учебный план, дисциплина) учитывается один раз.
    // Семья строки (исходная + её дубликаты) в сумме даёт плановые часы, поэтому по семьям
    // одной пары берём максимум: у обычной строки семья состоит из одной строки,
    // у размноженной полная семья даёт полные часы плана.
    QSet<QPair<int, int>> seenKeys;
    double lectures = 0, seminars = 0, labs = 0, tests = 0, consult = 0, exam = 0, total = 0;
    for (const LoadRow &item : items) {
        const QPair<int, int> key(item.learningPlanId, item.disciplineId);
        if (seenKeys.contains(key)) continue;
        seenKeys.insert(key);

        LoadRow bestFamily{};
        double bestTotal = -1;
        QSet<QPair<int, int>> seenGroups;
        for (const LoadRow &candidate : items) {
            if (candidate.learningPlanId != key.first || candidate.disciplineId != key.second) continue;
            const QPair<int, int> groupKey(candidate.disciplineId, candidate.groupId);
            if (seenGroups.contains(groupKey)) continue;
            seenGroups.insert(groupKey);

            // Сумма всех строк семьи: исходной и её дубликатов.
            LoadRow family{};
            for (const LoadRow &row : items) {
                if (row.learningPlanId != key.first || row.disciplineId != key.second) continue;
                if (row.disciplineId != groupKey.first || row.groupId != groupKey.second) continue;
                family.lectures += row.lectures;
                family.seminars += row.seminars;
                family.labs += row.labs;
                family.tests += row.tests;
                family.consult += row.consult;
                family.exam += row.exam;
                family.total += row.total;
            }
            if (family.total > bestTotal) {
                bestTotal = family.total;
                bestFamily = family;
            }
        }

        lectures += bestFamily.lectures;
        seminars += bestFamily.seminars;
        labs += bestFamily.labs;
        tests += bestFamily.tests;
        consult += bestFamily.consult;
        exam += bestFamily.exam;
        total += bestFamily.total;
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

        // Объединение «осиротело» (меньше двух строк) — показываем все его строки обычными.
        if (items.size() < 2) {
            for (LoadRow plain : items) {
                plain.bundleId = 0;
                plain.isBundleSummary = false;
                plain.isBundleExpanded = false;
                result.append(plain);
            }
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
