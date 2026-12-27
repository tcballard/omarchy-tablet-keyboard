// Only for a disposable desktop. Never install this executable.
#define KEYBOARD_TEST
#include "../native/host.cpp"
extern "C" int input_held();
void labHost(Host &h,QQmlApplicationEngine &e){
    auto w=qobject_cast<QQuickWindow*>(e.rootObjects().first());
    const auto dir=qEnvironmentVariable("LAB_OUT");
    if(dir.isEmpty() || qEnvironmentVariableIsEmpty("TEST_LOCK"))qFatal("Test paths missing");
    QObject::connect(&h,&Host::changed,&h,[&,w,dir]{
        qInfo()<<"host"<<h.stage<<h.info<<"held"<<input_held();
        if(h.stage=="waiting" && input_held())qFatal("stuck input");
        if(h.stage=="pair"){
            // Private pipe to test driver
            QTextStream(stdout)<<h.code<<" "<<h.stamp<<Qt::endl;
        }
        if(h.stage=="live")QTimer::singleShot(100,&h,[w,dir,&h]{if(h.stage=="live")w->grabWindow().save(dir+"/Keyboard-Receiver.png");});
    });
    QTimer::singleShot(170,&h,[&]{h.start("127.0.0.1");if(h.stage!="pair")qFatal("cannot start");});
}
