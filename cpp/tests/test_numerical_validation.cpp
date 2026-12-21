#include "protagonist/rcs01.hpp"
#include "protagonist/rcs02.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
using protagonist::Params;
using protagonist::State;
using Matrix = std::array<std::array<double,4>,4>;
void require(bool ok,const std::string& message){if(!ok)throw std::runtime_error(message);}
double max_error(const State&a,const State&b){return protagonist::max_abs_error(a,b);}
Matrix jacobian(const State&s,const Params&p,bool rcs02){
 Matrix m{};
 for(std::size_t c=0;c<4;++c){
  State a=s,b=s; const double h=1e-6*(1.0+std::abs(s[c]));
  a[c]+=h;b[c]-=h;
  const State fa=rcs02?protagonist::rcs02_forward(a,p):protagonist::forward(a,p);
  const State fb=rcs02?protagonist::rcs02_forward(b,p):protagonist::forward(b,p);
  for(std::size_t r=0;r<4;++r)m[r][c]=(fa[r]-fb[r])/(2*h);
 }
 return m;
}
double determinant(Matrix a){
 double d=1.0;
 for(std::size_t c=0;c<4;++c){
  std::size_t pivot=c;
  for(std::size_t r=c+1;r<4;++r)if(std::abs(a[r][c])>std::abs(a[pivot][c]))pivot=r;
  if(std::abs(a[pivot][c])<1e-14)return 0.0;
  if(pivot!=c){std::swap(a[pivot],a[c]);d=-d;}
  const double q=a[c][c];d*=q;
  for(std::size_t r=c+1;r<4;++r){const double f=a[r][c]/q;for(std::size_t k=c+1;k<4;++k)a[r][k]-=f*a[c][k];}
 }
 return d;
}
State to_canonical(const State&s){return State{s[0],s[2],s[1],s[3]};}
Matrix canonical_jacobian(const State&s,const Params&p){
 const State q=to_canonical(s); Matrix m{};
 for(std::size_t c=0;c<4;++c){
  State a=q,b=q;const double h=1e-6*(1+std::abs(q[c]));a[c]+=h;b[c]-=h;
  const State fa=to_canonical(protagonist::rcs02_forward(to_canonical(a),p));
  const State fb=to_canonical(protagonist::rcs02_forward(to_canonical(b),p));
  for(std::size_t r=0;r<4;++r)m[r][c]=(fa[r]-fb[r])/(2*h);
 }
 return m;
}
double symplectic_residual(const Matrix&m){
 const double j[4][4]={{0,0,1,0},{0,0,0,1},{-1,0,0,0},{0,-1,0,0}};
 double worst=0;
 for(int r=0;r<4;++r)for(int c=0;c<4;++c){
  double v=0;for(int a=0;a<4;++a)for(int b=0;b<4;++b)v+=m[a][r]*j[a][b]*m[b][c];
  worst=std::max(worst,std::abs(v-j[r][c]));
 }
 return worst;
}
void test_random_roundtrips(){
 std::mt19937_64 rng(0x50524f5441474f4eULL);
 std::uniform_real_distribution<double> u(-3.0,3.0);
 double w1=0,w2=0;
 const std::array<Params,4> profiles{{{0.01,-0.015,0.2,-0.17},{0.15,0.12,-0.3,0.25},{0.4,-0.35,0.1,0.2},{0.8,0.6,-0.2,-0.15}}};
 for(const auto&p:profiles)for(int n=0;n<2500;++n){
  State s{u(rng),u(rng),u(rng),u(rng)};
  w1=std::max(w1,max_error(s,protagonist::inverse(protagonist::forward(s,p),p)));
  w2=std::max(w2,max_error(s,protagonist::rcs02_inverse(protagonist::rcs02_forward(s,p),p)));
 }
 require(w1<2e-10,"RCS-01 randomized round-trip tolerance exceeded");
 require(w2<2e-10,"RCS-02 randomized round-trip tolerance exceeded");
 std::cout<<"random round-trip worst: RCS01="<<w1<<" RCS02="<<w2<<"\n";
}
void test_jacobian_structure(){
 const std::array<State,5> samples{{{0.1,0.2,0.3,0.4},{-2.1,1.7,0.8,-3.2},{4,-4,2,-2},{0,0,0,0},{1.3,-0.7,2.2,0.9}}};
 const Params p{0.37,-0.29,0.31,-0.23};double det_error=0,sym_error=0;
 for(const auto&s:samples){
  det_error=std::max(det_error,std::abs(determinant(jacobian(s,p,false))-1.0));
  sym_error=std::max(sym_error,symplectic_residual(canonical_jacobian(s,p)));
 }
 require(det_error<3e-5,"RCS-01 finite-difference determinant profile failed");
 require(sym_error<5e-5,"RCS-02 canonical finite-difference symplectic profile failed");
 std::cout<<"Jacobian diagnostics: RCS01 |det-1|="<<det_error<<" RCS02 max|M'JM-J|="<<sym_error<<"\n";
}
using Sensitivity = std::array<std::array<double,4>,4>; // [parameter][output coordinate]
Sensitivity analytic_sensitivity01(const State&s,const Params&p){
 const double x=s[0],y=s[1],z=s[2];
 const double u=x+p.alpha*z, y1=y+p.K*std::sin(u), x1=x+y1;
 const double v=z+p.beta*x1, cv=std::cos(v), sv=std::sin(v);
 const std::array<double,4> dy{{std::sin(u),0.0,p.K*z*std::cos(u),0.0}};
 const std::array<double,4> dv{{p.beta*dy[0],0.0,p.beta*dy[2],x1}};
 Sensitivity out{};
 for(int k=0;k<4;++k){const double dw=(k==1?sv:0.0)+p.L*cv*dv[k];out[k]={{dy[k],dy[k],dw,dw}};}
 return out;
}
Sensitivity analytic_sensitivity02(const State&s,const Params&p){
 const double x=s[0],y=s[1],z=s[2],w=s[3];
 const double u=x+p.alpha*z, sa=std::sin(u), ca=std::cos(u);
 const double a=p.K*sa, ya=y+a, wa=w+p.alpha*a, xb=x+ya;
 const double v=z+p.beta*xb, sc=std::sin(v), cc=std::cos(v), kick=p.L*sc;
 const double yc=ya+p.beta*kick, wc=wa+kick;
 Sensitivity out{};
 for(int k=0;k<4;++k){
  const double dK=(k==0?1.0:0.0), dL=(k==1?1.0:0.0);
  const double da=dK*sa+p.K*ca*(k==2?z:0.0);
  const double dya=da, dwa=(k==2?a:0.0)+p.alpha*da, dxb=da;
  const double dv=p.beta*dxb+(k==3?xb:0.0);
  const double dc=dL*sc+p.L*cc*dv;
  const double dyc=dya+(k==3?kick:0.0)+p.beta*dc;
  const double dwc=dwa+dc;
  out[k]={{dxb,dyc,dwc,dwc}};
 }
 return out;
}
void test_parameter_sensitivity_against_finite_difference(){
 std::mt19937_64 rng(0x53454e5349544956ULL);
 std::uniform_real_distribution<double> u(-1.0,1.0);
 const double h=1e-6;double worst01=0.0,worst02=0.0;
 for(int n=0;n<128;++n){
  const State s{u(rng),u(rng),u(rng),u(rng)};
  const Params p{0.2*u(rng),0.2*u(rng),0.3*u(rng),0.3*u(rng)};
  const auto a1=analytic_sensitivity01(s,p),a2=analytic_sensitivity02(s,p);
  for(int k=0;k<4;++k){
   Params plus=p,minus=p;double* pp[]={&plus.K,&plus.L,&plus.alpha,&plus.beta};double* pm[]={&minus.K,&minus.L,&minus.alpha,&minus.beta};
   *pp[k]+=h;*pm[k]-=h;
   const State f1p=protagonist::forward(s,plus),f1m=protagonist::forward(s,minus);
   const State f2p=protagonist::rcs02_forward(s,plus),f2m=protagonist::rcs02_forward(s,minus);
   for(int j=0;j<4;++j){
    const double fd1=(f1p[j]-f1m[j])/(2*h),fd2=(f2p[j]-f2m[j])/(2*h);
    require(std::isfinite(fd1)&&std::isfinite(fd2),"non-finite parameter sensitivity estimate");
    worst01=std::max(worst01,std::abs(fd1-a1[k][j]));
    worst02=std::max(worst02,std::abs(fd2-a2[k][j]));
   }
  }
 }
 require(worst01<2e-8,"RCS-01 analytic parameter sensitivity disagrees with finite differences");
 require(worst02<2e-8,"RCS-02 analytic parameter sensitivity disagrees with finite differences");
 std::cout<<"parameter sensitivity max errors: RCS01="<<worst01<<" RCS02="<<worst02<<"\\n";
}
void test_long_trajectory_reverse(){
 const State initial{0.002,-0.001,0.0015,-0.0005};State s=initial;std::vector<Params> history;history.reserve(2048);
 for(int n=0;n<2048;++n){const double t=static_cast<double>(n);Params p{0.0008*std::sin(t*0.013),0.0007*std::cos(t*0.017),0.12*std::sin(t*0.003),0.1*std::cos(t*0.005)};history.push_back(p);s=protagonist::forward(s,p);require(protagonist::is_finite(s),"RCS-01 long forward trajectory became non-finite");}
 for(auto it=history.rbegin();it!=history.rend();++it)s=protagonist::inverse(s,*it);
 const double e=max_error(initial,s);require(e<2e-8,"RCS-01 2048-step reverse reconstruction tolerance exceeded");
 std::cout<<"2048-step changing-parameter reverse error="<<e<<"\n";
}
void test_scale_profiles(){
 const Params p{0.02,-0.015,0.07,-0.05};
 for(double scale:{1e-6,1.0,1e3,1e6}){
  const State s{0.31*scale,-0.27*scale,0.42*scale,-0.19*scale};
  const State r=protagonist::inverse(protagonist::forward(s,p),p);
  const State r2=protagonist::rcs02_inverse(protagonist::rcs02_forward(s,p),p);
  const double e=max_error(s,r),e2=max_error(s,r2),tol=5e-10*(1.0+scale);
  require(std::isfinite(e)&&e<tol,"RCS-01 scale profile exceeded relative/absolute tolerance");
  require(std::isfinite(e2)&&e2<tol,"RCS-02 scale profile exceeded relative/absolute tolerance");
 }
}
}
int main(){try{test_random_roundtrips();test_jacobian_structure();test_parameter_sensitivity_against_finite_difference();test_long_trajectory_reverse();test_scale_profiles();std::cout<<"PASS: Phase 03 numerical research profiles\n";return 0;}catch(const std::exception&e){std::cerr<<"FAIL: "<<e.what()<<"\n";return 1;}}
