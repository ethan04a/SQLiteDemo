#include <QCoreApplication>
#include "sqlitemanager.h"
#include <QDateTime>
#include <QDebug>
#pragma execution_character_set("utf-8")

int main(int argc, char* argv[])
{
    QCoreApplication a(argc, argv);

    // ===================== 1. 初始化数据库 =====================
    SqliteManager& dbManager = SqliteManager::getInstance();
    bool initOk = dbManager.initDB("IndustrialDB.db"); // 生成数据库文件
    if (!initOk) return -1;

    // ===================== 2. 新增设备 =====================
    QVariantMap device1;
    device1["device_code"] = "PLC_001";
    device1["device_name"] = "西门子PLC控制器";
    device1["device_type"] = "PLC";
    device1["status"] = 1; // 在线
    device1["create_time"] = QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss");
    device1["remark"] = "车间A区主控制器";
    dbManager.addDevice(device1);

    // ===================== 3. 查询所有设备 =====================
    qDebug() << "\n========== 所有设备列表 ==========";
    QList<QVariantMap> allDevices = dbManager.queryAllDevices();
    for (const auto& dev : allDevices) {
        qDebug() << "ID:" << dev["id"].toInt()
            << "编码:" << dev["device_code"].toString()
            << "名称:" << dev["device_name"].toString()
            << "状态:" << dev["status"].toInt();
    }

    // ===================== 4. 更新设备 =====================
    if (!allDevices.isEmpty()) {
        int updateId = allDevices.first()["id"].toInt();
        QVariantMap updateData;
        updateData["device_name"] = "西门子S7-1200 PLC";
        updateData["device_type"] = "PLC";
        updateData["status"] = 2; // 故障
        updateData["remark"] = "已故障，待维修";
        dbManager.updateDevice(updateId, updateData);
    }

    // ===================== 5. 按状态查询（故障设备） =====================
    qDebug() << "\n========== 故障设备列表 ==========";
    QList<QVariantMap> errorDevices = dbManager.queryDevicesByStatus(2);
    for (const auto& dev : errorDevices) {
        qDebug() << "故障设备：" << dev["device_name"].toString();
    }

    // ===================== 6. 删除设备 =====================
    if (!allDevices.isEmpty()) {
        int deleteId = allDevices.first()["id"].toInt();
        dbManager.deleteDeviceById(deleteId);
    }

    return a.exec();
}