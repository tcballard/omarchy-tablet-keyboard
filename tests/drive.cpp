#define KEYBOARD_TEST
#include "../native/keyboard.cpp"
#include <QtTest/QTest>
#include <algorithm>
static QQuickItem *findItem(QQuickItem* item,const QString&name){
    if(item->objectName()==name)return item;
    for(auto child:item->childItems())if(auto found=findItem(child,name))return found;
    return nullptr;
}
void labClient(Client& c, QQmlApplicationEngine &e){
    auto w=qobject_cast<QQuickWindow*>(e.rootObjects().first());
    QTimer::singleShot(280,&c,[&,w]{
        auto dir=qEnvironmentVariable("LAB_OUT");
        if(dir.isEmpty())qFatal("LAB_OUT missing");
        QMap<QString,QImage> saved;
        auto snap=[&](QString title){
            QTest::qWait(90);
            auto im=w->grabWindow();
            qInfo()<<title<<im.size()<<c.stage;
            saved[title]=im;
        };
        auto save=[&]{
            for(auto t:saved.keys())if(!saved[t].save(dir+"/Keyboard-"+t+".png"))qFatal("png");
        };
        auto center=[&](QString name){
            auto i=findItem(w->contentItem(),name);
            if(!i||!i->isVisible())qFatal("absent %s",qPrintable(name));
            return i->mapToScene(i->boundingRect().center()).toPoint();
        };
        auto dev=QTest::createTouchDevice();
        auto tap=[&](QPoint p){
            QTest::touchEvent(w,dev).press(0,p,w);
            QTest::qWait(17);
            QTest::touchEvent(w,dev).release(0,p,w);
            QTest::qWait(17);
        };
        auto key=[&](int k){tap(center("key"+QString::number(k)));};
        auto enter=[&](QString digits){
            for(auto t:digits)tap(center(QString("digit")+t));
            tap(center("submit"));
        };
        auto expect=[&](QString stage){
            if(!QTest::qWaitFor([&]{return c.stage==stage;},4500))
                qFatal("wanted %s got %s %s",qPrintable(stage),qPrintable(c.stage),qPrintable(c.info));
        };
        if(c.stage=="preview"){snap("Preview");save();qApp->quit();return;}
        snap("Connect");
        enter("127.0.0.1");expect("code");
        if(c.stamp!=qEnvironmentVariable("HOST_MARK"))qFatal("bad mark");
        snap("Compare");
        enter(qEnvironmentVariable("LAB_CODE"));expect("live");
        QTest::qWait(500);expect("live");snap("Hybrid");
        auto board=findItem(w->contentItem(),"keyboard");
        key(0);snap("Fn");
        if(!board->property("fn").toBool())qFatal("Fn latch");
        key(57);snap("Full");
        if(!board->property("expanded").toBool())qFatal("layout change");
        key(0);key(57);
        if(board->property("expanded").toBool())qFatal("layout reset");
        auto shift=center("key42"),h=center("key35");
        QTest::touchEvent(w,dev).press(0,shift,w);
        QTest::qWait(30);
        QTest::touchEvent(w,dev).stationary(0).press(1,h,w);
        QTest::qWait(30);
        QTest::touchEvent(w,dev).stationary(0).release(1,h,w);
        QTest::qWait(25);
        QTest::touchEvent(w,dev).release(0,shift,w);
        QTest::qWait(24);
        for(int k:{18,38,38,24,57,33,19,24,50,57,42,24,50,30,19,46,35,21,57,42,37,18,21,48,24,30,19,32,28})key(k);
        expect("live");
        QPoint p=center("pad"),q=p+QPoint(88,37);
        QTest::touchEvent(w,dev).press(0,p,w);
        QTest::qWait(18);
        QTest::touchEvent(w,dev).move(0,q,w);
        QTest::qWait(24);
        QTest::touchEvent(w,dev).release(0,q,w);
        QTest::qWait(45);
        tap(p);tap(p);
        QTest::touchEvent(w,dev).press(0,p,w).press(1,q,w);
        QTest::qWait(32);
        QTest::touchEvent(w,dev).release(0,p,w).release(1,q,w);
        QTest::qWait(32);
        QTest::touchEvent(w,dev).press(0,p,w).press(1,q,w);
        QTest::qWait(24);
        QTest::touchEvent(w,dev).move(0,p+QPoint(0,42),w).move(1,q+QPoint(0,42),w);
        QTest::qWait(28);
        QTest::touchEvent(w,dev).release(0,p+QPoint(0,42),w).release(1,q+QPoint(0,42),w);
        QTest::qWait(120);expect("live");
        if(qEnvironmentVariableIsSet("LAB_THEME")){
            QFile themeFile(dir+"/palette");
            if(!themeFile.open(QIODevice::WriteOnly|QIODevice::Truncate))qFatal("theme");
            themeFile.write("background = \"#f5f2ed\"\nforeground = \"#302f42\"\naccent = \"#11695a\"\n");
            themeFile.close();
            if(!QTest::qWaitFor([&]{return c.colours=="f5f2ed302f4211695a";},3500))qFatal("theme sync");
            snap("Light");
        }
        if(qEnvironmentVariableIsSet("LAB_RTT")){
            // Isolate one heartbeat at a time. Client::read is connected
            // before our observer. Theme pushes do not advance tx.last.
            c.timer.stop();
            QTest::qWait(40);
            QList<qint64> samples;
            for(int i=0;i<272;i++){
                QTest::qWait(6);
                if(c.stage!="live")qFatal("lost session before probe");
                auto previous=c.backend.tx.last;
                QEventLoop loop;
                QElapsedTimer clock;
                qint64 elapsed=0;
                QObject::connect(c.sock,&QSslSocket::readyRead,&loop,[&]{
                    if(c.backend.tx.last!=previous){
                        elapsed=clock.nsecsElapsed();
                        loop.quit();
                    }
                });
                QTimer::singleShot(250,&loop,&QEventLoop::quit);
                clock.start();
                c.send("h",0,0);
                loop.exec();
                if(!elapsed || c.stage!="live")qFatal("no probe acknowledgement");
                if(i>=16)samples.append(elapsed);
            }
            std::sort(samples.begin(),samples.end());
            qInfo()<<"heartbeat RTT (us), n=256, median"
                   <<(samples[127]+samples[128])/2000.0<<"p95"<<samples[243]/1000.0;
            c.timer.start();
        }
        auto old=c.token;
        c.send("k",29,1); c.send("b",0,1);
        c.timer.stop();
        expect("retry");expect("live");
        if(c.token!=old)qFatal("resume token");
        qInfo()<<"timeout + resume passed";
        c.sock->write("999999 k 30 1\n");
        expect("retry");expect("live");
        qInfo()<<"sequence guard passed";
        QFile lock(qEnvironmentVariable("TEST_LOCK"));
        if(!lock.open(QIODevice::WriteOnly))qFatal("lock");
        lock.close();expect("retry");qInfo()<<"lock signal passed";
        save();qApp->quit();
    });
}
