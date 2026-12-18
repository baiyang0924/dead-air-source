#pragma once
#include "transport.hpp"
#include <fstream>
#include <filesystem>
namespace tf::net {
struct Settings{
 Rules rules{};
 string name="Tidefront",password;
 U16 port=SERVER_PORT;
 U32 bind=0;
 std::filesystem::path resultsFile;
};
// Include recent unacknowledged edges with each control. The recorded
// trigger state belongs to that edge, not the later retransmission.
constexpr int INPUT_WINDOW=16;
struct PressEdge{U32 bits=0;double stamp=0;};
struct Peer{
 std::deque<U32> pendingPresses;
 bool taken=false,alive=false,triggerLatched=false;
 RouteId dest{};
 U64 token=0,nonce=0;
 string name;
 double seen=0,lastHello=0,lastScenery=0,lastAction=0,lastControl=0,lastStats=0;
 U32 tx=0,acked=0,input=0,press=0,action=0;
 int id=-1;StatsLine ping;
 array<U32,PLAYERS> sentHash{},sentAt{};
 array<U32,MAX_VEH> vhash{},vat{};
 array<double,64> pingSent{};
 U32 pingNum=0,pongNum=0;
};
struct Host{
 Sim& s;Channel io;Settings config{};
 array<Peer,PLAYERS> peers{};
 array<string,PLAYERS> names{};
 int human=-1;U32 frame=0,match=1;U64 listing=0;
 double endAt=0;
 bool autoRestart=true,started=false;
 U32 lastRequest=0;
 U16 teamMods[2]={};int teamSpeed[2]={10,10};
 int joins=0,reconnects=0,timeouts=0,denied=0,modEvents=0;
 double workMs=0;
 int loadTier=0;
 explicit Host(Sim& sim):s(sim){}
 bool open(Settings settings,int localId=-1);
 void send(RouteId address,const Data&);
 void header(Data&,Peer&);
 void announce(Peer&);
 void join(RouteId src,Data&);
 void reject(RouteId src,Reason r,U64 nonce);
 void poll();
 void handle(Peer&,Data&);
 void step(bool run=true);
 void serve(Peer&,size_t from);
 void snapshot(Peer&);
 void actors(Peer&);
 void motors(Peer&);
 void scoreboard(Peer&);
 void supplies(Peer&);
 void effects(Peer&,size_t first);
 void changes(Peer&);
 void setMods(int target,U16 bits,int speed,int by);
 void nextMatch();
 void kick(int id);
 void saveResult(std::string_view reason);
 void shutdown();
 int count()const;
};
struct PendingAction{U32 id;Request kind;Kit kit;int a,b,c;};
struct ControlFrame {U32 seq=0;Command c;};
struct Tween{V dest{},vel{};float yaw=0,pitch=0;U32 at=0;};
struct MotorTween{V dst{};float yaw=0,turret=0;U32 at=0;};
struct Remote {
 Sim& s;Channel io;
 RoomId room{};RouteId server{};
 string name,password;U32 protocol=PROTOCOL;
 int preferredTeam=-1;
 array<string,PLAYERS> names{};
 array<Tween,PLAYERS> tween{};
 array<MotorTween,MAX_VEH> vtween{};
 array<int,PLAYERS> latency{};
 bool active=false,connected=false,ready=false,rejoining=false;
 Reason fail=None;
 U64 nonce=0,token=0;
 U32 round=0,lastTick=0,lastStats=0,lastScore=0,lastVehicles=0,lastSupplies=0,lastFX=0;
 U32 seq=0,applied=0,expected=0,initialTarget=0,ack=0,pressSeq=0,nextAction=0,remotePing=0;
 double began=0,seen=0,helloSent=0,lastCtrl=0,lastReq=0,nextTry=0,lastEvent=0;
 array<double,256> times{};
 std::deque<PressEdge> presses;
 std::deque<PendingAction> requests;
 std::deque<ControlFrame> inputs;
 std::map<U32,vector<Change>> hold;
 Command current{};StatsLine latencyLine{};
 U32 probes=0,received=0;
 int id=-1,modBy=-1,rejoins=0,corrections=0,dupes=0,lostWindows=0;
 V visualError{};
 explicit Remote(Sim& sim):s(sim){}
 bool connect(RoomId destination,string nickname,string pass={});
 void send(const Data&);
 void poll();
 void accept(Data&);
 void hello();
 void recv(Data&);
 void sendControl(Command c);
 void step(Command c={});
 void advance(float dt);
 void queue(Request kind,int a=0,int b=0,int c=0,Kit kit={});
 void deploy(Kit kit,int at){queue(Choose,at,0,0,kit);}
 void sendRequest();
 void own(Data&,U32 tick);
 void updateOthers(Data&,U32 tick);
 void motors(Data&,U32 tick);
 void scenery(Data&);
 void score(Data&,U32 tick);
 void fx(Data&,U32 tick);
 void applyBlock(U32 index,const vector<Change>& list);
 void disconnect();
 void reset(U32 match,Rules config,int who);
 void retry();
};
struct Advertised{
 Address dest{};StatsLine line;
 string title;int users=0;bool locked=false,compatible=true;
 Rules rules;U32 mask=0;U64 listing=0;double lastSeen=0;
};
struct Browser{
 Channel io;vector<Advertised> rows;
 vector<Address> targets;
 array<double,12> sent{};
 double next=0;int round=0;U64 key=0;
 bool running=false;
 void scan(vector<Address> extras={},bool lan=true);
 void tick();
};
string reasonString(Reason r);
} // tf::net
