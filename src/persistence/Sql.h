#pragma once

#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>
#include <stdexcept>

namespace gymtrack::persistence {

inline QSqlQuery sql(const QSqlDatabase &db, const QString &statement,
                     const QVariantList &values = {})
{
    QSqlQuery query(db);
    if (!query.prepare(statement)) {
        throw std::runtime_error(query.lastError().text().toStdString());
    }
    for (const auto &value : values) {
        query.addBindValue(value);
    }
    if (!query.exec()) {
        throw std::runtime_error(query.lastError().text().toStdString());
    }
    return query;
}

// Toda salida anticipada (incluidas excepciones) deshace la operación completa.
class Transaction
{
public:
    explicit Transaction(QSqlDatabase db) : m_db(db)
    {
        if (!m_db.transaction()) {
            throw std::runtime_error(m_db.lastError().text().toStdString());
        }
    }
    ~Transaction() { if (!m_committed) m_db.rollback(); }
    Transaction(const Transaction &) = delete;
    Transaction &operator=(const Transaction &) = delete;
    void commit()
    {
        if (!m_db.commit()) {
            throw std::runtime_error(m_db.lastError().text().toStdString());
        }
        m_committed = true;
    }
private:
    QSqlDatabase m_db;
    bool m_committed = false;
};

} // namespace gymtrack::persistence
