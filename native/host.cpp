// SPDX-License-Identifier: GPL-2.0-or-later
#include "common.h"
#include <unistd.h>
extern "C" {
int input_open();
int input_poll();
void input_clear();
void input_close();
int input_event_send(char,int,int);
}

static bool unlocked() {
#ifdef KEYBOARD_TEST
    // Compiled only into the isolated compositor test target.
    return !QFile::exists(qEnvironmentVariable("TEST_LOCK"));
#else
    QString sig=qEnvironmentVariable("HYPRLAND_INSTANCE_SIGNATURE");
    if(!QRegularExpression("^[A-Za-z0-9._-]{1,180}$").match(sig).hasMatch() || sig.contains("..")) return false;
    QString path=qEnvironmentVariable("XDG_RUNTIME_DIR")+"/hypr/"+sig+"/.socket.sock";
    struct stat st{};
    if(lstat(QFile::encodeName(path).constData(),&st) || !S_ISSOCK(st.st_mode) || st.st_uid!=getuid()) return false;
    QLocalSocket s;
    s.connectToServer(path);
    if(!s.waitForConnected(40) || s.write("j/locked")!=8 || !s.waitForBytesWritten(40) || !s.waitForReadyRead(50)) return false;
    auto val=QJsonDocument::fromJson(s.readAll()).object().value("locked");
    return val.isBool() && !val.toBool();
#endif
}

class Host : public QObject {
    Q_OBJECT
    Q_PROPERTY(QStringList addresses READ addresses NOTIFY changed)
    Q_PROPERTY(QString stage MEMBER stage NOTIFY changed)
    Q_PROPERTY(QString info MEMBER info NOTIFY changed)
    Q_PROPERTY(QString code MEMBER code NOTIFY changed)
    Q_PROPERTY(QString stamp MEMBER stamp NOTIFY changed)
    Q_PROPERTY(QString ip MEMBER ip NOTIFY changed)
    Q_PROPERTY(QString peer MEMBER peer NOTIFY changed)
    Q_PROPERTY(QString colours READ colours NOTIFY changed)
public:
    QString stage="idle",info,code,stamp,ip,peer;
    QByteArray token,palette;
    QSslServer server;
    QSslSocket *live=nullptr;
    QSocketNotifier *watch=nullptr;
    QTimer timer;
    qint64 startTime=0,seen=0,deadline=0,lastCheck=0,lastTheme=0;
    unsigned expected=0;
    int bad=0,rate=0;
    qint64 bucket=0;
    QSet<QSslSocket*> pending;
    Host() {
        palette=theme();
        connect(&server,&QTcpServer::pendingConnectionAvailable,this,&Host::accept);
        timer.setInterval(65);
        timer.setTimerType(Qt::PreciseTimer);
        connect(&timer,&QTimer::timeout,this,&Host::tick);
    }
    QStringList addresses() const {
        QStringList a;
#ifdef KEYBOARD_TEST
        a<<"127.0.0.1";
#else
        for(const auto &nic:QNetworkInterface::allInterfaces()){
            if(!(nic.flags()&QNetworkInterface::IsRunning)) continue;
            for(const auto &entry:nic.addressEntries()){
                auto addr=entry.ip();
                if(!local(addr)||addr.isLoopback()) continue;
                if(nic.name().startsWith("wl")) a.prepend(addr.toString());
                else a.append(addr.toString());
            }
        }
#endif
        a.removeDuplicates();
        return a;
    }
    QString colours() const { return QString::fromLatin1(palette); }
    void end(QString why){
        timer.stop(); server.close();
        auto peers=pending; pending.clear();
        if(live) peers.insert(live);
        live=nullptr;
        for(auto s:peers) { s->disconnect(this); s->abort(); s->deleteLater(); }
        if(watch){watch->setEnabled(false); watch->deleteLater(); watch=nullptr;}
        input_close();
        code.clear(); token.clear(); peer.clear(); stamp.clear();
        stage="idle"; info=why; emit changed();
    }
    Q_INVOKABLE void stop(){end("Sharing stopped");}
    Q_INVOKABLE void start(QString addr) {
        if(stage!="idle" || !addresses().contains(addr)) return;
        if(!unlocked()) return end("Open from an unlocked Hyprland session with lock status available.");
        if(!QSslSocket::supportsSsl()) return end("Qt's OpenSSL backend is missing.");
        int fd=input_open();
        if(fd<0) return end("One Wayland seat, virtual keyboard and virtual pointer are required.");
        watch=new QSocketNotifier(fd,QSocketNotifier::Read,this);
        connect(watch,&QSocketNotifier::activated,this,[this]{if(input_poll()<0) end("Desktop disconnected");});
        QTemporaryDir t;
        QProcess p;
        if(!t.isValid()) return end("No private temporary directory.");
        p.start("/usr/bin/openssl",{"req","-x509","-nodes","-newkey","rsa:2048","-sha256","-days","1",
              "-subj","/CN=Omarchy Keyboard","-keyout",t.filePath("key"),"-out",t.filePath("cert")});
        if(!p.waitForFinished(8000)||p.exitCode()) return end("Could not create a session certificate.");
        QFile cf(t.filePath("cert")),kf(t.filePath("key"));
        if(!cf.open(QIODevice::ReadOnly)||!kf.open(QIODevice::ReadOnly)) return end("Cannot read session keys.");
        QSslCertificate cert(&cf);
        QSslKey key(&kf,QSsl::Rsa);
        if(key.isNull()||cert.isNull()) return end("Cannot load session keys.");
        QSslConfiguration conf=QSslConfiguration::defaultConfiguration();
        conf.setProtocol(QSsl::TlsV1_3);
        conf.setPrivateKey(key); conf.setLocalCertificate(cert);
        conf.setPeerVerifyMode(QSslSocket::VerifyNone); // client proves the one-time code over TLS
        server.setSslConfiguration(conf);
        server.setHandshakeTimeout(4000);
        server.setMaxPendingConnections(5);
        if(!server.listen(QHostAddress(addr),Port)) return end("Address unavailable or port 47936 in use.");
        stamp=mark(cert.digest(QCryptographicHash::Sha256).toHex());
        code=QString::number(QRandomGenerator::system()->bounded(100000000)).rightJustified(8,'0');
        ip=addr; stage="pair"; info.clear(); bad=0;
        lastCheck=startTime=clockMs(); deadline=startTime+120000;
        timer.start(); emit changed();
    }
    void lost(QSslSocket *s) {
        pending.remove(s);
        if(s==live){
            live=nullptr; input_clear(); stage="waiting"; deadline=clockMs()+20000; emit changed();
        }
        s->disconnect(this); s->abort(); s->deleteLater();
    }
    void accept(){
        while(server.hasPendingConnections()){
            auto s=qobject_cast<QSslSocket*>(server.nextPendingConnection());
            if(!s) continue;
            if((stage!="pair"&&stage!="waiting")||!s->isEncrypted()||live||pending.size()>=4||!local(s->peerAddress())){
                s->abort(); s->deleteLater(); continue;
            }
            pending.insert(s);
            s->setReadBufferSize(8192);
            s->setSocketOption(QAbstractSocket::LowDelayOption,1);
            connect(s,&QSslSocket::disconnected,this,[this,s]{lost(s);});
            connect(s,&QSslSocket::readyRead,this,[this,s]{read(s);});
            QTimer::singleShot(45000,s,[this,s]{if(pending.contains(s))lost(s);});
            read(s);
        }
    }
    void read(QSslSocket *s){
        if(s->bytesAvailable()>4096) return lost(s);
        qint64 now=clockMs();
        if(live==s && now-seen>280) return lost(s);
        if(!unlocked()) return end("Session locked or lock status unavailable.");
        while(s->canReadLine()){
            auto line=s->readLine(128);
            if(!line.endsWith('\n')||line.contains('\0')) return lost(s);
            line.chop(1);
            if(pending.contains(s)){
                if(live || now>=deadline || s->bytesAvailable()) return lost(s);
                bool first=stage=="pair" && !code.isEmpty() && line=="pair "+code.toLatin1();
                bool resume=stage=="waiting" && !token.isEmpty() && line=="resume "+token;
                if(!first&&!resume){
                    lost(s);
                    if(++bad>=5) end("Too many failed attempts. Start a fresh session.");
                    return;
                }
                if(first){
                    for(int i=0;i<8;i++) token+=QByteArray::number(QRandomGenerator::system()->generate(),16).rightJustified(8,'0');
                }
                pending.remove(s);
                const auto others=pending;
                for(auto candidate:others) lost(candidate);
                live=s; code.clear(); peer=s->peerAddress().toString();
                stage="live"; expected=1; seen=bucket=now; rate=0;
                s->write("ready "+token+" "+(palette.isEmpty()?QByteArray("-"):palette)+"\n");
                emit changed(); return;
            }
            if(s!=live) return lost(s);
            if(now-bucket>=1000) { bucket=now; rate=0; }
            if(++rate>400) return lost(s);
            const auto parts=line.split(' ');
            if(parts.size()!=4 || parts[0]!=QByteArray::number(expected++) || parts[1].size()!=1) return lost(s);
            bool okA=false,okB=false;
            int a=parts[2].toInt(&okA), b=parts[3].toInt(&okB);
            if(!okA||!okB) return lost(s);
            char op=parts[1].at(0);
            if(op=='h' && !a && !b){
                if(s->bytesToWrite()>1024) return lost(s);
                s->write("ok\n");
            } else if(op=='r' && !a && !b) input_clear();
            else if(op=='q' && !a && !b) return end("Keyboard disconnected");
            else if(!input_event_send(op,a,b)) return lost(s);
            seen=now;
        }
        if(s->bytesAvailable()>126) lost(s);
    }
    void tick(){
        auto now=clockMs();
        if(now-lastCheck>1200 || now-startTime>=8*3600000LL) return end("Session expired");
        lastCheck=now;
        if(!unlocked()) return end("Sharing stopped. Check desktop lock status.");
        if(!live && now>=deadline) return end("Connection expired. Share again to pair.");
        if(live && now-seen>280) lost(live);
        if(now-lastTheme>1400){
            lastTheme=now;
            auto v=theme();
            if(v!=palette){
                palette=v;
                if(live) live->write("theme "+(v.isEmpty()?QByteArray("-"):v)+"\n");
                emit changed();
            }
        }
    }
signals:
    void changed();
};
#include "host.moc"

int main(int argc,char **argv){
    init();
    QGuiApplication app(argc,argv);
    Host host;
    QQmlApplicationEngine engine;
    loadUi(engine,host,"Host.qml");
#ifdef KEYBOARD_TEST
    extern void labHost(Host&,QQmlApplicationEngine&);
    labHost(host,engine);
#endif
    int rc=app.exec();
    host.stop();
    return rc;
}
