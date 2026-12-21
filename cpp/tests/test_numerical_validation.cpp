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
void test_parameter_perturbation_finiteness(){
 const State s{0.31,-0.27,0.42,-0.19};const Params p{0.23,-0.18,0.14,-0.11};
 const double h=1e-6;double max_derivative=0;
 for(int k=0;k<4;++k){
  Params a=p,b=p;double* pa[]={&a.K,&a.L,&a.alpha,&a.beta};double* pb[]={&b.K,&b.L,&b.alpha,&b.beta};
  *pa[k]+=h;*pb[k]-=h;
  const auto fa=protagonist::forward(s,a),fb=protagonist::forward(s,b);
  for(int c=0;c<4;++c){const double d=(fa[c]-fb[c])/(2*h);require(std::isfinite(d),"non-finite parameter sensitivity estimate");max_derivative=std::max(max_derivative,std::abs(d));}
 }
 require(max_derivative>0,"parameter perturbation diagnostic produced no response");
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
  const double e=max_error(s,r),tol=5e-10*(1.0+scale);
  require(std::isfinite(e)&&e<tol,"RCS-01 scale profile exceeded relative/absolute tolerance");
 }
}
}
int main(){try{test_random_roundtrips();test_jacobian_structure();test_parameter_perturbation_finiteness();test_long_trajectory_reverse();test_scale_profiles();std::cout<<"PASS: Phase 03 numerical research profiles\n";return 0;}catch(const std::exception&e){std::cerr<<"FAIL: "<<e.what()<<"\n";return 1;}}
