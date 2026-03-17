#include "sqlitemanager.h"
#include <QSqlError>
#include <QDebug>
#include <QDateTime>

SqliteManager::SqliteManager()
{
}

SqliteManager::~SqliteManager()
{
    closeDB();
}

// 单例获取
SqliteManager& SqliteManager::getInstance()
{
    static SqliteManager instance;
    return instance;
}

// 初始化数据库（自动创建表）
bool SqliteManager::initDB(const QString& dbName)
{
    // 1. 判断连接是否已存在
    if (QSqlDatabase::contains(m_connectionName)) {
        m_db = QSqlDatabase::database(m_connectionName);
    }
    else {
        // 2. 创建SQLite连接（Qt自带驱动，无需额外安装）
        m_db = QSqlDatabase::addDatabase("QSQLITE", m_connectionName);
        m_db.setDatabaseName(dbName); // 设置数据库文件名
    }

    // 3. 打开数据库
    if (!m_db.open()) {
        qCritical() << "数据库打开失败：" << m_db.lastError().text();
        return false;
    }

    // 4. 分两次执行SQL（修复：Qt SQLite不支持一次性执行多条语句）
    QSqlQuery query(m_db);

    // 语句1：创建表
    QString createTableSql = R"(
        CREATE TABLE IF NOT EXISTS DeviceInfo (
            id              INTEGER         PRIMARY KEY AUTOINCREMENT,
            device_code     VARCHAR(50)     NOT NULL UNIQUE,
            device_name     VARCHAR(100)    NOT NULL,
            device_type     VARCHAR(50)     NOT NULL,
            status          INTEGER         NOT NULL DEFAULT 0,
            create_time     DATETIME        NOT NULL,
            remark          TEXT            DEFAULT ''
        );
    )";
    if (!query.exec(createTableSql)) {
        qCritical() << "表创建失败：" << query.lastError().text();
        return false;
    }

    // 语句2：创建索引（单独执行，解决报错！）
    QString createIndexSql = R"(
        CREATE INDEX IF NOT EXISTS idx_device_code ON DeviceInfo(device_code);
    )";
    if (!query.exec(createIndexSql)) {
        qCritical() << "索引创建失败：" << query.lastError().text();
        return false;
    }

    qInfo() << "数据库初始化成功！";
    return true;
}
// 关闭数据库
void SqliteManager::closeDB()
{
    if (m_db.isOpen()) {
        m_db.close();
        qInfo() << "数据库已关闭";
    }
}

// 新增设备
bool SqliteManager::addDevice(const QVariantMap& deviceData)
{
    if (!m_db.isOpen()) {
        qCritical() << "数据库未连接！";
        return false;
    }

    QSqlQuery query(m_db);
    // 参数化插入（核心：防SQL注入，工业级标准）
    query.prepare(R"(
        INSERT INTO DeviceInfo (device_code, device_name, device_type, status, create_time, remark)
        VALUES (:code, :name, :type, :status, :time, :remark)
    )");

    // 绑定参数
    query.bindValue(":code", deviceData["device_code"]);
    query.bindValue(":name", deviceData["device_name"]);
    query.bindValue(":type", deviceData["device_type"]);
    query.bindValue(":status", deviceData["status"]);
    query.bindValue(":time", deviceData["create_time"]);
    query.bindValue(":remark", deviceData["remark"]);

    if (!query.exec()) {
        qCritical() << "新增设备失败：" << query.lastError().text();
        return false;
    }

    qInfo() << "新增设备成功！";
    return true;
}

// 按ID删除设备
bool SqliteManager::deleteDeviceById(int id)
{
    if (!m_db.isOpen()) return false;

    QSqlQuery query(m_db);
    query.prepare("DELETE FROM DeviceInfo WHERE id = :id");
    query.bindValue(":id", id);

    if (!query.exec()) {
        qCritical() << "删除设备失败：" << query.lastError().text();
        return false;
    }

    qInfo() << "删除设备成功，ID：" << id;
    return true;
}

// 按设备编码删除
bool SqliteManager::deleteDeviceByCode(const QString& deviceCode)
{
    if (!m_db.isOpen()) return false;

    QSqlQuery query(m_db);
    query.prepare("DELETE FROM DeviceInfo WHERE device_code = :code");
    query.bindValue(":code", deviceCode);

    if (!query.exec()) {
        qCritical() << "删除设备失败：" << query.lastError().text();
        return false;
    }

    qInfo() << "删除设备成功，编码：" << deviceCode;
    return true;
}

// 更新设备信息
bool SqliteManager::updateDevice(int id, const QVariantMap& updateData)
{
    if (!m_db.isOpen()) return false;

    QSqlQuery query(m_db);
    query.prepare(R"(
        UPDATE DeviceInfo
        SET device_name = :name, device_type = :type, status = :status, remark = :remark
        WHERE id = :id
    )");

    query.bindValue(":name", updateData["device_name"]);
    query.bindValue(":type", updateData["device_type"]);
    query.bindValue(":status", updateData["status"]);
    query.bindValue(":remark", updateData["remark"]);
    query.bindValue(":id", id);

    if (!query.exec()) {
        qCritical() << "更新设备失败：" << query.lastError().text();
        return false;
    }

    qInfo() << "更新设备成功，ID：" << id;
    return true;
}

// 按ID查询单条设备
QVariantMap SqliteManager::queryDeviceById(int id)
{
    QVariantMap device;
    if (!m_db.isOpen()) return device;

    QSqlQuery query(m_db);
    query.prepare("SELECT * FROM DeviceInfo WHERE id = :id");
    query.bindValue(":id", id);

    if (query.exec() && query.next()) {
        // 映射字段到Map
        device["id"] = query.value("id");
        device["device_code"] = query.value("device_code");
        device["device_name"] = query.value("device_name");
        device["device_type"] = query.value("device_type");
        device["status"] = query.value("status");
        device["create_time"] = query.value("create_time");
        device["remark"] = query.value("remark");
    }
    else {
        qWarning() << "未查询到设备，ID：" << id;
    }

    return device;
}

// 查询所有设备
QList<QVariantMap> SqliteManager::queryAllDevices()
{
    QList<QVariantMap> deviceList;
    if (!m_db.isOpen()) return deviceList;

    QSqlQuery query(m_db);
    if (query.exec("SELECT * FROM DeviceInfo")) {
        while (query.next()) {
            QVariantMap device;
            device["id"] = query.value("id");
            device["device_code"] = query.value("device_code");
            device["device_name"] = query.value("device_name");
            device["device_type"] = query.value("device_type");
            device["status"] = query.value("status");
            device["create_time"] = query.value("create_time");
            device["remark"] = query.value("remark");
            deviceList.append(device);
        }
    }
    else {
        qCritical() << "查询所有设备失败：" << query.lastError().text();
    }

    return deviceList;
}

// 按设备状态查询（工业高频：筛选在线/故障设备）
QList<QVariantMap> SqliteManager::queryDevicesByStatus(int status)
{
    QList<QVariantMap> deviceList;
    if (!m_db.isOpen()) return deviceList;

    QSqlQuery query(m_db);
    query.prepare("SELECT * FROM DeviceInfo WHERE status = :status");
    query.bindValue(":status", status);

    if (query.exec()) {
        while (query.next()) {
            QVariantMap device;
            device["id"] = query.value("id");
            device["device_code"] = query.value("device_code");
            device["device_name"] = query.value("device_name");
            device["device_type"] = query.value("device_type");
            device["status"] = query.value("status");
            device["create_time"] = query.value("create_time");
            device["remark"] = query.value("remark");
            deviceList.append(device);
        }
    }
    else {
        qCritical() << "按状态查询设备失败：" << query.lastError().text();
    }

    return deviceList;
}