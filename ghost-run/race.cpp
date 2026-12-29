#include "race.h"
#include <algorithm>
#include <cstdio>
#include <sstream>
#include <iomanip>

namespace ghost_run {
bool Track::contains(Vec p)const {
   return p.x>=0&&p.x<W&&p.y>=0&&p.y<H&&road[int(p.y)*W+int(p.x)];
}
void Track::stroke(Vec a,Vec b,bool erase) {
   int steps=int((a-b).length()/3)+1;
   for(int i=0;i<=steps;i++){
      Vec p=a+(b-a)*(double(i)/steps);
      for(int y=-brushRadius;y<=brushRadius;y++){
         int row=int(p.y)+y;
         if(row<0||row>=H)continue;
         int dx=int(std::sqrt(brushRadius*brushRadius-y*y));
         int start=std::max(0,int(p.x)-dx),stop=std::min(W-1,int(p.x)+dx);
         if(start<=stop)std::fill(road.begin()+W*row+start,road.begin()+W*row+stop+1,!erase);
      }
   }
}
const char *Track::issue()const {
   for(int i=0;i<4;i++){
      for(int j=0;j<i;++j)if((gate[i]-gate[j]).length()<126)return "Spread the four markers farther apart";
      for(int y=-12;y<=12;y++)for(int x=-12;x<=12;x++)
         if(!contains(gate[i]+Vec{double(x),double(y)}))return "Place every marker inside the road";
   }
   // Flood the connected road so isolated checkpoints cannot start a race.
   auto open=road;
   std::vector<int> todo={int(gate[0].y)*W+int(gate[0].x)};
   for(size_t i=0;i<todo.size();i++){
      int k=todo[i];
      for(int n:{k-1,k+1,k-W,k+W}){
         if(n>=0&&n<W*H&&std::abs(n%W-k%W)<=1&&open[n]){open[n]=0;todo.push_back(n);}
      }
   }
   for(auto p:gate)if(open[int(p.y)*W+int(p.x)])return "Join all four markers with road";
   return nullptr;
}
std::string Track::replayName()const {
   uint64_t id=14695981039346656037ULL;
   for(auto b:road)id=(id^b)*1099511628211ULL;
   for(auto p:gate)id=(id^uint64_t(int(p.y)*W+int(p.x)))*1099511628211ULL;
   return "best-"+std::to_string(id)+".ghost";
}
void Race::reset(){
   car={track.gate[0],0}; velocity={}; ticks=0; next=1;
   run.reserve(Hz*30);
   hit=flash=0; keys={}; record=paused=finished=false;run.clear();run.push_back(car);
}
void Race::step(){
   if(paused||finished)return;
   constexpr double dt=1./Hz;
   double speed=velocity.length();
   double turn=double(keys.right)-double(keys.left);
   double targetSpeed=keys.gas?282.:keys.brake?-95.:0.;
   if(keys.pointer){
      Vec v=keys.target-car.p;
      double diff=std::remainder(std::atan2(v.y,v.x)-car.angle,6.283185307);
      turn=std::clamp(diff*3.4,-1.,1.);
      targetSpeed=std::min(285.,std::max(0.,(v.length()-6)*3.75))*std::max(0.,std::cos(diff*.85));
      if(v.length()<5)turn=0;
   }
   if(!ticks && !targetSpeed && !turn)return;
   car.angle+=turn*dt*(speed>12?3.65:3.1);
   Vec f=heading(car.angle),s=side(f);
   double along=dot(velocity,f),lateral=dot(velocity,s);
   double accel=keys.brake?435.:keys.pointer?380.:keys.gas?242.:142.;
   along+=std::clamp(targetSpeed-along,-accel*dt,accel*dt);
   velocity=f*along+s*(lateral*(1.-dt*(keys.pointer?12.:8.6)));
   Vec before=car.p;
   Vec to=before+velocity*dt;
   auto clear=[&](Vec p){
      for(int i=0;i<8;i++)if(!track.contains(p+heading(i*.78539816)*9))return false;
      return true;
   };
   if(clear(to))car.p=to;
   else{
      // Scrape the verge. Never tunnel across the island.
      if(clear({to.x,before.y}))car.p.x=to.x;
      else if(clear({before.x,to.y}))car.p.y=to.y;
      velocity=velocity*.52;hit=.32;
   }
   ++ticks;
   if(ticks>=Hz*300){reset();return;}
   hit=std::max(0.,hit-dt);flash=std::max(0.,flash-dt);
   run.push_back(car);
   if(next<=3 && (car.p-track.gate[next]).length()<56){++next;flash=.45;}
   Vec start=track.gate[0];
   if(next==4 && before.x<start.x && car.p.x>=start.x && std::abs(car.p.y-start.y)<55){
      finished=true;
      record=best.empty()||run.size()<best.size();
      if(record)best=run;
   }
}
std::string Race::save()const {
   std::ostringstream out;
   out<<"GR1 "<<best.size()<<'\n'<<std::fixed<<std::setprecision(3);
   for(auto& c:best)out<<c.p.x<<' '<<c.p.y<<' '<<c.angle<<'\n';
   return out.str();
}
void Race::restore(const char *data){
   best.clear();
   std::istringstream in(data);
   std::string id;int count;
   if(!(in>>id>>count)||id!="GR1"||count<2||count>Hz*300)return;
   std::vector<Pose> result(count);
   int gateIndex=1;
   Vec prev=track.gate[0];
   for(auto& c:result){
      if(!(in>>c.p.x>>c.p.y>>c.angle)||!std::isfinite(c.angle)||!track.contains(c.p)||(c.p-prev).length()>3.5)return;
      if(gateIndex<4&&(c.p-track.gate[gateIndex]).length()<56.1)++gateIndex;
      prev=c.p;
   }
   if(gateIndex==4&&(prev-track.gate[0]).length()<56)best.swap(result);
}
}
