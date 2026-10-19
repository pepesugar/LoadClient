#include "loaddistributormodel.h"
#include <QFont>
#include <QBrush>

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
            case 0: return row.disciplineName;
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
    // Слитая строка потока выделяется полужирным шрифтом, строка-подлекция —
    // лёгким оттенком фона; обе получают подсказку о составе потока.
    if (row.streamId > 0 && role == Qt::FontRole && !row.isExpanded) {
        QFont font;
        font.setBold(true);
        return font;
    }
    if (row.streamId > 0 && role == Qt::BackgroundRole) {
        return QBrush(row.isExpanded ? QColor(0xEF, 0xF4, 0xFF) : QColor(0xDC, 0xE9, 0xFB));
    }
    if (row.streamId > 0 && role == Qt::ToolTipRole) {
        return row.isExpanded
            ? QString("Подлекция потока: дисциплина и преподаватель общие на весь поток.")
            : QString("Лекционный поток. Группы: %1").arg(row.groupName);
    }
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
        "SELECT 0 AS stream_id, 0 AS is_expanded, 0 AS stream_group_count, "
        "d.discipline_id, d.discipline_name, dep.institute, d.course, d.semester, "
        "g.group_id, g.name as group_name, h.hours_id, h.lectures, h.seminars, h.labs, h.tests, h.consult, h.exam, "
        "(h.lectures + h.seminars + h.labs + h.tests + h.consult + h.exam) as total_hours, "
        "l.lecturer_id, u.surname || ' ' || u.name || ' ' || IFNULL(u.third_name, '') as lecturer_fio "
        "FROM DISCIPLINE d "
        "JOIN \"GROUP\" g ON d.learning_plan = g.learning_plan_id "
        "JOIN HOURS h ON d.hours = h.hours_id "
        "JOIN LEARNING_PLAN lp ON d.learning_plan = lp.lp_id "
        "JOIN SPECIALISATION s ON lp.specialisation = s.specialisation_id "
        "LEFT JOIN LOAD l ON l.discipline_id = d.discipline_id AND l.group_id = g.group_id "
        "LEFT JOIN LECTURER lec ON l.lecturer_id = lec.lecturer_id "
        "LEFT JOIN USER u ON lec.user_id = u.user_id "
        "LEFT JOIN DEPARTMENT dep ON lec.department_id = dep.department_id "
        "WHERE NOT EXISTS ("
        "SELECT 1 FROM LOAD_STREAM_GROUP lsg "
        "JOIN LOAD_STREAM_DISCIPLINE lsd ON lsd.stream_id = lsg.stream_id "
        "WHERE lsg.group_id = g.group_id AND lsd.discipline_id = d.discipline_id) "
        "GROUP BY d.discipline_id, g.group_id "
        // Слитый поток (is_expanded = 0): одна строка на поток и дисциплину,
        // все группы перечисляются в колонке «Группа» через запятую.
        "UNION ALL "
        "SELECT ls.stream_id, ls.is_expanded, COUNT(DISTINCT g.group_id) AS stream_group_count, "
        "d.discipline_id, "
        "CASE WHEN ls.name <> '' THEN ls.name || ' / ' || d.discipline_name ELSE d.discipline_name END, "
        "dep.institute, d.course, d.semester, "
        "0 AS group_id, GROUP_CONCAT(g.name, ', ') AS group_name, h.hours_id, "
        "(h.lectures * COUNT(DISTINCT g.group_id)) AS lectures, "
        "0 AS seminars, 0 AS labs, 0 AS tests, 0 AS consult, 0 AS exam, "
        "(h.lectures * COUNT(DISTINCT g.group_id)) AS total_hours, "
        "ls.lecturer_id, u.surname || ' ' || u.name || ' ' || IFNULL(u.third_name, '') "
        "FROM LOAD_STREAM ls "
        "JOIN LOAD_STREAM_GROUP lsg ON lsg.stream_id = ls.stream_id "
        "JOIN \"GROUP\" g ON g.group_id = lsg.group_id "
        "JOIN LOAD_STREAM_DISCIPLINE lsd ON lsd.stream_id = ls.stream_id "
        "JOIN DISCIPLINE d ON d.discipline_id = lsd.discipline_id "
        "JOIN HOURS h ON d.hours = h.hours_id "
        "LEFT JOIN DEPARTMENT dep ON d.department_id = dep.department_id "
        "LEFT JOIN LECTURER lec ON lec.lecturer_id = ls.lecturer_id "
        "LEFT JOIN USER u ON u.user_id = lec.user_id "
        "WHERE ls.is_expanded = 0 "
        "GROUP BY ls.stream_id, d.discipline_id "
        // Размноженный поток (is_expanded = 1): отдельная строка-подлекция на каждую
        // группу потока с полными лекционными часами дисциплины у каждой группы.
        "UNION ALL "
        "SELECT ls.stream_id, ls.is_expanded, "
        "(SELECT COUNT(DISTINCT g2.group_id) FROM LOAD_STREAM_GROUP g2 "
        "WHERE g2.stream_id = ls.stream_id) AS stream_group_count, "
        "d.discipline_id, "
        "CASE WHEN ls.name <> '' THEN ls.name || ' / ' || d.discipline_name ELSE d.discipline_name END, "
        "dep.institute, d.course, d.semester, "
        "g.group_id, g.name AS group_name, h.hours_id, "
        "h.lectures AS lectures, "
        "0 AS seminars, 0 AS labs, 0 AS tests, 0 AS consult, 0 AS exam, "
        "h.lectures AS total_hours, "
        "ls.lecturer_id, u.surname || ' ' || u.name || ' ' || IFNULL(u.third_name, '') "
        "FROM LOAD_STREAM ls "
        "JOIN LOAD_STREAM_GROUP lsg ON lsg.stream_id = ls.stream_id "
        "JOIN \"GROUP\" g ON g.group_id = lsg.group_id "
        "JOIN LOAD_STREAM_DISCIPLINE lsd ON lsd.stream_id = ls.stream_id "
        "JOIN DISCIPLINE d ON d.discipline_id = lsd.discipline_id "
        "JOIN HOURS h ON d.hours = h.hours_id "
        "LEFT JOIN DEPARTMENT dep ON d.department_id = dep.department_id "
        "LEFT JOIN LECTURER lec ON lec.lecturer_id = ls.lecturer_id "
        "LEFT JOIN USER u ON u.user_id = lec.user_id "
        "WHERE ls.is_expanded = 1 "
        "GROUP BY ls.stream_id, d.discipline_id, g.group_id";

    auto results = m_db->execute(query);

    for (const auto& res : results) {
        LoadRow row;
        row.streamId = res["stream_id"].toInt();
        row.isExpanded = res["is_expanded"].toInt() == 1;
        row.streamGroupCount = res["stream_group_count"].toInt();
        row.disciplineId = res["discipline_id"].toInt();
        row.groupId = res["group_id"].toInt();
        row.hoursId = res["hours_id"].toInt();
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

    endResetModel();
}
