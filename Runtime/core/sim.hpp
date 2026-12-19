#pragma once
#include "motion.hpp"
#include "climate.hpp"
#include "support.hpp"
namespace tf {
enum class Mode:U8 {Conquest,Breakthrough,TeamMatch};
enum class Role:U8 {Assault,Engineer,Support,Recon};
enum class Round:U8 {Pulse,Scatter,Arc,Pack,Heavy,Turret};
enum class Equipment:U8 {Firearm,Grenade,Launcher,Satchel,Detonator,Designator,Finale};
constexpr int VEHICLE_MG=25;
constexpr float RESPAWN_WAIT=6.f,RESCUE_TIME=6.f;
constexpr float OBJECTIVE_RADIUS=14.f;
enum class Device:U8 {Ammo,Medical,Sensor,Charge};
enum class Drive:U8 {Crawler,Infantry,Carrier,Rotor,Gunship,Scout,Jet};
constexpr int DRIVE_KINDS=int(Drive::Jet)+1;
constexpr int VEHICLE_PICK=FLAGS+PLAYERS;
constexpr float WRECK_FALL=12.f;
enum class Phase:U8 {Staging,Playing,Results};
enum Action:U32 {
 Fire=1,Zoom=2,Run=4,Jump=8,Duck=16,Prone=32,Reload=64,UseKey=128,
 Grenade=256,Gadget=512,Utility=1024,Ping=2048,Seat=4096,Primary=8192,Sidearm=16384,
 FireMode=32768,Skip=65536,Slide=131072,Brake=262144,LeanLeft=1u<<19,LeanRight=1u<<20,Service=1u<<21,Trigger=1u<<22,CallAir=1u<<23,CallFinale=1u<<24
};
enum Bonus:U16 {Shield=1,Infinite=2,NoSwap=4,Steady=8,Leap=16,Float=32,Speed=64,
 Endless=128,Amplify=256,AllKits=512};
constexpr U32 PRESS_MASK=Jump|Reload|UseKey|Grenade|Gadget|Utility|Ping|Seat|Primary|Sidearm|FireMode|Skip|Slide|Trigger|CallAir|CallFinale;
constexpr int GUNS=18;
struct Gun {
 const wchar_t *name,*family;
 int cap;
 float interval,damage,spread,recoil,velocity,gravity,fade,reload,pierce;
 int pellets,mode;
};
inline constexpr Gun arsenal[GUNS]={
 {L"湍流 A1",L"突击步枪",32,.090f,24,.0060f,.014f,340,11,60,1.84f,.66f,1,0},
 {L"云雀 D4",L"卡宾枪",28,.081f,21,.0070f,.013f,315,12,52,1.55f,.56f,1,0},
 {L"破晓 A7",L"突击步枪",24,.102f,30,.0048f,.022f,380,9,70,2.15f,.72f,1,2},
 {L"飞沫 K2",L"霰弹枪",8,.59f,15,.047f,.052f,162,18,22,2.45f,.28f,9,1},
 {L"蜂鸟 S2",L"冲锋枪",36,.061f,17,.010f,.011f,258,12,35,1.61f,.43f,1,0},
 {L"游隼 C1",L"卡宾枪",30,.088f,23,.0058f,.016f,330,12,54,1.74f,.6f,1,0},
 {L"萤火 S8",L"冲锋枪",48,.074f,19,.009f,.012f,237,15,38,2.04f,.45f,1,0},
 {L"棱镜 K6",L"霰弹枪",12,.32f,14,.055f,.04f,150,16,19,2.62f,.26f,8,0},
 {L"崖岸 L1",L"轻机枪",78,.098f,25,.0069f,.02f,335,11,63,3.62f,.72f,1,0},
 {L"湧潮 L5",L"轻机枪",110,.076f,21,.0085f,.018f,356,12,57,4.36f,.66f,1,0},
 {L"潮汐 A3",L"突击步枪",36,.106f,27,.0057f,.021f,370,10,65,2.15f,.69f,1,0},
 {L"海岬 M2",L"精确射手步枪",18,.235f,43,.0028f,.031f,422,9,86,2.24f,.85f,1,1},
 {L"远岚 M7",L"精确射手步枪",16,.265f,49,.0022f,.033f,455,9,94,2.32f,.89f,1,1},
 {L"银梭 R1",L"狙击步枪",6,1.02f,91,.0009f,.06f,560,7,130,2.84f,.96f,1,1},
 {L"星芒 R9",L"狙击步枪",8,.78f,76,.0014f,.047f,512,8,115,2.67f,.93f,1,1},
 {L"离岸 C5",L"卡宾枪",27,.086f,24,.0055f,.016f,363,10,68,1.88f,.63f,1,2},
 {L"浮标 P1",L"手枪",15,.152f,25,.009f,.021f,238,13,32,1.36f,.46f,1,1},
 {L"灯塔 P5",L"手枪",10,.205f,34,.0079f,.031f,265,15,43,1.51f,.54f,1,1}
};
struct Kit{
 U8 role=0,main=0,pistol=0,scope=0,muzzle=0,grip=0,mag=0;
 void normalize(bool unlock=true){
  role%=4;main%=16;
  if(!unlock&&main/4!=role)main=role*4+main%4;
  pistol%=2;scope%=3;muzzle%=3;grip%=3;mag%=3;
 }
 int gun(int slot=0)const{return slot?16+pistol:main;}
 int capacity(int slot=0)const{
  int n=arsenal[gun(slot)].cap;
  return !slot&&mag==1?n+max(2,n/3):n;
 }
 float reloadTime(int slot)const{
  float f=arsenal[gun(slot)].reload;return f*(slot?1.f:mag==2?.74f:mag==1?1.17f:1.f);
 }
 float magnify(int slot)const{return slot?1.31f:scope==1?2.45f:scope==2?4.65f:1.45f;}
};
struct Rules{
 Mode mode=Mode::Conquest;Weather weather=Weather::Clear;
 int map=0,capacity=64,maxHumans=32,roleMask=15,limit=0,seconds=0;
 bool bots=true,party=false;
 U32 seed=340512;
 // Only the host writes these values. Repeated in every snapshot so a
 // dropped update or a player joining late needs no weather event history.
 int forecastStart=-1,pace=1;
 Weather departure=Weather::Clear;
 void normalize(){
  mode=Mode(U8(mode)%3);weather=Weather(U8(weather)%U8(Weather::Count));map=clamp(map,0,2);
  capacity=clamp(capacity,2,64);maxHumans=clamp(maxHumans,1,capacity);
  forecastStart=clamp(forecastStart,-1,60*3600);pace=clamp(pace,0,2);
  if(int(departure)>=SKY_COUNT)departure=Weather::Clear;
  roleMask&=15;if(!roleMask)roleMask=15;seconds=clamp(seconds,0,3600);limit=clamp(limit,0,3000);
 }
 SkyState weatherAt(int tick)const{
  using W=Weather;
  if(forecastStart<0)return skyAt(weather,seed,tick,pace);
  if(tick<forecastStart)return {departure,departure,0,forecastStart};
  W first=departure;
  if(weather==W::Showers&&first!=W::Rain&&first!=W::AfterRain)first=W::Clear;
  auto h=skyAt(weather,scramble(seed^U32(forecastStart+1)),tick-forecastStart,pace,first);
  if(!h.begin)h.previous=departure;
  h.begin+=forecastStart;
  if(h.end)h.end+=forecastStart;
  return h;
 }
 bool setForecast(Weather next,int rate,int tick){
  if(next>=Weather::Count||rate<0||rate>2||tick<0||tick>60*3600)return false;
  auto now=weatherAt(tick);
  // Complete the current blend before applying another one. While paused
  // at its exact first tick a selection can still be changed freely.
  if(tick>now.begin&&tick<now.begin+now.blendTicks())return false;
  departure=(tick==now.begin&&now.blendTicks())?now.previous:now.current;
  weather=next;pace=rate;forecastStart=tick;return true;
 }
 int pointCount()const{return mode==Mode::Conquest?FLAGS:SECTORS;}
 int target()const{
  if(limit)return limit;
  if(mode==Mode::Conquest)return 480;
  if(mode==Mode::TeamMatch)return 420;
  // The attacking side spends tickets on redeployments only. Fewer slots
  // means fewer simultaneous returns from the 15-18 second reinforcement wait.
  return capacity<=8?36:capacity<=16?96:capacity<=32?164:capacity<=48?210:240;
 }
 int duration()const{return seconds?seconds:mode==Mode::TeamMatch?600:900;}
};
struct Command{
 float yaw=0,pitch=0,drive=0,strafe=0;
 U32 buttons=0,pressed=0;
 bool held(U32 b)const{return (buttons&b)!=0;}
 bool tap(U32 b)const{return (pressed&b)!=0;}
 void clampInput(){
  if(!std::isfinite(yaw)||!std::isfinite(pitch)||!std::isfinite(drive)||!std::isfinite(strafe))*this={};
  yaw=std::remainder(yaw,TAU);pitch=clamp(pitch,-1.505f,1.505f);
  drive=clamp(drive,-1.f,1.f);strafe=clamp(strafe,-1.f,1.f);
  pressed&=PRESS_MASK;
 }
};
struct Scores {int kills=0,deaths=0,points=0,revives=0,caps=0,assists=0;};
struct Player:Body{
 bool active=false,human=false,ready=false,aim=false,fired=false,heldFire=false;
 int id=0,team=0,squad=0,vehicle=-1,seat=0,target=-1,prevHitter=-1,lastHitter=-1;
 int slot=0,style=0,burst=0,spawnChoice=-1,lag=0,reinforceTick=0;
 int ammo[2]={0,0},reserve[2]={0,0},grenades=2,special=2;
 Equipment equipped=Equipment::Firearm;
 float raiseTime=0,commitTime=0,recovery=0,lean=0,jumpBuffer=0,coyote=0;
 bool queuedUse=false,releaseFirst=false;
 int nextSupport=0;
 float supportAxis=0;
 V markedCenter{};
 U8 markedPattern=0;
 bool remoteReady=false,remoteOut=false;
 Kit kit;Scores stats;
 float yaw=0,pitch=0,hp=0,kick=0,sway=0,delay=0,load=0,injury=0,shield=0,dead=0,tag=0,spotDelay=0;
 float rescueCD=0,revivedCD=0,gadgetCD=0,toolCD=0,footPhase=0,hitFlash=0,tookAngle=0,stun=0,healGlow=0;
 U16 mods=0;
 U8 moveScale=10;
 bool alive()const{return active&&hp>0;}
 bool down()const{return active&&!alive()&&dead>RESPAWN_WAIT&&vehicle<0;}
 bool deploying()const{return !alive()&&!down()&&dead>0;}
 bool carrying()const{return equipped!=Equipment::Firearm;}
 bool launcher()const{return equipped==Equipment::Launcher;}
 bool satchel()const{return equipped==Equipment::Satchel;}
 bool detonator()const{return equipped==Equipment::Detonator;}
 bool finale()const{return equipped==Equipment::Finale;}
 bool console()const{return finale()||designating();}
 bool designating()const{return equipped==Equipment::Designator;}
 bool throwable()const{return satchel()||equipped==Equipment::Grenade;}
 float raiseDuration()const{return finale()?.63f:launcher()?.76f:detonator()?.50f:designating()?.51f:satchel()?.54f:.40f;}
 float commitDuration()const{return finale()?1.45f:launcher()?.15f:detonator()?.32f:designating()?.19f:satchel()?.37f:.29f;}
 void stow(){equipped=Equipment::Firearm;raiseTime=commitTime=recovery=0;queuedUse=false;}
 void resetMotion(){lean=jumpBuffer=coyote=slide=0;stow();releaseFirst=false;}
 V leanOffset()const{return right(yaw)*(lean*.435f)-UP*(lean*lean*.105f);}
 V eyes()const{return Body::eyes()+leanOffset();}
 bool effect(Bonus b)const{return (mods&b)!=0;}
 int gun()const{return kit.gun(slot);}
 const Gun& spec()const{return arsenal[gun()];}
 V dir()const{return forward(yaw+sway,pitch+kick);}
 V chest()const{return p+UP*(height*.61f)+leanOffset()*.49f;}
};
struct Vehicle {
 bool valid=false,bonus=false;
 int id=0,team=0,home=0;
 int occup[3]={-1,-1,-1};
 Drive kind=Drive::Crawler;
 V p{},spawn{},vel{};
 float yaw=0,pitch=0,roll=0,turret=0,tilt=0,speed=0,hp=0,wheels=100,mount=100,
     cooldown=0,wreck=0,smoke=0,travel=0,lastCrash=0;
 int weapon=0,shells=0,belt=0;
 float vacant=0,unavailable=0,machineCD=0,switchCD=0,recoil=0,rattle=0,service=0;
 int maxHp()const{constexpr int values[]={880,430,220,265,325,166,215};return values[int(kind)];}
 int shellCapacity()const{constexpr int values[]={18,32,45,20,36,14,14};return values[int(kind)];}
 int beltCapacity()const{constexpr int values[]={300,240,180,180,260,220,260};return values[int(kind)];}
 int stock()const{return weapon?belt:shells;}
 float cycle()const{return weapon?machineCD:cooldown;}
 int controller()const{return occup[1]>=0?occup[1]:occup[0];}
 bool stocked()const{return shells>=shellCapacity()&&belt>=beltCapacity();}
 void restock(){shells=shellCapacity();belt=beltCapacity();service=0;}
 void resetMount(){weapon=0;machineCD=cooldown=switchCD=recoil=rattle=0;restock();}
 static constexpr float serviceTime=5.f;
 bool atBase(V homeBase)const{return (p-homeBase).len2()<sq(22.f)||(home==team&&(p-spawn).len2()<sq(6.f)&&!bonus);}
 bool canRestock(V homeBase)const{return !stocked()&&atBase(homeBase)&&vel.len2()<.25f&&smoke<=0&&cooldown<=0&&machineCD<=0;}
 float cadence()const{
  if(weapon)return jet()?.054f:kind==Drive::Scout?.063f:.084f;
  constexpr float values[]={2.04f,.64f,.32f,.93f,.41f,.78f,.43f};return values[int(kind)];
 }
 int seats()const{return jet()?1:kind==Drive::Scout||kind==Drive::Gunship?2:3;}
 bool hasSeat()const{for(int i=0;i<seats();i++)if(occup[i]<0)return true;return false;}
 float cruise()const{return kind==Drive::Scout?36.f:kind==Drive::Gunship?28.f:jet()?72.f:31.f;}
 float sideSpeed()const{return kind==Drive::Scout?16.f:kind==Drive::Gunship?12.f:13.f;}
 float mainVelocity()const{return jet()?178.f:kind==Drive::Crawler?103.f:91.f;}
 V bore()const{return forward(turret,tilt);}
 V mountOrigin()const{
  if(jet())return p+UP*1.14f+forward(yaw,pitch)*4.68f;
  if(rotor())return p+UP*.97f+forward(yaw)*(kind==Drive::Scout?1.52f:2.11f);
  // Vehicle artwork is in centimetres. Use its hull pivot, trunnion,
  // local bore offset and elevation so the visible barrel and fire agree.
  const bool heavy=kind==Drive::Crawler,small=kind==Drive::Carrier;
  float turn=heavy?-.11519f:small?-.525f:-.336f;
  float slide=heavy?1.83242f:small?.175f:.5208f;
  float rise=heavy?1.73444f:small?2.5389f:2.11428f;
  float boreHeight=heavy?.096f:small?.0395f:.13f;
  return p+forward(yaw)*turn+UP*rise+forward(turret)*slide+
         (UP*std::cos(tilt)-forward(turret)*std::sin(tilt))*boreHeight+
         right(turret)*(heavy?.0106f:0.f);
 }
 V port(bool mg)const{return mountOrigin()+(mg?right(turret)*.355f+UP*.14f:V{});}
 float tubeLength(bool mg)const{return mg?.62f:kind==Drive::Crawler?3.37f:kind==Drive::Infantry?1.8635f:rotor()?1.52f:.623f;}
 V muzzle(bool mg)const{return port(mg)+bore()*tubeLength(mg);}
 bool rotor()const{return kind==Drive::Rotor||kind==Drive::Gunship||kind==Drive::Scout;}
 bool jet()const{return kind==Drive::Jet;}
 bool air()const{return rotor()||jet();}
 bool live()const{return valid&&hp>0;}
 bool empty()const{return occup[0]<0&&occup[1]<0&&occup[2]<0;}
 V dims()const{
  if(jet())return {2.56f,1.47f,5.34f};
  if(kind==Drive::Scout)return {1.01f,1.33f,2.92f};
  if(kind==Drive::Gunship)return {1.45f,1.58f,3.81f};
  return kind==Drive::Carrier?V{1.1f,1.12f,2.58f}:rotor()?V{1.19f,1.51f,3.46f}:kind==Drive::Infantry?V{1.28f,1.13f,3.41f}:V{1.625f,1.21f,3.48f};}
 V center()const{return p+UP*dims().y;}
 Footprint hull(V q,float ang)const{
  V d=dims();return {q+UP*(d.y+.1f),{d.x,d.y-.14f,d.z},ang};
 }
};
struct Point {
 V p{};float progress=0;
 int owner=-1; int units[2]={0,0}; bool enabled=true;
 bool contested()const{return units[0]>0&&units[1]>0;}
};
struct Bullet {
 V pos,vel;int from=-1,gun=0,last=-1;
 Round type=Round::Pulse;
 float damage=0,gravity=0,ttl=0,travel=0,radius=0,power=0;
 U32 seed=0;
};
struct Pack {Device kind;V p;int owner;float life;float pulse=0;int vehicle=-1;V offset{};};
struct LogEntry{int from,to,weapon;float time;};
struct Telemetry{
 int shots=0,hits=0,revives=0,resupply=0,scans=0,repairs=0,carHits=0,carDeaths=0;
 int crushed=0,vehicleUse=0,repaths=0,navUpdates=0,spawned=0,flagChanges=0,breaches=0,badPosition=0;
 int blast=0,grenades=0,covered=0,rescues=0;
 int rockets=0,thrown=0,detonations=0,calls=0,payloads=0,landed=0;
 int buildingImpacts=0,buildingPasses=0;
 std::array<int,256> impactGroup{};
 int stairPlans=0,stairReturns=0,stairInterrupts=0;
 array<int,MAX_VEH> terrainHits{};
 array<float,PLAYERS> upperTime{};
 array<float,PLAYERS> distance{},indoors{},driveTime{},idle{},worstIdle{};
};
struct Brain {
 Command cmd;
 int target=-1,goal=-1,ride=-1,revive=-1;
 float orderUntil=0,rideUntil=0,airHeight=0,airCheck=0,orbit=0,avoidUntil=0;
 V detour{},landing{};
 float padUntil=0;
 float breakAway=0,laneYaw=0;
 float rethinkDrive=0,reverseUntil=0,blockedFor=0,blockedSide=0,parking=0;
 float nextScan=0,desiredTurn=0,desiredSpeed=0,lastHeading=0;
 int failedTurns=0;
 V flight{};
 V objective{},last{},cover{};
 float slowUntil=0,avoidRide=0,escape=0,rethink=0,aimAge=0,bias=0,stuck=0,courage=0,coverTime=0,patrol=0,offCourse=0,evade=0;
 vector<V> path;
 size_t cursor=0;
 int nav=0;
 int visit=-1;
 float nextVisit=0,visitLimit=0,lastProgress=0,distLeft=1e5f;
 vector<V> tour;
 size_t stop=0;
};
struct Nav {
 static constexpr int NX=897,NZ=641,N=NX*NZ;
 vector<U8> solid,cost,mark,pristineSolid,pristineCost;
 vector<U8> room,pristineRoom,traffic;
 vector<int> markedTraffic;
 vector<float> roof;
 float clearance(V p,float radius)const;
 vector<int> parent,g,visited,closed,work;
 struct Field {int origin=-1;vector<U16> steps;};
 array<array<Field,FLAGS>,2> fields;
 void prepare(const array<Point,FLAGS>& points,int count);
 bool corridor(int& start,int end,bool car,vector<V>& out)const;
 int epoch=0,version=0;size_t consumed=0;
 Nav();
 int idx(V p)const{return clamp(int(std::round(p.z+HD)),0,NZ-1)*NX+clamp(int(std::round(p.x+HW)),0,NX-1);}
 V pos(int i)const{return {float(i%NX)-HW,0,float(i/NX)-HD};}
 void rebuild(const World& w);
 void update(const World& w);
 void fill(const World& w,int id);
 int nearest(int i,bool vehicle)const;
 bool open(int i,bool vehicle)const;
 bool line(int a,int b,bool vehicle)const;
 vector<V> find(V a,V b,bool vehicle=false);
 vector<V> road(const Vehicle& v,const array<Vehicle,MAX_VEH>& fleet,V goal);
 bool internal(const World& w,int house,V a,V b,vector<V>& path)const;
};
struct Sim {
 World world;Nav nav;
 Rules rules;Rng rng;
 Phase phase=Phase::Staging;
 int winner=-1,tick=0,stage=0,roundId=0;
 int score[2]={},controlled[2]={};
 float time=0,bleed[2]={},flagTime=0;
 array<Player,PLAYERS> players{};
 array<Vehicle,MAX_VEH> vehicles{};
 array<Point,FLAGS> points{};
 array<Command,PLAYERS> input{};
 array<Brain,PLAYERS> brains{};
 array<array<V,PLAYERS>,16> history{},historicLean{};
 array<array<float,PLAYERS>,16> historicHeight{};
 vector<Bullet> bullets;
 vector<Pack> devices;
 array<Sortie,2> flights{};
 int teamReady[2]{},aiRequest[2]{};
 std::deque<LogEntry> kills;
 Telemetry metrics;
 int localId=-1;
 int vehicleCursor=BASE_VEH;
 Sim();
 void start(Rules config,int human=0,bool run=true);
 void setHuman(int id,bool human);
 void layout(const Rules& config,array<V,2>& bases,array<V,FLAGS>& flags)const;
 void stageMap();
 void initVehicles();
 bool landingPad(const Vehicle& aircraft,V& pad)const;
 void deploy(int id,Kit kit,int at=-1);
 void spawn(int id);
 V spawnPoint(int id,int choice);
 int availableSpawn(const Player& p,int choice)const;
 int teamSize(int team)const;
 int humanCount()const;
 void update();
 void objectives();
 void end(int team);
 void modify(int target,U16 flags,int speed);
 void move(Player& p,const Command& c,float dt,bool prediction=false);
 void stepPlayer(Player& p,Command c);
 void interact(Player& p);
 void useGear(Player& p,const Command& c);
 bool heldEquipment(Player& p,const Command& c);
 float clearLean(const Player& p,float desired)const;
 void stepPacks();
 bool requestPass(Player& p,V point,float angle,U8 pattern=0);
 Sortie preview(const Player& p)const;
 int supportWait(const Player& p)const;
 void airStep();
 void clearCharges(int id);
 void fire(Player& p);
 void stepShots();
 bool advance(Bullet& b,float dt,int historyOffset);
 void damage(int target,float amount,int by,int source,V origin);
 void boom(V pos,float r,float power,int by,int source,V dir={},bool dig=true);
 void revive(int who,int by);
 void scan(Player& p,V center,float radius);
 void heal(Player& p,float amount);
 void replenish(Player& p,bool full);
 int nearestRide(const Player& p,float distance=3.65f)const;
 int closestDown(const Player& p,float radius=2.65f)const;
 bool enter(int id,int v,int seat=-1);
 void exit(int id,bool force=false);
 void switchSeat(int id);
 void damageVehicle(int id,float amount,int from,V point);
 void updateVehicle(Vehicle& v);
 void separateOccupants();
 void spawnVehicle(int id,int kind);
 void mountFire(Vehicle& v,Player& p);
 Command ai(int id);
 void decide(Player& p,Brain& b);
 int decideGoal(int id)const;
 int findRide(const Player& p,bool atBase)const;
 void fly(Player& p,Brain& b,Command& c,Vehicle& v);
 void flyWing(Player& p,Brain& b,Command& c,Vehicle& v);
 void jetMotion(Vehicle& v,const Command& c);
 void route(Player& p,Brain& b,V goal,bool driving);
 void aiDrive(Player& p,Brain& b,Command& c);
 void roadDrive(Player& p,Brain& b,Command& c,Vehicle& v);
 bool levelTrip(Player& p,Brain& b,int house,V destination);
 bool stairStep(Player& p,Brain& b,Command& c);
 void fx(Effect e){world.effects.push_back(e);}
};
inline const wchar_t* modeText(Mode m){return m==Mode::Conquest?L"征服":m==Mode::Breakthrough?L"突破":L"团队死斗";}
inline const wchar_t* driveText(Drive d){
 constexpr const wchar_t* arr[]={L"磐石 · 主战坦克",L"玄甲 · 步兵战车",L"飞渡 · 轮式运输车",L"雨燕 · 通用直升机",L"玄蜂 · 武装直升机",L"雀隼 · 侦察直升机",L"岚锋 · 喷气歼击机"};return arr[int(d)];
}
inline const wchar_t* roleText(int i){
 constexpr const wchar_t* arr[]={L"突击",L"工程",L"支援",L"侦察"};return arr[i%4];
}
inline const wchar_t* mapText(int i,Mode mode=Mode::Conquest){
 if(i==0&&mode!=Mode::Conquest)return L"中线";
 constexpr const wchar_t* arr[]={L"全校区",L"西线",L"东线"};return arr[i%3];
}
} // tf
