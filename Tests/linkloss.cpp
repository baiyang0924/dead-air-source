#include "common.hpp"
#include <thread>
using namespace tf::net;
int main(int argc,char** argv){
    const int n=clamp(argc>1?atoi(argv[1]):4,2,31);
    const bool sweep=argc>2&&std::string(argv[2])=="sweep";
    loadWorld();
    auto a=std::make_unique<Sim>();
    auto h=std::make_unique<Host>(*a);h->autoRestart=false;
    Settings conf;conf.port=0;conf.bind=0x7f000001u;conf.name="HOME";
    conf.rules.weather=Weather::Mixed;conf.rules.seed=184;conf.rules.seconds=3600;
    conf.rules.party=true;conf.rules.bots=false;conf.rules.capacity=64;conf.rules.maxHumans=n+1;
    check(h->open(conf,0),"open loopback");
    Address home{conf.bind,h->io.port};auto& w=a->world;
    auto fresh=w.digest();a->deploy(0,{});
    vector<std::unique_ptr<Sim>> sims;
    vector<std::unique_ptr<Remote>> clients;
    int clocks=0;
    auto impair=[](Channel& io){
        io.delay=.012;io.jitter=.009;io.loss=.065;
    };
    // Each simulated client must have its map in memory before joining.
    // Serial world construction for the other 30 machines must not hold up
    // the first peer's socket pump, particularly on the detailed campus.
    auto loaded=now();
    for(int i=0;i<n;++i)sims.push_back(std::make_unique<Sim>());
    printf("loaded %d independent maps in %.2fs\n",n,now()-loaded);fflush(stdout);
    auto add=[&](){
        int i=int(clients.size());
        auto r=std::make_unique<Remote>(*sims[i]);
        check(r->connect({home,0},"Client "+std::to_string(i+1)),"client");
        impair(r->io);
        clients.push_back(std::move(r));
    };
    auto pump=[&](int delay=5){
        h->step();
        for(int i=0;i<int(clients.size());i++){
            auto& r=*clients[i];Command c;
            if(clocks>1&&clocks<24)c.drive=.67f;
            if(clocks==52)c.pressed=Sidearm;
            if(clocks==111){c.pressed=Trigger;c.buttons=Fire;} // same edge as FieldLoop
            r.step(c);r.advance(STEP);r.s.world.effects.clear();r.s.world.partDirty.clear();
            if(!r.active)fprintf(stderr,"id=%d failure=%d connected=%d age=%.2f\n",i,int(r.fail),int(r.connected),now()-r.began);
            check(r.active,"client active");
        }
        if(clocks>0)clocks++;
        w.effects.clear();w.partDirty.clear();
        std::this_thread::sleep_for(std::chrono::milliseconds(delay));
    };
    auto all=[&](auto f){
        for(const auto& q:clients)if(!f(*q))return false;return true;
    };
    auto until=[&](double seconds,auto f,const char* msg){
        double start=now();
        do{
            pump();
            if(f()){printf("%s %.2fs\n",msg,now()-start);fflush(stdout);return;}
        }while(now()-start<seconds);
        for(auto& q:clients)printf("id %d ready %d seq %u applied %u/%zu hold %zu active %d round %u/%u\n",q->id,q->ready,q->seq,q->applied,w.changes.size(),q->hold.size(),q->active,q->round,h->match);
        fflush(stdout);check(false,msg);
    };
    auto allReady=[&](){return all([&](Remote& r){return r.ready&&r.connected&&r.round==h->match;});};
    auto allSpawned=[&](){return all([&](Remote& r){return a->players[r.id].alive()&&r.s.players[r.id].alive();});};
    auto exact=[&](){return all([&](Remote& r){return r.ready&&r.applied==w.changes.size()&&r.hold.empty();});};
    auto digest=[&](){
        U64 expected=w.digest();
        for(auto& q:clients)check(q->s.world.digest()==expected,"synchronized digest");
        printf("digest %llx, %d clients, %zu changes, %d settling events\n",expected,n,w.changes.size(),w.nResting);
    };
    impair(h->io);
    for(int i=0;i<n-1;++i)add();
    until(9,allReady,"initial join");
    check(h->count()==n,"initial population");
    for(auto& r:clients)r->deploy({1,4},-1);
    until(5,allSpawned,"initial deployment");
    clocks=1;
    for(int i=0;i<185;i++)pump();
    for(auto& q:clients){
        auto& p=a->players[q->id];
        check(p.slot==1,"reliable sidearm tap");
        printf("peer %d pistol %d/%d\n",p.id,p.ammo[1],p.kit.capacity(1));fflush(stdout);
        check(p.ammo[1]==p.kit.capacity(1)-1,"one trigger edge");
    }
    printf("input edges delivered exactly once\n");
    for(int i=1;i<int(w.lattice.size());i++){
        auto& list=w.lattice[i].ids;if(list.empty())continue;
        int k=list[list.size()/3];w.explode(w.parts[k].c,6.5f,630,17293+i);
    }
    for(int i:w.lattice[10].ids)if(w.parts[i].level==10)w.impact(i,w.parts[i].c,600,780);
    for(int i=0;i<160;++i)pump(3);
    a->tick=62*60;a->time=62;
    add();
    until(40,allReady,"late join during rain");
    clients.back()->deploy({2,8},-1);
    until(5,allSpawned,"late deployment");
    until(36,exact,"fill all damage gaps");
    digest();
    {auto other=std::make_unique<Sim>();auto extra=std::make_unique<Remote>(*other);
     check(extra->connect({home,0},"FULL"),"overflow request");
     until(6,[&](){extra->poll();return !extra->active;},"reject overflow");
     check(extra->fail==Full&&h->count()==n+1,"max human count");
    }
    for(int t:{113,221,425,560,645}){
        a->tick=t*60;a->time=float(t);
        for(int i=0;i<25;i++)pump();
        auto sky=a->rules.weatherAt(a->tick);
        check(all([&](Remote& r){auto v=r.s.rules.weatherAt(r.s.tick);return v.current==sky.current&&v.begin==sky.begin&&v.end==sky.end;}),"same weather state");
        printf("sky %d from %d to %d on every client\n",int(sky.current),sky.begin,sky.end);
    }
    h->io.loss=1;
    a->tick+=a->rules.weatherAt(a->tick).blendTicks()+30;
    check(a->rules.setForecast(Weather::Moon,2,a->tick),"change to moon during outage");
    // Exercise the heaviest edit while the host cannot transmit. Start
    // just before the visual cue, with the pre-existing damage preserved.
    if(sweep)w.setFinale(a->tick-Whiteout::IMPACT+6,true);
    auto start=now();
    while(now()-start<2.67)pump(11);
    if(sweep)check(w.swept>0&&w.razed<47,"outage overlaps sweep");
    check(all([](Remote& r){return r.rejoining;}),"short recovery");
    h->io.loss=.065;
    until(7,allReady,"reconnect after 2.67s dropout");
    if(sweep){
        until(90,[&](){return w.razed==47&&exact()&&all([&](Remote& r){
            return r.s.world.white.start==w.white.start&&r.s.world.razed==w.razed&&r.s.world.swept==w.swept;
        });},"full campus after dropped cue");
        printf("%d clients recovered %d buildings and %d edits after the blackout\n",n,w.razed,w.swept);
    }
    until(9,exact,"reconnected stream");
    check(h->count()==n+1,"reconnect count");
    until(6,[&](){return all([&](Remote& r){return r.s.rules.forecastStart==a->rules.forecastStart&&r.s.rules.weather==Weather::Moon&&r.s.rules.pace==2;});},"recover changed weather after blackout");
    digest();
    a->end(1);
    until(4,[&](){return all([](Remote& r){return r.s.phase==Phase::Results;});},"results");
    h->nextMatch();
    until(9,allReady,"next match");
    check(fresh==w.digest(),"map reset");
    if(sweep)check(!w.white.used()&&!w.swept&&all([](Remote& r){
        auto& v=r.s.world;return !v.white.used()&&!v.swept&&!v.razed;
    }),"no old finale in the next round");
    check(a->rules.weather==Weather::Mixed&&a->rules.forecastStart<0&&a->rules.pace==1,"forecast reset");
    digest();
    int dropped=h->io.dropped;
    for(auto& r:clients)dropped+=r->io.dropped;
    printf("host and %d remote players, dropped %d packets including full blackout, smoothed tick cost %.3f ms\n",n,dropped,h->workMs);
    h->io.loss=h->io.delay=h->io.jitter=0;
    for(auto& r:clients){r->io.loss=r->io.delay=r->io.jitter=0;r->disconnect();}
    h->poll();check(h->count()==1,"leave");h->shutdown();printf("PASS\n");
}
