#pragma once
#include <vector>
#include <string>
#include <cmath>
#include <cstdint>

namespace ghost_run {
constexpr int W=1280,H=720,Hz=120,brushRadius=51;
struct Vec {
   double x=0,y=0;
   Vec operator+(Vec b)const{return {x+b.x,y+b.y};}
   Vec operator-(Vec b)const{return {x-b.x,y-b.y};}
   Vec operator*(double s)const{return {x*s,y*s};}
   double length()const{return std::hypot(x,y);}
};
inline Vec heading(double a){return {std::cos(a),std::sin(a)};}
inline Vec side(Vec v){return {-v.y,v.x};}
inline double dot(Vec a,Vec b){return a.x*b.x+a.y*b.y;}
inline bool inside(int x,int y){return x>=0&&y>=0&&x<W&&y<H;}
struct Pose { Vec p; double angle=0; };
struct Track {
   std::vector<unsigned char> road=std::vector<unsigned char>(W*H,0);
   Vec gate[4]{};
   bool contains(Vec p)const;
   void stroke(Vec a,Vec b,bool erase);
   const char *issue()const;
   std::string replayName()const;
};
struct Controls {
   bool left=false,right=false,gas=false,brake=false,pointer=false;
   Vec target{};
};
struct Race {
   Track track;
   Pose car;
   Vec velocity;
   int ticks=0,next=1;
   bool finished=false,record=false,paused=false;
   double hit=0,flash=0;
   Controls keys;
   std::vector<Pose> run,best;
   void reset();
   void step();
   std::string save()const;
   void restore(const char *data);
};
std::vector<uint32_t> paintCoast(const Track& track);
}
