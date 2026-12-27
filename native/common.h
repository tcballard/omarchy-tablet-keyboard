// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <QtCore>
#include <QGuiApplication>
#include <QScreen>
#include <QImage>
#include <QtNetwork>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickWindow>
#include <sys/stat.h>
#include <sys/resource.h>

constexpr quint16 Port=47936;
inline bool local(const QHostAddress &a) {
    return a.protocol()==QAbstractSocket::IPv4Protocol &&
        (a.isInSubnet(QHostAddress("10.0.0.0"),8) || a.isInSubnet(QHostAddress("192.168.0.0"),16)
        || a.isInSubnet(QHostAddress("172.16.0.0"),12) || a==QHostAddress::LocalHost);
}
inline qint64 clockMs() {
    timespec t{};
    clock_gettime(CLOCK_BOOTTIME,&t);
    return qint64(t.tv_sec)*1000+t.tv_nsec/1000000;
}
inline QString mark(const QByteArray &pin) {
    QStringList groups;
    for(int i=0;i<20;i+=4) groups << QString::fromLatin1(pin.mid(i,4)).toUpper();
    return groups.join("  ");
}
inline QByteArray theme() {
    QFile f(QDir::homePath()+"/.local/state/omarchy/current/theme/colors.toml");
    if(!f.open(QIODevice::ReadOnly)) return {};
    auto text=QString::fromUtf8(f.read(65536));
    QByteArray result;
    for(auto key:{"background","foreground","accent"}) {
        QRegularExpression re(QString(R"(^\s*%1\s*=\s*['"](#?[a-fA-F0-9]{6})['"])").arg(key),QRegularExpression::MultilineOption);
        auto value=re.match(text).captured(1).remove('#').toLatin1();
        if(value.size()!=6) return {};
        result+=value;
    }
    return result;
}
inline void init() {
    umask(0077);
    rlimit noCore{0,0};
    setrlimit(RLIMIT_CORE,&noCore);
    QCoreApplication::setApplicationVersion("0.0.1");
    QCoreApplication::setOrganizationName("tcballard");
}
inline void loadUi(QQmlApplicationEngine &engine,QObject &bridge,QString file) {
    engine.rootContext()->setContextProperty("bridge",&bridge);
    // Binaries live in libexec/<arch> or out/<arch>.
    engine.load(QUrl::fromLocalFile(QCoreApplication::applicationDirPath()+"/../../ui/"+file));
    if(engine.rootObjects().isEmpty()) exit(2);
}
