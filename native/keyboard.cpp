// SPDX-License-Identifier: GPL-2.0-or-later
#include "common.h"
#include <QQuickItem>
#include <QTouchEvent>
#include <QMouseEvent>

// Grab a whole touch sequence. Qt must not synthesise a mouse click from it.
class TouchSurface : public QQuickItem {
    Q_OBJECT
public:
    TouchSurface() { setAcceptTouchEvents(true); setAcceptedMouseButtons(Qt::LeftButton); }
signals:
    void down(int id,double x,double y);
    void move(int id,double x,double y);
    void up(int id,double x,double y);
    void cancelled();
protected:
    QSet<int> contacts;
    bool clicking=false;
    void touchEvent(QTouchEvent *e) override {
        e->accept();
        if(e->type()==QEvent::TouchCancel){contacts.clear();emit cancelled();return;}
        for(auto &pt:e->points()){
            auto p=pt.position();
            switch(pt.state()){
            case QEventPoint::Pressed: contacts.insert(pt.id());emit down(pt.id(),p.x(),p.y()); break;
            case QEventPoint::Updated: emit move(pt.id(),p.x(),p.y()); break;
            case QEventPoint::Released: contacts.remove(pt.id());emit up(pt.id(),p.x(),p.y()); break;
            default:break;
            }
        }
    }
    void touchUngrabEvent() override {if(!contacts.isEmpty()){contacts.clear();emit cancelled();}}
    void mouseUngrabEvent() override {if(clicking){clicking=false;emit cancelled();}}
    void mousePressEvent(QMouseEvent *e) override {clicking=true;emit down(-1,e->position().x(),e->position().y());}
    void mouseMoveEvent(QMouseEvent *e) override {emit move(-1,e->position().x(),e->position().y());}
    void mouseReleaseEvent(QMouseEvent *e) override {clicking=false;emit up(-1,e->position().x(),e->position().y());}
};

class Client:public QObject {
    Q_OBJECT
    Q_PROPERTY(QString stage MEMBER stage NOTIFY changed)
    Q_PROPERTY(QString info MEMBER info NOTIFY changed)
    Q_PROPERTY(QString stamp MEMBER stamp NOTIFY changed)
    Q_PROPERTY(QString ip MEMBER ip NOTIFY changed)
    Q_PROPERTY(QString colours MEMBER colours NOTIFY changed)
public:
    QString stage="address",info,stamp,ip,colours=QString::fromLatin1(theme());
    QSslSocket *sock=nullptr;
    QTimer timer,retry;
    QByteArray pin,token;
    int failures=0;
    unsigned seq=0;
    qint64 last=0;
    Client(){
        timer.setInterval(65);
        timer.setTimerType(Qt::PreciseTimer);
        retry.setSingleShot(true);
        connect(&retry,&QTimer::timeout,this,&Client::dial);
        connect(&timer,&QTimer::timeout,this,[this]{
            if(clockMs()-last>650) {drop();return;}
            send("h",0,0);
        });
    }
    void closeLink(){
        timer.stop(); retry.stop();
        if(sock){
            sock->disconnect(this);
            sock->abort(); sock->deleteLater();sock=nullptr;
        }
    }
    void clear(QString reason) {
        closeLink();
        token.clear(); pin.clear(); failures=0; stage="address";
        info=reason; stamp.clear(); emit reset(); emit changed();
    }
    Q_INVOKABLE void stop(){
        if(stage=="preview"){QCoreApplication::quit();return;}
        if(stage=="live" && sock) {send("q",0,0); if(sock) sock->flush();}
        clear("");
    }
    void drop(){
        closeLink();
        if(!token.isEmpty() && failures<5){
            stage="retry"; info="Lift all fingers before resuming.";
            emit reset(); emit changed();
            retry.start(300*(1<<failures++)+QRandomGenerator::global()->bounded(151)); return;
        }
        clear("Connection closed. Check sharing on the computer.");
    }
    Q_INVOKABLE void open(QString address) {
        QHostAddress host(address);
        if(!local(host) || address!=host.toString()){
            info="Use the private IPv4 address shown on the computer."; emit changed(); return;
        }
        stop();
        ip=address; dial();
    }
    void dial(){
        closeLink();
        stage=token.isEmpty()?"dial":"retry"; emit changed();
        sock=new QSslSocket(this);
        auto s=sock;
        s->setProtocol(QSsl::TlsV1_3);
        // Ephemeral self-signed host. The owner compares the certificate mark
        // BEFORE entering the pairing code. Resume requires the full saved pin.
        s->setPeerVerifyMode(QSslSocket::VerifyNone);
        s->setReadBufferSize(2048);
        connect(s,&QSslSocket::encrypted,this,[this,s]{
            if(s->peerCertificate().isNull()) return clear("Missing certificate");
            auto digest=s->peerCertificate().digest(QCryptographicHash::Sha256).toHex();
            if(digest.size()!=64) return clear("Invalid certificate");
            s->setSocketOption(QAbstractSocket::LowDelayOption,1);
            if(!token.isEmpty()){
                if(pin!=digest) return clear("Host identity changed. Pair again.");
                stage="auth";
                s->write("resume "+token+"\n");
            }else{
                pin=digest; stamp=mark(pin); stage="code";
            }
            emit changed();
        });
        connect(s,&QSslSocket::readyRead,this,&Client::read);
        connect(s,&QSslSocket::disconnected,this,&Client::drop);
        connect(s,&QSslSocket::errorOccurred,this,[this](auto){drop();});
        QTimer::singleShot(4000,s,[this,s]{if(sock==s && stage!="live" && stage!="code") drop();});
        s->connectToHostEncrypted(ip,Port);
    }
    Q_INVOKABLE void pair(QString v){
        if(stage!="code" || !sock || !QRegularExpression("^[0-9]{8}$").match(v).hasMatch())return;
        stage="auth"; emit changed();
        sock->write("pair "+v.toLatin1()+"\n");
        QTimer::singleShot(3000,sock,[this]{if(stage=="auth")drop();});
    }
    void read(){
        while(sock && sock->canReadLine()){
            auto line=sock->readLine(150);
            if(!line.endsWith('\n')) return clear("Invalid reply");
            line.chop(1);
            auto parts=line.split(' ');
            auto valid=[](QByteArray p){
                return p=="-"||QRegularExpression("^[a-fA-F0-9]{18}$").match(QString::fromLatin1(p)).hasMatch();
            };
            if(stage=="auth"&&parts.size()==3&&parts[0]=="ready"&&valid(parts[2])&&
                    QRegularExpression("^[a-f0-9]{64}$").match(QString::fromLatin1(parts[1])).hasMatch()){
                token=parts[1]; colours=QString::fromLatin1(parts[2]); stage="live"; info.clear();
                seq=0; last=clockMs(); timer.start(); emit reset(); emit changed();
                QTimer::singleShot(5000,sock,[this]{if(stage=="live")failures=0;});
            }else if(stage=="live"&&line=="ok") last=clockMs();
            else if(stage=="live"&&parts.size()==2&&parts[0]=="theme"&&valid(parts[1])){
                colours=QString::fromLatin1(parts[1]); emit changed();
            }else return clear("Unexpected host message");
        }
        if(sock && sock->bytesAvailable()>148) clear("Invalid reply");
    }
    Q_INVOKABLE void send(QString op,int a,int b){
        if(!sock || stage!="live")return;
        if(sock->bytesToWrite()>2048 || clockMs()-last>650) return drop();
        auto bytes=QByteArray::number(++seq)+" "+op.toLatin1()+" "+QByteArray::number(a)+" "+QByteArray::number(b)+"\n";
        if(sock->write(bytes)!=bytes.size())drop();
    }
signals:
    void changed();
    void reset();
};
#include "keyboard.moc"

int main(int argc,char **argv){
    init();
    QGuiApplication app(argc,argv);
    qmlRegisterType<TouchSurface>("Keyboard",1,0,"TouchSurface");
    Client client;
    const bool preview=app.arguments().contains("--preview");
    if(preview)client.stage="preview";
    QQmlApplicationEngine engine;
    loadUi(engine,client,"Controller.qml");
    QObject::connect(&app,&QGuiApplication::applicationStateChanged,&client,[&](auto state){
        if(!preview && state!=Qt::ApplicationActive && client.stage!="address")client.stop();
    });
#ifdef KEYBOARD_TEST
    extern void labClient(Client&,QQmlApplicationEngine&);
    labClient(client,engine);
#endif
    int rc=app.exec();client.stop();return rc;
}
