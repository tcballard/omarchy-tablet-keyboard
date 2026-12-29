// SPDX-License-Identifier: GPL-2.0-or-later
#include "backend.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
#include <cstring>

using namespace wire;
#define CHECK(x) do { if(!(x)){ std::fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x); std::abort(); } } while(0)
static const QByteArray pin="12345678", token(64,'a');
static void connectPair(Sender &tx, Receiver &rx) {
    CHECK(rx.admit(0,false,"pair "+pin,pin));
    CHECK(tx.reply(0,true,"ready "+token+" -")==Sender::Ready);
}
static void checks() {
    Sender tx;
    Receiver rx;
    CHECK(!rx.admit(0,false,"pair 11111111",pin));
    CHECK(!rx.admit(0,true,"resume "+token+"0",token));
    CHECK(!tx.reply(0,true,"ok"));
    CHECK(!tx.reply(0,false,"ready "+token+" -"));
    CHECK(!tx.reply(0,true,"ready "+token+"0 -"));
    CHECK(!tx.reply(0,true,"ready "+token+" #fff"));
    connectPair(tx,rx);
    CHECK(tx.reply(0,false,"theme 1234567890aAbBcCdD")==Sender::Theme);
    CHECK(tx.reply(0,false,"ok")==Sender::Ack);
    CHECK(!tx.reply(0,false,"theme aabbcc"));
    CHECK(rx.tick(280,0,0,0,true,true)==Receiver::Continue);
    CHECK(rx.tick(281,0,0,0,true,true)==Receiver::Release);
    CHECK(rx.tick(50,0,0,50,false,true)==Receiver::Expired);
    CHECK(rx.tick(50,0,0,100,true,false)==Receiver::Stop);
    CHECK(rx.tick(1201,0,0,3000,false,true)==Receiver::Stop);
    CHECK(rx.tick(28800000,0,28799999,0,true,true)==Receiver::Stop);
    CHECK(tx.retry(0,0)==300 && tx.retry(4,150)==4950 && tx.retry(5,0)==0);
    int a=0,b=0;
    CHECK(!rx.decode(0,"2 k 1 1",a,b));
    CHECK(rx.admit(0,true,"resume "+token,token));
    CHECK(rx.decode(0,"1 k 1 1",a,b)=='k' && a==1 && b==1);
    CHECK(!rx.decode(0,"1 k 1 1",a,b));
    auto discard=[](const char *,qsizetype){ return true; };
    CHECK(!tx.send(0,2049,"h",0,0,discard));
    CHECK(!tx.send(651,0,"h",0,0,discard));
    CHECK(tx.send(650,2048,"h",0,0,discard));
    connectPair(tx,rx);
    for(int i=1;i<=400;++i)
        CHECK(rx.decode(i*2,QByteArray::number(i)+" h 0 0",a,b)=='h');
    CHECK(!rx.decode(900,"401 h 0 0",a,b));
    connectPair(tx,rx);
    CHECK(!rx.decode(281,"1 h 0 0",a,b));
#if defined(KEYBOARD_BLOOD) || defined(KEYBOARD_CHARCONV)
    connectPair(tx,rx);
    for(auto bad:{"","0 k 1 1","01 k 1 1","1 k 69 0","1 k 125 2","1 k 1 1 ",
                  "1 b 2 1","1 m 2049 1","1 s 0 -2049","1 q 0 1","1 h -0 0",
                  "1 h 0 +0","1 m 1 -","1 m 1 999999999999999999999","1 x 2 3",
                  "1 m 0  0","1 m -999999999999999999999 2","1 s 1 2\n"}) {
        CHECK(!rx.decode(0,bad,a,b));
#ifdef KEYBOARD_BLOOD
        CHECK(blood_last_trap_code()==0);
#endif
    }
    CHECK(!rx.decode(0,QByteArray("1 k 1 1\0",8),a,b));
    CHECK(!rx.decode(0,QByteArray(127,'0'),a,b));
    CHECK(!tx.send(0,0,"k",69,0,discard));
    CHECK(rx.rx.expected==1 && tx.tx.sequence==0);
#endif
#ifdef KEYBOARD_BLOOD
    uint8_t small[31];
    CHECK(!kb_encode(&tx.tx,0,0,'k',1,1,small,sizeof small));
    CHECK(blood_last_trap_code()==0);
#endif
}

struct Event { QString op; int a,b; };
static const Event events[]={
    {"k",42,1},{"k",35,1},{"k",35,0},{"k",42,0},{"m",1,-1},{"m",-2048,2048},
    {"b",0,1},{"m",37,4},{"b",0,0},{"s",0,-42},{"s",0,0},{"b",1,1},{"b",1,0},
    {"h",0,0},{"r",0,0},{"k",125,1},{"k",125,0},{"m",-3,8},{"s",9,0},{"s",0,0}
};
// Same app entry points and copy into a QByteArray on both paths. Advance
// simulated time 5 ms per event to avoid timing the network or sleeps.
static uint64_t replay(unsigned count,bool verify) {
    Sender tx;
    Receiver rx;
    connectPair(tx,rx);
    uint64_t checksum=0;
    for(unsigned i=0;i<count;++i){
        const auto &e=events[i%std::size(events)];
        const qint64 now=i*5LL;
        QByteArray frame;
        CHECK(tx.send(now,0,e.op,e.a,e.b,[&](const char *p,qsizetype n){
            frame=QByteArray(p,n);
            return true;
        }));
        if(verify){
            CHECK(frame==QByteArray::number(i+1)+" "+e.op.toLatin1()+" "+QByteArray::number(e.a)+" "+QByteArray::number(e.b)+"\n");
        }
        CHECK(frame.endsWith('\n'));
        frame.chop(1);
        int a=0,b=0;
        auto op=rx.decode(now,frame,a,b);
        CHECK(op==e.op.at(0).toLatin1() && a==e.a && b==e.b);
        if(op=='h') CHECK(tx.reply(now,false,"ok")==Sender::Ack);
        checksum=checksum*31+op+a*13+b;
    }
    return checksum;
}
int main(int argc,char **argv) {
    checks();
    replay(20000,true);
    if(argc==1){ puts("PASS protocol and 20000 byte-exact frames"); return 0; }
    CHECK(argc==2 && !std::strcmp(argv[1],"--bench"));
    constexpr unsigned n=500000;
    auto start=std::chrono::steady_clock::now();
    auto result=replay(n,false);
    auto elapsed=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-start);
    // Linux ru_maxrss can inherit the Python launcher's peak across exec.
    std::ifstream status("/proc/self/status");
    std::string key;
    long peak=0;
    while(status >> key) {
        if(key=="VmHWM:") { status >> peak; break; }
        std::getline(status,key);
    }
    CHECK(peak>0);
    std::printf("%.3f %ld %llu\n",elapsed.count()/n,peak,(unsigned long long)result);
}
