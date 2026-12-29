#include "mainwindow.h"

#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QProcess>
#include <QPushButton>
#include <QVBoxLayout>
#include <QDateTime>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    // Use the desktop environment's native window decorations and title bar.
    setWindowFlags(Qt::Window | Qt::WindowTitleHint | Qt::WindowSystemMenuHint
                   | Qt::WindowMinimizeButtonHint | Qt::WindowMaximizeButtonHint
                   | Qt::WindowCloseButtonHint);
    setWindowIcon(QIcon::fromTheme(QStringLiteral("guigitgnucash")));
    setWindowTitle(tr("GnuCash — зашифрованная резервная копия и Git push"));
    resize(760, 520);

    auto *central = new QWidget(this);
    auto *root = new QVBoxLayout(central);
    auto *form = new QFormLayout;

    sourceEdit_ = new QLineEdit(QDir::homePath() + "/gnucash/definitly.gnucash");
    auto *sourceRow = new QWidget;
    auto *sourceLayout = new QHBoxLayout(sourceRow);
    sourceLayout->setContentsMargins(0, 0, 0, 0);
    auto *sourceBrowse = new QPushButton(tr("Обзор…"));
    sourceLayout->addWidget(sourceEdit_, 1);
    sourceLayout->addWidget(sourceBrowse);
    form->addRow(tr("Файл GnuCash:"), sourceRow);
    connect(sourceBrowse, &QPushButton::clicked, this, &MainWindow::chooseSourceFile);

    repositoryEdit_ = new QLineEdit(QDir::homePath() + "/GIT/gnucash");
    auto *repoRow = new QWidget;
    auto *repoLayout = new QHBoxLayout(repoRow);
    repoLayout->setContentsMargins(0, 0, 0, 0);
    auto *repoBrowse = new QPushButton(tr("Обзор…"));
    repoLayout->addWidget(repositoryEdit_, 1);
    repoLayout->addWidget(repoBrowse);
    form->addRow(tr("Локальный Git-репозиторий:"), repoRow);
    connect(repoBrowse, &QPushButton::clicked, this, &MainWindow::chooseRepository);

    passwordEdit_ = new QLineEdit;
    passwordEdit_->setEchoMode(QLineEdit::Password);
    passwordEdit_->setPlaceholderText(tr("Пароль для GPG"));
    form->addRow(tr("Пароль GPG:"), passwordEdit_);
    root->addLayout(form);

    auto *note = new QLabel(tr("Создаётся файл с шифрованием AES-256, затем он коммитится "
                               "и отправляется в origin."));
    note->setWordWrap(true);
    root->addWidget(note);

    runButton_ = new QPushButton(tr("Зашифровать, создать коммит и отправить"));
    root->addWidget(runButton_);
    connect(runButton_, &QPushButton::clicked, this, &MainWindow::backupAndPush);

    logView_ = new QPlainTextEdit;
    logView_->setReadOnly(true);
    root->addWidget(logView_, 1);
    setCentralWidget(central);
}

void MainWindow::log(const QString &message)
{
    logView_->appendPlainText(QDateTime::currentDateTime().toString("[hh:mm:ss] ") + message);
}

void MainWindow::chooseSourceFile()
{
    const QString path = QFileDialog::getOpenFileName(this, tr("Выберите файл GnuCash"),
                                                       sourceEdit_->text());
    if (!path.isEmpty()) sourceEdit_->setText(path);
}

void MainWindow::chooseRepository()
{
    const QString path = QFileDialog::getExistingDirectory(this, tr("Выберите Git-репозиторий"),
                                                            repositoryEdit_->text());
    if (!path.isEmpty()) repositoryEdit_->setText(path);
}

bool MainWindow::runProcess(const QString &program, const QStringList &arguments,
                            const QByteArray &standardInput, QByteArray *standardOutput,
                            QByteArray *standardError, int timeoutMs)
{
    QProcess process;
    process.setProgram(program);
    process.setArguments(arguments);
    process.start();
    if (!process.waitForStarted(10000)) {
        if (standardError) *standardError = process.errorString().toUtf8();
        return false;
    }
    if (!standardInput.isEmpty()) process.write(standardInput);
    process.closeWriteChannel();
    if (!process.waitForFinished(timeoutMs)) {
        process.kill();
        process.waitForFinished();
        if (standardError) *standardError = "Process timed out";
        return false;
    }
    if (standardOutput) *standardOutput = process.readAllStandardOutput();
    if (standardError) *standardError = process.readAllStandardError();
    return process.exitStatus() == QProcess::NormalExit && process.exitCode() == 0;
}

void MainWindow::backupAndPush()
{
    const QString source = QDir::cleanPath(sourceEdit_->text().trimmed());
    const QString repository = QDir::cleanPath(repositoryEdit_->text().trimmed());
    const QString password = passwordEdit_->text();

    if (password.isEmpty()) {
        QMessageBox::warning(this, tr("Нет пароля"), tr("Введите пароль GPG."));
        return;
    }
    if (!QFileInfo(source).isFile() || !QFileInfo(source).isReadable()) {
        QMessageBox::warning(this, tr("Файл недоступен"), tr("Проверьте путь и права доступа к файлу GnuCash."));
        return;
    }
    if (!QFileInfo(repository).isDir() || !QFileInfo(repository + "/.git").isDir()) {
        QMessageBox::warning(this, tr("Репозиторий не найден"),
                             tr("Укажите существующий локальный Git-репозиторий."));
        return;
    }

    runButton_->setEnabled(false);
    const QString encryptedName = QFileInfo(source).fileName() + ".gpg";
    const QString encryptedSource = source + ".gpg";
    const QString encryptedTarget = repository + "/" + encryptedName;
    QByteArray output, error;

    log(tr("Шифрование файла…"));
    const QByteArray passphrase = password.toUtf8() + '\n';
    passwordEdit_->clear();
    const bool encrypted = runProcess("gpg",
        {"--batch", "--yes", "--pinentry-mode", "loopback", "--passphrase-fd", "0",
         "--symmetric", "--cipher-algo", "AES256", "--output", encryptedSource, source},
        passphrase, &output, &error);
    if (!encrypted) {
        log(tr("Ошибка GPG: ") + QString::fromLocal8Bit(error));
        QFile::remove(encryptedSource);
        runButton_->setEnabled(true);
        return;
    }
    log(tr("Файл зашифрован алгоритмом AES-256."));

    if (QFile::exists(encryptedTarget) && !QFile::remove(encryptedTarget)) {
        log(tr("Не удалось заменить старую копию в репозитории."));
        runButton_->setEnabled(true);
        return;
    }
    if (!QFile::copy(encryptedSource, encryptedTarget)) {
        log(tr("Не удалось скопировать зашифрованный файл в репозиторий."));
        runButton_->setEnabled(true);
        return;
    }
    log(tr("Зашифрованная копия помещена в Git-репозиторий."));

    auto git = [&](const QStringList &args, const QString &description) {
        QProcess process;
        process.setWorkingDirectory(repository);
        process.start("git", args);
        if (!process.waitForStarted(10000) || !process.waitForFinished(120000)) {
            process.kill();
            process.waitForFinished();
            log(description + tr(": Git не запустился или превышено время ожидания."));
            return false;
        }
        const QByteArray stdoutData = process.readAllStandardOutput();
        const QByteArray stderrData = process.readAllStandardError();
        if (process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0) {
            log(description + ": " + QString::fromLocal8Bit(stderrData));
            return false;
        }
        if (!stdoutData.trimmed().isEmpty())
            log(QString::fromLocal8Bit(stdoutData).trimmed());
        return true;
    };

    if (!git({"rev-parse", "--is-inside-work-tree"}, tr("Проверка Git")) ||
        !git({"remote", "get-url", "origin"}, tr("Проверка remote origin"))) {
        log(tr("Нужен настроенный remote с именем origin."));
        runButton_->setEnabled(true);
        return;
    }
    if (!git({"add", "--", encryptedName}, tr("git add"))) {
        runButton_->setEnabled(true);
        return;
    }

    QProcess diff;
    diff.setWorkingDirectory(repository);
    diff.start("git", {"diff", "--cached", "--quiet", "--", encryptedName});
    if (!diff.waitForFinished(30000)) {
        diff.kill();
        diff.waitForFinished();
        log(tr("Не удалось проверить staged changes."));
        runButton_->setEnabled(true);
        return;
    }
    if (diff.exitCode() == 1) {
        if (!git({"commit", "-m", "Update encrypted GnuCash backup"}, tr("git commit"))) {
            runButton_->setEnabled(true);
            return;
        }
    } else if (diff.exitCode() == 0) {
        log(tr("Зашифрованная копия не изменилась — коммит не требуется."));
    } else {
        log(tr("Ошибка git diff --cached."));
        runButton_->setEnabled(true);
        return;
    }

    if (!git({"push", "-u", "origin", "HEAD"}, tr("git push"))) {
        log(tr("Отправка не выполнена. Проверьте SSH-ключ/учётные данные и доступ к origin."));
        runButton_->setEnabled(true);
        return;
    }
    log(tr("Резервная копия успешно отправлена в origin."));
    runButton_->setEnabled(true);
}
