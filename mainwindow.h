#pragma once

#include <QByteArray>
#include <QMainWindow>
#include <QStringList>

class QLineEdit;
class QPlainTextEdit;
class QPushButton;

class MainWindow final : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void chooseSourceFile();
    void chooseRepository();
    void backupAndPush();

private:
    void log(const QString &message);
    bool runProcess(const QString &program, const QStringList &arguments,
                    const QByteArray &standardInput, QByteArray *standardOutput,
                    QByteArray *standardError, int timeoutMs = 120000);

    QLineEdit *sourceEdit_;
    QLineEdit *repositoryEdit_;
    QLineEdit *passwordEdit_;
    QPlainTextEdit *logView_;
    QPushButton *runButton_;
};
