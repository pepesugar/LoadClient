#include "loaddistributormodel.h"
#include "loadrowsbuilder.h"

#include <QBrush>
#include <QColor>
#include <QFont>
#include <QGuiApplication>
#include <QPainter>
#include <QPixmap>
#include <QStyleHints>

namespace {

// Значок разделённой пары: квадрат с закрашенной половиной.
// У исходной строки закрашена левая половина, у дубликата — правая.
QPixmap splitMarker(bool sourceRow)
{
    constexpr int size = 12;
    QPixmap pixmap(size, size);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    // Цвет подстраивается под тему, чтобы значок был виден и на светлом, и на тёмном фоне.
    const bool dark = QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark;
    const QColor color = dark ? QColor(0xE6EDF7) : QColor(0x1B2A4A);
    painter.setPen(QPen(color, 1.2));
    painter.drawRect(QRectF(1.5, 1.5, size - 3, size - 3));

    constexpr double half = (size - 5) / 2.0;
    const QRectF filled = sourceRow
        ? QRectF(2.5, 2.5, half, size - 5)
        : QRectF(2.5 + half, 2.5, half, size - 5);
    painter.fillRect(filled, color);
    return pixmap;
}

} // namespace

// Инициализируем подключение к БД и русские заголовки колонок модели.
LoadDistributorModel::LoadDistributorModel(QObject *parent)
    : QAbstractTableModel(parent)
{
    m_db = DbConnector::instance();
    m_headers << "Дисциплина" << "Институт" << "Курс" << "Семестр" << "Группа"
              << "Лекции" << "Практики" << "Лабораторные" << "Конс" << "Экз" << "Всего" << "Преподаватель";
}

int LoadDistributorModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid()) return 0;
    return m_data.size();
}

int LoadDistributorModel::columnCount(const QModelIndex &parent) const
{
    if (parent.isValid()) return 0;
    return m_headers.size();
}

QVariant LoadDistributorModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (role != Qt::DisplayRole) return QVariant();
    if (orientation == Qt::Horizontal) return m_headers.value(section);
    return section + 1;
}

QVariant LoadDistributorModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid()) return QVariant();
    if (index.row() >= m_data.size()) return QVariant();

    const LoadRow &row = m_data.at(index.row());

    if (role == Qt::DisplayRole) {
        switch (index.column()) {
            case 0:
                // Строка-агрегатор помечается стрелкой раскрытия объединения.
                if (row.isBundleSummary)
                    return (row.isBundleExpanded ? "▾ " : "▸ ") + row.disciplineName;
                return row.disciplineName;
            case 1: return row.institute;
            case 2: return row.course;
            case 3: return row.semester;
            case 4: return row.groupName;
            case 5: return row.lectures > 0 ? QVariant(row.lectures) : QVariant("");
            case 6: return row.seminars > 0 ? QVariant(row.seminars) : QVariant("");
            case 7: return row.labs > 0 ? QVariant(row.labs) : QVariant("");
            case 8: return row.consult > 0 ? QVariant(row.consult) : QVariant("");
            case 9: return row.exam > 0 ? QVariant(row.exam) : QVariant("");
            case 10: return row.total > 0 ? QVariant(row.total) : QVariant("");
            case 11: return row.lecturerName.isEmpty() ? "—" : row.lecturerName;
        }
    }
    if (role == Qt::FontRole) {
        // Объединённая строка выделяется полужирным шрифтом.
        if (row.isBundleSummary) {
            QFont bold;
            bold.setBold(true);
            return bold;
        }
        return QVariant();
    }
    if (role == Qt::BackgroundRole || role == Qt::ForegroundRole) {
        // Цветовой код объединения: агрегатор заметно выделен, его строки — оттенком светлее.
        // Фон фиксированный светлый, поэтому тексту задаём тёмный цвет явно —
        // иначе в тёмной теме белый текст палитры на светлом фоне не читается.
        QColor background;
        if (row.isBundleSummary)
            background = QColor(row.isBundleExpanded ? 0xEFF4FF : 0xDCE9FB);
        else if (row.bundleId != 0)
            background = QColor(0xF3F7FE);
        else
            return QVariant();

        if (role == Qt::BackgroundRole)
            return background;
        return QColor(0x1B2A4A);
    }
    if (role == Qt::DecorationRole && index.column() == 0) {
        // Значок неполноты: у разделённой исходной строки и у её дубликатов.
        if (row.hasParts) return splitMarker(true);
        if (row.isPart) return splitMarker(false);
        return QVariant();
    }
    if (role == Qt::ToolTipRole && index.column() == 0) {
        if (row.isBundleSummary) {
            return "Объединённая строка: часы просуммированы по учебным планам.\n"
                   "Клик по стрелке — развернуть/свернуть, «Разъединить» — отменить объединение.";
        }
        if (row.bundleId != 0)
            return QString("Часть объединённой строки «%1».").arg(row.disciplineName);
        if (row.hasParts)
            return "Строка разделена: часть часов вынесена в дубликаты под ней.\n"
                   "Клик по значку — переход к первому дубликату.";
        if (row.isPart)
            return "Дубликат строки: вынесенные часы. «Удалить» вернёт их исходной строке.\n"
                   "Клик по значку — переход к исходной строке.";
        return QVariant();
    }
    // Пользовательские роли — идентификация объединения для прокси и команд окна.
    if (role == BundleIdRole) return row.bundleId;
    if (role == BundleSummaryRole) return row.isBundleSummary;
    if (role == BundleExpandedRole) return row.isBundleExpanded;
    return QVariant();
}

Qt::ItemFlags LoadDistributorModel::flags(const QModelIndex &index) const
{
    if (!index.isValid()) return Qt::NoItemFlags;
    return Qt::ItemIsEnabled | Qt::ItemIsSelectable;
}

bool LoadDistributorModel::setData(const QModelIndex &index, const QVariant &value, int role)
{
    Q_UNUSED(index);
    Q_UNUSED(value);
    Q_UNUSED(role);
    return false;
}

void LoadDistributorModel::refresh()
{
    beginResetModel();
    m_data.clear();

    QString query =
        "SELECT d.discipline_id, d.discipline_name, dep.institute, d.course, d.semester, "
        "g.group_id, g.name as group_name, h.hours_id, h.lectures, h.seminars, h.labs, h.tests, h.consult, h.exam, "
        "(h.lectures + h.seminars + h.labs + h.tests + h.consult + h.exam) as total_hours, "
        "l.lecturer_id, u.surname || ' ' || u.name || ' ' || IFNULL(u.third_name, '') as lecturer_fio, "
        "lp.lp_id as learning_plan_id, "
        "IFNULL(b.bundle_id, 0) as bundle_id, IFNULL(b.is_expanded, 0) as bundle_expanded "
        "FROM DISCIPLINE d "
        "JOIN \"GROUP\" g ON d.learning_plan = g.learning_plan_id "
        "JOIN HOURS h ON d.hours = h.hours_id "
        "JOIN LEARNING_PLAN lp ON d.learning_plan = lp.lp_id "
        "JOIN SPECIALISATION s ON lp.specialisation = s.specialisation_id "
        "LEFT JOIN LOAD l ON l.discipline_id = d.discipline_id AND l.group_id = g.group_id AND l.part_id IS NULL "
        "LEFT JOIN LECTURER lec ON l.lecturer_id = lec.lecturer_id "
        "LEFT JOIN USER u ON lec.user_id = u.user_id "
        "LEFT JOIN DEPARTMENT dep ON lec.department_id = dep.department_id "
        "LEFT JOIN LOAD_BUNDLE_ITEM bi ON bi.discipline_id = d.discipline_id AND bi.group_id = g.group_id AND bi.part_id IS NULL "
        "LEFT JOIN LOAD_BUNDLE b ON b.bundle_id = bi.bundle_id "
        "GROUP BY d.discipline_id, g.group_id";

    auto results = m_db->execute(query);

    for (const auto& res : results) {
        LoadRow row;
        row.disciplineId = res["discipline_id"].toInt();
        row.groupId = res["group_id"].toInt();
        row.hoursId = res["hours_id"].toInt();
        row.learningPlanId = res["learning_plan_id"].toInt();
        row.bundleId = res["bundle_id"].toInt();
        row.isBundleSummary = false;
        row.isBundleExpanded = res["bundle_expanded"].toInt() != 0;
        row.partId = 0;
        row.isPart = false;
        row.hasParts = false;
        row.disciplineName = res["discipline_name"].toString();
        row.institute = res["institute"].toString();
        row.course = res["course"].toInt();
        row.semester = res["semester"].toInt();
        row.groupName = res["group_name"].toString();
        row.lectures = res["lectures"].toDouble();
        row.seminars = res["seminars"].toDouble();
        row.labs = res["labs"].toDouble();
        row.tests = res["tests"].toDouble();
        row.consult = res["consult"].toDouble();
        row.exam = res["exam"].toDouble();
        row.total = res["total_hours"].toDouble();
        row.lecturerId = res["lecturer_id"].toInt();
        row.lecturerName = res["lecturer_fio"].toString().trimmed();
        m_data.append(row);
    }

    // Строки-дубликаты, созданные операцией «Размножить»: их часы вынесены из исходной строки.
    QString partsQuery =
        "SELECT p.part_id, p.discipline_id, d.discipline_name, dep.institute, d.course, d.semester, "
        "p.group_id, g.name as group_name, h.hours_id, h.lectures, h.seminars, h.labs, h.tests, h.consult, h.exam, "
        "(h.lectures + h.seminars + h.labs + h.tests + h.consult + h.exam) as total_hours, "
        "l.lecturer_id, u.surname || ' ' || u.name || ' ' || IFNULL(u.third_name, '') as lecturer_fio, "
        "lp.lp_id as learning_plan_id, "
        "IFNULL(b.bundle_id, 0) as bundle_id, IFNULL(b.is_expanded, 0) as bundle_expanded "
        "FROM LOAD_PART p "
        "JOIN DISCIPLINE d ON d.discipline_id = p.discipline_id "
        "JOIN \"GROUP\" g ON g.group_id = p.group_id "
        "JOIN HOURS h ON p.hours_id = h.hours_id "
        "JOIN LEARNING_PLAN lp ON d.learning_plan = lp.lp_id "
        "LEFT JOIN LOAD l ON l.discipline_id = p.discipline_id AND l.group_id = p.group_id AND l.part_id = p.part_id "
        "LEFT JOIN LECTURER lec ON l.lecturer_id = lec.lecturer_id "
        "LEFT JOIN USER u ON lec.user_id = u.user_id "
        "LEFT JOIN DEPARTMENT dep ON lec.department_id = dep.department_id "
        "LEFT JOIN LOAD_BUNDLE_ITEM bi ON bi.discipline_id = p.discipline_id AND bi.group_id = p.group_id AND bi.part_id = p.part_id "
        "LEFT JOIN LOAD_BUNDLE b ON b.bundle_id = bi.bundle_id "
        "ORDER BY p.part_id";

    QList<LoadRow> partRows;
    for (const auto& res : m_db->execute(partsQuery)) {
        LoadRow row;
        row.disciplineId = res["discipline_id"].toInt();
        row.groupId = res["group_id"].toInt();
        row.hoursId = res["hours_id"].toInt();
        row.learningPlanId = res["learning_plan_id"].toInt();
        row.bundleId = res["bundle_id"].toInt();
        row.isBundleSummary = false;
        row.isBundleExpanded = res["bundle_expanded"].toInt() != 0;
        row.partId = res["part_id"].toInt();
        row.isPart = true;
        row.hasParts = false;
        row.disciplineName = res["discipline_name"].toString();
        row.institute = res["institute"].toString();
        row.course = res["course"].toInt();
        row.semester = res["semester"].toInt();
        row.groupName = res["group_name"].toString();
        row.lectures = res["lectures"].toDouble();
        row.seminars = res["seminars"].toDouble();
        row.labs = res["labs"].toDouble();
        row.tests = res["tests"].toDouble();
        row.consult = res["consult"].toDouble();
        row.exam = res["exam"].toDouble();
        row.total = res["total_hours"].toDouble();
        row.lecturerId = res["lecturer_id"].toInt();
        row.lecturerName = res["lecturer_fio"].toString().trimmed();
        partRows.append(row);
    }

    // Перестраиваем отображение: дубликаты встают под исходными строками с пересчётом часов,
    // свёрнутые объединения — одной сводной строкой, развёрнутые — агрегатором с исходными строками.
    m_data = LoadRowsBuilder::applyParts(m_data, partRows);
    m_data = LoadRowsBuilder::buildDisplayRows(m_data);

    endResetModel();
}
