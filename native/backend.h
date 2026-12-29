// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <QByteArray>
#include <QString>
#include <QRegularExpression>

#ifdef KEYBOARD_BLOOD
#include "tablet.h"
#endif

namespace base_wire {
inline auto dataOf(const QByteArray &s) {
    return reinterpret_cast<const uint8_t *>(s.constData());
}

struct Receiver {
#ifdef KEYBOARD_BLOOD
    KbReceiver rx{};
#else
    struct { unsigned expected=0, rate=0; qint64 bucket=0, seen=0; } rx;
#endif
    bool admit(qint64 now, bool resume, const QByteArray &line, const QByteArray &secret) {
#ifdef KEYBOARD_BLOOD
        return kb_admit(&rx, now, resume, dataOf(line), line.size(), dataOf(secret), secret.size()) == 1;
#else
        if(secret.isEmpty() || line != (resume ? "resume " : "pair ") + secret) return false;
        rx={1,0,now,now};
        return true;
#endif
    }
    enum Tick { Stop, Continue, Release, Expired };
    Tick tick(qint64 now,qint64 start,qint64 previous,qint64 deadline,bool live,bool unlocked) const {
#ifdef KEYBOARD_BLOOD
        return Tick(kb_tick(&rx,now,start,previous,deadline,live,unlocked));
#else
        if(!unlocked || now-previous>1200 || now-start>=28800000) return Stop;
        if(!live && now>=deadline) return Expired;
        return live && now-rx.seen>280 ? Release : Continue;
#endif
    }
    char decode(qint64 now,const QByteArray &line,int &a,int &b) {
#ifdef KEYBOARD_BLOOD
        return char(kb_decode(&rx,now,dataOf(line),line.size(),&a,&b));
#else
        if(now-rx.seen>280) return 0;
        if(now-rx.bucket>=1000) { rx.bucket=now; rx.rate=0; }
        if(++rx.rate>400) return 0;
        const auto parts=line.split(' ');
        if(parts.size()!=4 || parts[0]!=QByteArray::number(rx.expected++) || parts[1].size()!=1) return 0;
        bool okA=false,okB=false;
        a=parts[2].toInt(&okA);
        b=parts[3].toInt(&okB);
        if(!okA || !okB) return 0;
        rx.seen=now;
        return parts[1].at(0);
#endif
    }
};

struct Sender {
#ifdef KEYBOARD_BLOOD
    KbSender tx{};
#else
    struct { unsigned sequence=0; qint64 last=0; } tx;
#endif
    enum Reply { Invalid, Ready, Ack, Theme };
    Reply reply(qint64 now,bool auth,const QByteArray &line) {
#ifdef KEYBOARD_BLOOD
        return Reply(kb_reply(&tx,now,auth,dataOf(line),line.size()));
#else
        auto parts=line.split(' ');
        auto valid=[](QByteArray p) {
            return p=="-"||QRegularExpression("^[a-fA-F0-9]{18}$").match(QString::fromLatin1(p)).hasMatch();
        };
        if(auth && parts.size()==3 && parts[0]=="ready" && valid(parts[2]) &&
                QRegularExpression("^[a-f0-9]{64}$").match(QString::fromLatin1(parts[1])).hasMatch()) {
            tx={0,now};
            return Ready;
        }
        if(!auth && line=="ok") { tx.last=now; return Ack; }
        if(!auth && parts.size()==2 && parts[0]=="theme" && valid(parts[1])) return Theme;
        return Invalid;
#endif
    }
    static int retry(int failures,int jitter) {
#ifdef KEYBOARD_BLOOD
        return kb_retry(failures,jitter);
#else
        return failures<5 ? 300*(1<<failures)+jitter : 0;
#endif
    }
    // Buffer lifetime covers the synchronous QIODevice::write call.
    template<class Sink>
    bool send(qint64 now,qint64 queued,const QString &op,int a,int b,Sink sink) {
#ifdef KEYBOARD_BLOOD
        if(op.size()!=1) return false;
        uint8_t buf[32];
        int n=kb_encode(&tx,now,queued,op.at(0).toLatin1(),a,b,buf,sizeof buf);
        return n>0 && n<=int(sizeof buf) && sink(reinterpret_cast<const char*>(buf),n);
#else
        if(queued>2048 || now-tx.last>650) return false;
        auto bytes=QByteArray::number(++tx.sequence)+" "+op.toLatin1()+" "+QByteArray::number(a)+" "+QByteArray::number(b)+"\n";
        return sink(bytes.constData(),bytes.size());
#endif
    }
};
}

#ifdef KEYBOARD_CHARCONV
#include "charconv.h"
namespace wire = fast_wire;
#else
namespace wire = base_wire;
#endif
