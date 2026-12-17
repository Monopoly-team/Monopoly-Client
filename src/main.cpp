#include "main_window.hpp"
#include <QLoggingCategory>

#include <QApplication>
#include <QDir>
#include <QFile>
#include <QProcess>
#include <QSettings>
#include <QTcpSocket>
#include <QTimer>

namespace
{
#ifdef Q_OS_WIN
void registerLobbyLink()
{
    QSettings scheme(QStringLiteral("HKEY_CURRENT_USER\\Software\\Classes\\tcpmonopoly"), QSettings::NativeFormat);
    scheme.setValue(QStringLiteral("Default"), QStringLiteral("URL:TCP Monopoly lobby"));
    scheme.setValue(QStringLiteral("URL Protocol"), QStringLiteral(""));
    const auto executable = QDir::toNativeSeparators(QCoreApplication::applicationFilePath());
    scheme.setValue(QStringLiteral("shell/open/command/Default"), QStringLiteral("\"%1\" \"%2\"").arg(executable, QStringLiteral("%1")));
}
#endif

void startLocalLobbySite()
{
    if (!qEnvironmentVariableIsEmpty("MONOPOLY_LOBBY_URL"))
        return;

    QTcpSocket probe;
    probe.connectToHost(QStringLiteral("127.0.0.1"), 5171);
    if (probe.waitForConnected(150))
        return;

    const QDir directory(QCoreApplication::applicationDirPath() + QStringLiteral("/LobbyWeb"));
#ifdef Q_OS_WIN
    const auto executable = directory.filePath(QStringLiteral("Monopoly.Lobby.Web.exe"));
#else
    const auto executable = directory.filePath(QStringLiteral("Monopoly.Lobby.Web"));
#endif
    if (!QFile::exists(executable) || !QProcess::startDetached(executable, {}, directory.absolutePath()))
        qWarning() << "Could not start the lobby website:" << executable;
}
}

int main(int argc, char *argv[])
{
    QFile styleFile(":/resources/styles/main.qss");

    QLoggingCategory::setFilterRules(
        "qt.multimedia.*=false\n"
        "qt.multimedia.ffmpeg=false"
        );



    QApplication a(argc, argv);

#ifdef Q_OS_WIN
    registerLobbyLink();
#endif

    a.setWindowIcon(
        QIcon(":/resources/img/game.ico")
        );

    if(styleFile.open(QFile::ReadOnly))
        a.setStyleSheet(styleFile.readAll());

    MainWindow w;

    w.showMaximized();
    QTimer::singleShot(0, &w, startLocalLobbySite);

    const auto arguments = a.arguments();
    if (arguments.size() == 2 && arguments.at(1).startsWith(QStringLiteral("tcpmonopoly:"), Qt::CaseInsensitive))
    {
        const auto url = QUrl(arguments.at(1), QUrl::StrictMode);
        QTimer::singleShot(0, &w, [&w, url] { w.joinFromLink(url); });
    }

    return a.exec();
}
