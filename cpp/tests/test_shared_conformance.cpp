#include "protagonist/rcs01.hpp"
#include <cmath>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <sstream>
#include <string>
int main(){
 try{
  std::ifstream in(PROTAGONIST_VECTOR_FILE); if(!in)throw std::runtime_error("cannot open shared vector file");
  std::string line; std::size_t count=0;
  while(std::getline(in,line)){
   if(line.empty()||line[0]=='#')continue;
   std::istringstream row(line); double v[16]{}; for(double& x:v)if(!(row>>x))throw std::runtime_error("malformed vector row");
   protagonist::State s{v[0],v[1],v[2],v[3]};
   protagonist::Params p{v[4],v[5],v[6],v[7]};
   protagonist::State ef{v[8],v[9],v[10],v[11]}, ei{v[12],v[13],v[14],v[15]};
   const auto f=protagonist::forward(s,p), i=protagonist::inverse(f,p);
   if(protagonist::max_abs_error(f,ef)>2e-14||protagonist::max_abs_error(i,ei)>2e-14)throw std::runtime_error("shared vector mismatch");
   ++count;
  }
  if(count==0)throw std::runtime_error("no shared vectors loaded");
  std::cout<<"PASS: "<<count<<" shared RCS-01 conformance vectors\\n"; return 0;
 }catch(const std::exception&e){std::cerr<<"FAIL: "<<e.what()<<'\\n';return 1;}
}
