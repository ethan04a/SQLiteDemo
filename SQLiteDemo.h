#pragma once

#include <QtWidgets/QWidget>
#include "ui_SQLiteDemo.h"

class SQLiteDemo : public QWidget
{
    Q_OBJECT

public:
    SQLiteDemo(QWidget *parent = nullptr);
    ~SQLiteDemo();

private:
    Ui::SQLiteDemoClass ui;
};

