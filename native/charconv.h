// SPDX-License-Identifier: GPL-2.0-or-later
// Fixed-buffer C++17 variant. Selected from backend.h.
#pragma once
#include <charconv>

namespace fast_wire {
inline bool valid(char op,int a,int b) {
    const bool edge=b==0 || b==1;
    switch(op) {
    case 'k': return edge && ((a>=1 && a<=68) || (a>=86 && a<=88) ||
                         a==97 || a==100 || (a>=102 && a<=111) || a==125);
    case 'b': return edge && (a==0 || a==1);
    case 'm': case 's': return a>=-2048 && a<=2048 && b>=-2048 && b<=2048;
    case 'h': case 'q': case 'r': return !a && !b;
    default: return false;
    }
}
struct Sender: base_wire::Sender {
    template<class Sink>
    bool send(qint64 now,qint64 queued,const QString &op,int a,int b,Sink sink){
        if(op.size()!=1 || now<tx.last || now-tx.last>650 || queued<0 || queued>2048 ||
           tx.sequence>=UINT32_MAX-1 || !valid(op[0].toLatin1(),a,b)) return false;
        char buf[32];
        auto seq=std::to_chars(buf,buf+10,++tx.sequence);
        if(seq.ec!=std::errc{}) return false;
        char *p=seq.ptr;
        *p++=' '; *p++=op[0].toLatin1(); *p++=' ';
        auto first=std::to_chars(p,buf+20,a);
        if(first.ec!=std::errc{}) return false;
        p=first.ptr; *p++=' ';
        auto last=std::to_chars(p,buf+31,b);
        if(last.ec!=std::errc{}) return false;
        p=last.ptr; *p++='\n';
        return sink(buf,p-buf);
    }
    Reply reply(qint64 now,bool auth,const QByteArray &line){
        if(!auth && line=="ok") { tx.last=now; return Ack; }
        return base_wire::Sender::reply(now,auth,line);
    }
};
struct Receiver: base_wire::Receiver {
    char decode(qint64 now,const QByteArray &line,int &a,int &b){
        if(line.size()<7 || line.size()>126 || now<rx.seen || now-rx.seen>280 ||
           !rx.expected || rx.expected==UINT32_MAX) return 0;
        bool reset=now-rx.bucket>=1000;
        if(!reset && rx.rate>=400) return 0;
        auto p=line.constData(), end=p+line.size();
        auto number=[&](auto &v){
            auto start=p;
            auto r=std::from_chars(p,end,v);
            p=r.ptr;
            if(r.ec!=std::errc{}) return false;
            if(*start=='-') { if(v==0) return false; ++start; }
            return *start!='0' || p==start+1;
        };
        unsigned seq=0;
        if(!number(seq) || seq!=rx.expected || end-p<4 || p[0]!=' ' || p[2]!=' ') return 0;
        char op=p[1]; p+=3;
        if(!number(a) || p==end || *p++!=' ' || !number(b) || p!=end || !valid(op,a,b)) return 0;
        if(reset){ rx.rate=0; rx.bucket=now; }
        ++rx.rate; ++rx.expected; rx.seen=now;
        return op;
    }
};
}
