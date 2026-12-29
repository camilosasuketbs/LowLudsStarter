// A single baked landscape generated from the same mask the physics reads.
// The native window draws moving objects over this cached CA2 image.
#include "race.h"
#include <algorithm>
#include <array>
#include <execution>
#include <numeric>

namespace ghost_run {
namespace {
using Color=uint32_t;
Color mix(Color a,Color b,double t){
   int v=std::clamp(int(t*256),0,256);
   return 0xff000000u|((((a&0xff00ff)*(256-v)+(b&0xff00ff)*v)>>8)&0xff00ff)|
      ((((a&0xff00)*(256-v)+(b&0xff00)*v)>>8)&0xff00);
}
unsigned hash2(int x,int y){
   unsigned k=x*15819343u+y*735391u;
   k^=k>>16;k*=0x7feb352du;k^=k>>15;k*=0x846ca68bu;
   return k^(k>>16);
}
double noise(double x,double y){
   int i=int(std::floor(x)),j=int(std::floor(y));
   double u=x-i,v=y-j;
   u=u*u*(3-2*u);v=v*v*(3-2*v);
   return ((hash2(i,j)*(1-u)+hash2(i+1,j)*u)*(1-v)+(hash2(i,j+1)*(1-u)+hash2(i+1,j+1)*u)*v)/4294967295.;
}
struct Land {
   const Track& tr;
   std::vector<Color> rgb;
   std::vector<float> depth;
   explicit Land(const Track& t):tr(t),rgb(W*H),depth(W*H,200){}
   void disk(double x,double y,double r,Color c,double a=1){
      for(int j=std::max(0,int(y-r-1));j<=std::min(H-1,int(y+r+1));j++)
      for(int i=std::max(0,int(x-r-1));i<=std::min(W-1,int(x+r+1));i++){
         double dx=i-x,dy=j-y;
         double cover=r+.5-std::sqrt(dx*dx+dy*dy);
         if(cover<=0)continue;
         auto& p=rgb[j*W+i];p=mix(p,c,a*std::min(1.,cover));
      }
   }
   void line(Vec a,Vec b,double r,Color c,double alpha=1){
      int n=1+int((b-a).length());
      for(int j=0;j<=n;j++){
         auto p=a+(b-a)*(double(j)/n);disk(p.x,p.y,r,c,alpha);
      }
   }
   void palm(Vec p,double size,double rot){
      for(int shadow=1;shadow>=0;shadow--){
         Vec center=p+Vec{-10,13}*(shadow*size);
         line(p,center+Vec{1,-3},1.65*size,shadow?0x154446:0x9e692f,.7);
         for(int j=0;j<9;++j){
            auto f=heading(j*.698+rot),s=side(f);
            double span=size*(16+4*std::sin(j*7.7+rot));
            for(int k=0;k<16;k++){
               double t=k/16.;
               auto mid=center+f*(span*t)+s*(size*4*t*t);
               double w=(.4+3*std::sin(3.14*std::pow(t,.72)))*size;
               auto c=j%2?0x16754c:0x0d8462;
               for(int sideSign:{-1,1}){
                  auto end=mid+(s*sideSign+f*.63)*w;
                  auto col=sideSign<0?mix(c,0xc2e732,t*.78):mix(c,0x79bb2e,t*.65);
                  line(mid,end,.73,shadow?0x103d41:col,shadow?.34:1.);
               }
            }
         }
         disk(center.x,center.y,2.4*size,shadow?0x164340:0xeff780);
      }
   }
   void paint(){
      // Two chamfer sweeps approximate distance from either side of the shore.
      auto relax=[&](int i,int j,float d){depth[i]=std::min(depth[i],tr.road[i]!=tr.road[j]?.5f:depth[j]+d);};
      for(int pass:{1,-1}){
         for(int i=pass>0?0:W*H-1;i>=0&&i<W*H;i+=pass){
            int x=i%W,above=i-W*pass;
            if(x>0&&x<W-1)relax(i,i-pass,1);
            if(above>=0&&above<W*H){
               relax(i,above,1);
               if(x>0)relax(i,above-1,1.414f);
               if(x<W-1)relax(i,above+1,1.414f);
            }
         }
      }
      // The distance field is complete. Each row can now be shaded independently.
      std::array<int,H> rows;
      std::iota(rows.begin(),rows.end(),0);
      std::for_each(std::execution::par,rows.begin(),rows.end(),[this](int y){
         paintRow(y);
      });
      decorate();
   }
   void paintRow(int y){
      for(int x=0;x<W;x++){
         int k=y*W+x;
         double d=depth[k],grain=(hash2(x,y)%997)/996.;
         double broad=noise(x*.014,y*.014),n=noise(x*.068,y*.068);
         Color c;
         if(tr.road[k]){
            c=mix(0x343847,0x555162,.2+.5*broad+.23*n+.32*(grain-.5));
            if(std::abs(d-17)<4||std::abs(d-25)<3)c=mix(c,0x242639,.11);
            if(d<2)c=0xffeee0;
            if(d<1)c=0xada59a;
            Vec a=tr.gate[0];
            double dx=x-a.x,dy=y-a.y;
            if(std::abs(dx)<12&&std::abs(dy)<54)c=((x/6+y/6)%2)?0xfffbe9:0x161e31;
            if(dx>-128&&dx<-36&&std::abs(dy)<37){
               double q=std::fmod(dx+150,48);
               if(q<=2||((std::abs(dy)<3||std::abs(dy)>34)&&q<21))c=mix(c,0xffedd2,.54);
            }
         }else{
            double v=d-(broad-.5)*57-(n-.5)*12;
            if(d<7.2){
               // Diagonal red/white racing kerbs, angled along each local edge.
               double u=0;
               if(x>1&&x<W-2&&y>1&&y<H-2){
                  auto nx=depth[k+2]-depth[k-2],ny=depth[k+2*W]-depth[k-2*W];
                  u=std::abs(nx)>std::abs(ny)?y:x;
               }
               c=(int(u/13)%2)?0xfe583e:0xfff0cd;
               if(d>5)c=mix(c,0x452742,.29);
            }else if(d<10)c=mix(0x213e42,0x506741,grain);
            else if(v<30||d<15)c=mix(0x468953,0xcadc4d,broad*.48+n*.37+grain*.18);
            else if(v<35+grain*2)c=mix(0xd58948,0xffdc85,n);
            else if(v<57)c=mix(0xf1b85f,0xffedad,(v-27)/30+n*.4);
            else if(v<61+grain*3)c=mix(0xffeac3,0xf8ffff,(v-58)/4);
            else{
               double water=noise(x*.022,y*.19), rip=noise(x*.07,y*.40);
               c=mix(0x16dbc4,0x00649e,(v-67)/92+water*.14);
               c=mix(c,0x103976,(v-135)/80);
               c=mix(c,0xbbfff3,.18*std::max(0.,water+rip-.73));
               if(rip>.79&&water>.51)c=mix(c,0xc7fff7,.68);
               if(v<84)c=mix(c,0x8dfad5,(84-v)/26);
               if(std::abs(v-71+water*4)<1.1||std::abs(v-82)<.75)c=mix(c,0xe5fff2,.73);
            }
         }
         rgb[k]=0xff000000|c;
      }
   }
   void decorate(){
      for(int i=0;i<5100;++i){
         int x=hash2(i,13)%W,y=hash2(i,289)%H;
         double d=depth[x+y*W];
         if(tr.contains({double(x),double(y)})||d<16||d>33)continue;
         double r=2+hash2(9,i)%6;
         disk(x-2,y+3,r+1,0x233c3a,.47);
         disk(x,y,r,0x228763);
         disk(x+1,y-1,r*.78,i%3?0x63b942:0x9ac737);
         disk(x+2,y-2,r*.46,0xc4df4f);
      }
      // Small anchored sailboats and shadows.
      for(int i=0;i<30;++i){
         int x=hash2(53,i)%W,y=hash2(329,i)%H;
         if(depth[x+y*W]<104||tr.road[x+y*W])continue;
         Vec p{double(x),double(y)},v=heading(i*13.3),s=side(v);
         line(p-v*10+Vec{-4,6},p+v*11+Vec{-4,6},4,0x075a7d,.6);
         for(int j=-12;j<=14;j++){
            Vec q=p+v*j;disk(q.x,q.y,4.6-.018*j*j,0xfff9de);
         }
         line(p-v*6,p+v*4,2.6,0xb44628);
         line(p-s*4,p+s*4,1,0xfbe1ab);
         for(int j=0;j<12;j++){
            auto q=p+v*j;
            line(q-s*(4-j*.32),q+Vec{3,-5}*(1.-j/12.),.68,i%3?0xffeaac:0xff7643);
         }
      }
      for(int i=0;i<1150;i++){
         int x=hash2(22,i)%W,y=hash2(171,i)%H;
         if(tr.road[y*W+x]||depth[y*W+x]<26||depth[y*W+x]>46)continue;
         palm({double(x),double(y)},.65+(hash2(71,i)%63)/100.,i*.881);
      }
      // Shade the perimeter behind the on-track timing text.
      for(int y=0;y<H;y++)for(int x=0;x<W;x++){
         int k=y*W+x;
         double t=std::max(0.,std::max(1.-y/122.,1.-(H-y)/90.));
         rgb[k]=mix(rgb[k],0x081739,t*t*.95);
      }
   }
};
}
std::vector<uint32_t> paintCoast(const Track& tr){
   Land land(tr);land.paint();return std::move(land.rgb);
}
}
