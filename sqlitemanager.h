#ifndef SQLITEMANAGER_H
#define SQLITEMANAGER_H

#include <QObject>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QVariantMap>
#include <QList>
#pragma execution_character_set("utf-8")
// 工业级SQLite数据库管理类（单例模式）
class SqliteManager : public QObject
{
    Q_OBJECT
public:
    // 获取单例实例（线程安全，C++11静态局部变量）
    static SqliteManager& getInstance();

    // 禁用拷贝构造+赋值运算符（单例禁止复制）
    SqliteManager(const SqliteManager&) = delete;
    SqliteManager& operator=(const SqliteManager&) = delete;

    // ===================== 核心接口 =====================
    // 初始化数据库（传入数据库文件名，如：IndustrialDB.db）
    bool initDB(const QString& dbName);

    // 关闭数据库连接
    void closeDB();

    // 1. 新增设备（参数化插入，防注入）
    bool addDevice(const QVariantMap& deviceData);

    // 2. 删除设备（按ID/按设备编码）
    bool deleteDeviceById(int id);
    bool deleteDeviceByCode(const QString& deviceCode);

    // 3. 修改设备信息（按ID更新）
    bool updateDevice(int id, const QVariantMap& updateData);

    // 4. 查询设备
    QVariantMap queryDeviceById(int id);                // 按ID查单条
    QList<QVariantMap> queryAllDevices();              // 查询所有设备
    QList<QVariantMap> queryDevicesByStatus(int status);// 按状态查询（工业高频）

private:
    // 私有构造函数（单例模式）
    SqliteManager();
    ~SqliteManager();

    // 数据库连接对象
    QSqlDatabase m_db;
    // 数据库连接名（唯一标识，避免多连接冲突）
    const QString m_connectionName = "IndustrialDBConnection";
};

#endif // SQLITEMANAGER_H