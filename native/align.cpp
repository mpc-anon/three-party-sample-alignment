// Independent research implementation of the supplied three-party protocol.
// Third-party cryptographic operations are provided by volePSI/libOTe.
#include "volePSI/Paxos.h"
#include "volePSI/RsOpprf.h"
#include "volePSI/GMW/Gmw.h"
#include "libOTe/TwoChooseOne/Iknp/IknpOtExtSender.h"
#include "libOTe/TwoChooseOne/Iknp/IknpOtExtReceiver.h"
#include "cryptoTools/Crypto/RandomOracle.h"
#include "cryptoTools/Common/CuckooIndex.h"
#include "coproto/Socket/AsioSocket.h"
#include <algorithm>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <set>
#include <thread>
#include <sys/resource.h>
using namespace volePSI;
using oc::block;
using oc::PRNG;
using oc::u64;
using Socket=coproto::Socket;
using Clock=std::chrono::steady_clock;
using Blocks=std::vector<block>;
template<class T> void tx(Socket& s,T& v){macoro::sync_wait(s.send(v));}
template<class T> void rx(Socket& s,T& v){macoro::sync_wait(s.recv(v));}
void sendblocks(Socket& s,Blocks& v){
 // An rvalue span is only enqueued by coproto. Flush before v can be destroyed
 // or modified, especially the ordinary party's refreshed OKVS vector.
 macoro::sync_wait(s.send(oc::span<block>(v)));macoro::sync_wait(s.flush());
}
void recvblocks(Socket& s,Blocks& v){macoro::sync_wait(s.recv(oc::span<block>(v)));}
std::string hex(block b){std::ostringstream s; for(unsigned i=0;i<16;++i)s<<std::hex<<std::setw(2)<<std::setfill('0')<<unsigned(b.get<oc::u8>(i));return s.str();}
block unhex(const std::string& h){if(h.size()!=32)throw std::runtime_error("128-bit lowercase hex identifier required");block b;for(unsigned i=0;i<16;++i)b.set<oc::u8>(i,std::stoul(h.substr(2*i,2),nullptr,16));return b;}
Blocks load(const std::string& path){std::ifstream f(path);if(!f)throw std::runtime_error("input unavailable");Blocks v;std::set<std::string> seen;for(std::string h;std::getline(f,h);){if(h.empty())continue;if(!seen.insert(h).second)throw std::runtime_error("duplicate input");v.push_back(unhex(h));}return v;}
Socket connect(int port,bool server){std::string a="127.0.0.1:"+std::to_string(port);if(server)return coproto::asioConnect(a,true);for(int j=0;;++j){try{return coproto::asioConnect(a,false);}catch(...){if(j>999)throw;std::this_thread::sleep_for(std::chrono::milliseconds(10));}}}
struct Stats{
 std::string mode;int role;u64 entries=0, calls=0;std::vector<std::pair<std::string,double>> phases;
 void phase(const std::string& s,Clock::time_point t){phases.emplace_back(s,std::chrono::duration<double>(Clock::now()-t).count());}
};
// Domain separation makes the batch index part of an OPPRF key. Every logical
// (batch,set-element) pair is materialized. Chunking bounds memory, NOT work.
block tagged(const char* domain,u64 k,block x){oc::RandomOracle h(16);h.Update(domain,std::strlen(domain));h.Update(k);h.Update(x);block out;h.Final(out);return out;}
Blocks bopprf(bool sender,Socket& s,Blocks& own,u64 queryCount,u64 setCount,PRNG& prng,u64 threads,u64 maxEntries,const char* domain,Stats& stats){
 Blocks out(queryCount);
 const u64 width=std::max<u64>(1,setCount);
 const u64 chunk=std::max<u64>(1,maxEntries/width);
 for(u64 start=0;start<queryCount;start+=chunk){
  u64 len=std::min(chunk,queryCount-start), count=len*width;
  if(sender){
   Blocks keys(count),values(count);
   for(u64 k=0;k<len;++k){out[start+k]=prng.get();for(u64 j=0;j<width;++j){
    // An empty sender set uses a separate, unreachable dummy-key namespace.
    keys[k*width+j]=setCount?tagged(domain,start+k,own[j]):tagged("empty-set-dummy",start+k,oc::ZeroBlock);
    values[k*width+j]=out[start+k];
   }}
   RsOpprfSender op;macoro::sync_wait(op.send(len,keys,oc::span<block>(values),prng,threads,s));
  }else{
   Blocks q(len),v(len);for(u64 k=0;k<len;++k)q[k]=tagged(domain,start+k,own[start+k]);
   RsOpprfReceiver op;macoro::sync_wait(op.receive(count,q,oc::span<block>(v),prng,threads,s));
   std::copy(v.begin(),v.end(),out.begin()+start);
  }
  ++stats.calls;stats.entries+=count;
 }
 return out;
}
struct Layout{
 block seed;u64 n;
 std::vector<u64> mapping;
 std::vector<u64> hashIndex;
 Blocks queries;
 Layout(u64 inputSize):n(inputSize){}
 u64 slots()const{oc::CuckooIndex<> c;c.init(std::max<u64>(8,n),40,0,3);return c.mNumBins;}
 void build(Blocks& items,PRNG& prng){
  seed=prng.get();oc::CuckooIndex<> c;c.init(std::max<u64>(8,n),40,0,3);
  if(n)c.insert(items,seed);
  Blocks hh(items.size());oc::AES(seed).hashBlocks(items,hh);oc::Matrix<oc::u32> where(items.size(),3);if(n)c.computeLocations(hh,where);
  queries.resize(c.mNumBins);hashIndex.resize(c.mNumBins,0);mapping.resize(n);
  for(u64 i=0;i<c.mBins.size();++i){auto& b=c.mBins[i];if(b.isEmpty())queries[i]=prng.get();else{if(where(b.idx(),b.hashIdx())!=i)throw std::runtime_error("cuckoo location invariant failed");queries[i]=items[b.idx()];hashIndex[i]=b.hashIdx();mapping[b.idx()]=i;}}
 }
};
// Optional concrete refinement: receiver cuckoo bins, sender three locations.
// Alpha is independent per BIN; mask/ROT/GMW arrays use this same bin order.
// This refines Fig.7 and is not silently substituted for the literal listing.
Blocks bucket_opprf(bool sender,Socket& s,Blocks& own,Layout& layout,PRNG& prng,u64 threads,const char* domain,Stats& stats){
 const auto nb=layout.slots();Blocks out(nb);
 if(sender){
  for(auto& a:out)a=prng.get();
  oc::CuckooIndex<> c;c.init(std::max<u64>(8,layout.n),40,0,3);
  Blocks hashed(own.size());oc::AES(layout.seed).hashBlocks(own,hashed);
  oc::Matrix<oc::u32> loc(own.size(),3);if(own.size())c.computeLocations(hashed,loc);
  Blocks keys,values;keys.reserve(3*own.size()+1);values.reserve(3*own.size()+1);
  for(u64 j=0;j<own.size();++j)for(u64 h=0;h<3;++h){
   auto bin=loc(j,h);
   keys.push_back(tagged(domain,3*bin+h,own[j]));values.push_back(out[bin]);
  }
  if(keys.empty()){keys.push_back(tagged("empty-set-dummy",0,oc::ZeroBlock));values.push_back(prng.get());}
  u64 count=keys.size();tx(s,count);RsOpprfSender op;macoro::sync_wait(op.send(nb,keys,oc::span<block>(values),prng,threads,s));stats.entries+=count;
 }else{
  Blocks q(nb);for(u64 i=0;i<nb;++i)q[i]=tagged(domain,3*i+layout.hashIndex[i],layout.queries[i]);
  u64 count;rx(s,count);RsOpprfReceiver op;macoro::sync_wait(op.receive(count,q,oc::span<block>(out),prng,threads,s));stats.entries+=count;
 }
 ++stats.calls;return out;
}
// A concrete bssPMT: programmable membership shares followed by GMW is-zero.
// Neither role reconstructs the bit. It adds a <=2^-128 random equality error.
oc::BitVector bsspmt(bool sender,Socket& s,Blocks& own,u64 nq,u64 ns,PRNG& prng,u64 threads,u64 cap,Stats& stats,Layout* layout){
 auto local=layout?bucket_opprf(sender,s,own,*layout,prng,threads,"bssPMT",stats):bopprf(sender,s,own,nq,ns,prng,threads,cap,"bssPMT",stats);
 oc::BitVector bits(nq);
 if(!nq)return bits;
 auto cir=isZeroCircuit(128);Gmw g;
 g.init(nq,cir,threads,sender?1:0,prng.get());
 g.setInput<block>(0,oc::MatrixView<block>(local.data(),nq,1));
 macoro::sync_wait(g.run(s));
 auto bytes=g.getOutputView(0);std::copy(bytes.begin(),bytes.begin()+bits.sizeBytes(),bits.data());
 return bits;
}
struct Okvs{
 Baxos b;u64 padded,threads;block columnSalt;
 Okvs(u64 n,u64 nt,block seed,block salt):padded(std::max<u64>(8,n)),threads(nt),columnSalt(salt){b.init(padded,1<<14,3,40,PaxosParam::GF128,seed);}
 u64 size(){return b.size()+1;}
 block column(block x){
  // Independent RO domain, salted after fixed inputs, separate from Baxos AES.
  const char* domain="align-okvs-independent-column-v1";oc::RandomOracle h(16);
  h.Update(domain,std::strlen(domain));h.Update(columnSalt);h.Update(x);block out;h.Final(out);return out;
 }
 Blocks encode(Blocks keys,Blocks values,PRNG& prng){
  while(keys.size()<padded){keys.push_back(prng.get());values.push_back(prng.get());}
  auto expected=values;
  // Uniform-fiber encoding on the extended map (H_x, rho(x)).
  // A deterministic right inverse is (Baxos::solve(v), 0).
  Blocks z(size());prng.get(z.data(),z.size());auto hz=decode(keys,z);
  for(u64 j=0;j<values.size();++j)values[j]=values[j]^hz[j];
  Blocks base(b.size());b.solve<block>(keys,values,base,nullptr,threads);
  Blocks d(size(),oc::ZeroBlock);std::copy(base.begin(),base.end(),d.begin());
  for(u64 j=0;j<d.size();++j)d[j]=d[j]^z[j];
  auto check=decode(keys,d);for(u64 j=0;j<check.size();++j)if(check[j]!=expected[j])throw std::runtime_error("OKVS encode correctness invariant failed");return d;
 }
 Blocks decode(Blocks& keys,Blocks& d){
  if(d.size()!=size())throw std::runtime_error("extended OKVS length mismatch");
  Blocks v(keys.size());if(keys.size())b.decode<block>(keys,v,oc::span<block>(d.data(),b.size()),threads);
  for(u64 j=0;j<keys.size();++j)v[j]=v[j]^column(keys[j]).gf128Mul(d.back());
  return v;
 }
 Blocks refresh(Blocks& keys,Blocks& d,PRNG& prng){return encode(keys,decode(keys,d),prng);}
};
void debuglabels(const std::string& dir,int role,Blocks& own,Blocks& labels){if(!std::getenv("ALIGN_DEBUG"))return;std::ofstream f(dir+"/debug-labels-P"+std::to_string(role)+".txt");for(u64 i=0;i<own.size();++i)f<<hex(own[i])<<' '<<hex(labels[i])<<'\n';}
int main(int argc,char** argv){
 try{
  // role mode run-directory nA nB nC base-port threads max-program-entries
  if(argc!=11)throw std::runtime_error("role mode directory nA nB nC port threads maxEntries backend required");
  int role=std::stoi(argv[1]);std::string mode=argv[2],dir=argv[3];
  if(role<1||role>3||(mode!="intersection"&&mode!="difference"))throw std::runtime_error("invalid role/mode");
  u64 nA=std::stoull(argv[4]),nB=std::stoull(argv[5]),nC=std::stoull(argv[6]);int port=std::stoi(argv[7]);
  u64 threads=std::stoull(argv[8]),cap=std::stoull(argv[9]);if(!threads||!cap)throw std::runtime_error("invalid resource setting");
  std::string backend=argv[10];if(backend!="literal"&&backend!="bucketed")throw std::runtime_error("invalid backend");bool bucketed=backend=="bucketed";Layout layout(nA);u64 wireN=bucketed?layout.slots():nA;
  auto own=load(dir+"/P"+std::to_string(role)+".txt");if(own.size()!=(role==1?nA:role==2?nB:nC))throw std::runtime_error("size mismatch");
  PRNG prng(oc::sysRandomSeed());Stats stats{mode,role};Socket s12,s13,s23;
  auto total=Clock::now();
  // All channels created in a fixed order. No process reads another role's file.
  if(role==1||role==2)s12=connect(port,role==1);
  if(role==1||role==3)s13=connect(port+1,role==1);
  if(role==2||role==3)s23=connect(port+2,role==2);
  stats.phase("connect",total);auto core=Clock::now();Blocks r1(wireN,oc::ZeroBlock),r2(wireN,oc::ZeroBlock),r3(wireN,oc::ZeroBlock);
  if(mode=="intersection"){
   auto t=Clock::now();block hashseed,columnSalt;
   if(role==1){hashseed=prng.get();columnSalt=prng.get();tx(s12,hashseed);tx(s13,hashseed);tx(s12,columnSalt);tx(s13,columnSalt);}else if(role==2){rx(s12,hashseed);rx(s12,columnSalt);}else{rx(s13,hashseed);rx(s13,columnSalt);}
   Okvs okvs(std::max({nA,nB,nC}),threads,hashseed,columnSalt);Blocks d(okvs.size());
   Blocks labels;
   if(role==1){
    labels.resize(nA);for(auto& v:labels)v=prng.get();auto d1=okvs.encode(own,labels,prng);block seed=prng.get();PRNG p3(seed);Blocks d3(d.size());p3.get(d3.data(),d3.size());
    for(u64 j=0;j<d.size();++j)d[j]=d1[j]^d3[j];sendblocks(s12,d);tx(s13,seed);
   }else if(role==2){recvblocks(s12,d);auto fresh=okvs.refresh(own,d,prng);Blocks d3(d.size());recvblocks(s23,d3);for(u64 j=0;j<d.size();++j)d[j]=fresh[j]^d3[j];labels=okvs.decode(own,d);
    std::set<std::string> seen;for(auto x:labels)if(!seen.insert(hex(x)).second)throw std::runtime_error("duplicate reduced label; explicit abort");
   }else{block seed;rx(s13,seed);PRNG p3(seed);p3.get(d.data(),d.size());auto fresh=okvs.refresh(own,d,prng);sendblocks(s23,fresh);}
   stats.phase("correlated_okvs",t);t=Clock::now();
   if(role==1||role==2)debuglabels(dir,role,own,labels);
   if(bucketed){if(role==1){layout.build(labels,prng);tx(s12,layout.seed);}if(role==2)rx(s12,layout.seed);}
   if(role==1)r1=bucketed?bucket_opprf(false,s12,labels,layout,prng,threads,"intersection",stats):bopprf(false,s12,labels,nA,nB,prng,threads,cap,"intersection",stats);
   if(role==2)r2=bucketed?bucket_opprf(true,s12,labels,layout,prng,threads,"intersection",stats):bopprf(true,s12,labels,nA,nB,prng,threads,cap,"intersection",stats);
   stats.phase("bopprf",t);
  }else{
   // P2 and P3 establish fresh masks on their private pairwise channel.
   auto t=Clock::now();block seed;
   if(role==2){seed=prng.get();tx(s23,seed);}if(role==3)rx(s23,seed);
   if(bucketed){if(role==1){layout.build(own,prng);tx(s12,layout.seed);tx(s13,layout.seed);}if(role==2)rx(s12,layout.seed);if(role==3)rx(s13,layout.seed);}
   if(role==1)r1=bucketed?bucket_opprf(false,s12,own,layout,prng,threads,"difference-B",stats):bopprf(false,s12,own,nA,nB,prng,threads,cap,"difference-B",stats);
   if(role==2)r2=bucketed?bucket_opprf(true,s12,own,layout,prng,threads,"difference-B",stats):bopprf(true,s12,own,nA,nB,prng,threads,cap,"difference-B",stats);
   stats.phase("membership_B",t);t=Clock::now();
   if(role==1||role==3){
    auto bits=bsspmt(role==3,s13,own,wireN,nC,prng,threads,cap,stats,bucketed?&layout:nullptr);
    if(std::getenv("ALIGN_DEBUG")){std::ofstream df(dir+"/debug-bits-P"+std::to_string(role)+".txt");for(u64 k=0;k<wireN;++k)df<<int(bits[k])<<'\n';if(role==1){std::ofstream mf(dir+"/debug-mapping.txt");for(u64 k=0;k<nA;++k)mf<<(bucketed?layout.mapping[k]:k)<<'\n';}}
    stats.phase("bssPMT_C",t);t=Clock::now();
    if(wireN){
     if(role==3){oc::IknpOtExtSender ot;std::vector<std::array<block,2>> pair(wireN);macoro::sync_wait(ot.genBaseOts(prng,s13));macoro::sync_wait(ot.send(pair,prng,s13));for(u64 k=0;k<wireN;++k)r3[k]=pair[k][bits[k]];}
     else{oc::IknpOtExtReceiver ot;Blocks chosen(wireN);macoro::sync_wait(ot.genBaseOts(prng,s13));macoro::sync_wait(ot.receive(bits,chosen,prng,s13));for(u64 k=0;k<wireN;++k)r1[k]=r1[k]^chosen[k];}
    }
    stats.phase("ROT",t);
   }
   if(role==2||role==3){PRNG mask(seed);for(u64 k=0;k<wireN;++k){auto m=mask.get();if(role==2)r2[k]=r2[k]^m;else r3[k]=r3[k]^m;}}
  }
  auto t=Clock::now();u64 outputs=0;
  if(role==2)sendblocks(s12,r2);
  if(role==3&&mode=="difference")sendblocks(s13,r3);
  if(role==1){recvblocks(s12,r2);if(mode=="difference")recvblocks(s13,r3);std::ofstream f(dir+"/output.txt");for(u64 k=0;k<nA;++k){u64 j=bucketed?layout.mapping[k]:k;block z=r1[j]^r2[j]^r3[j];if(z==oc::ZeroBlock){f<<hex(own[k])<<'\n';++outputs;}}}
  stats.phase("reconstruct",t);
  // Completion barriers ensure slow roles and final traffic are included.
  int done=1;
  if(role==1){rx(s12,done);rx(s13,done);tx(s12,done);tx(s13,done);}else{Socket& s=role==2?s12:s13;tx(s,done);rx(s,done);}
  u64 sent=0,received=0;std::vector<Socket*> sockets;if(role==1||role==2)sockets.push_back(&s12);if(role==1||role==3)sockets.push_back(&s13);if(role==2||role==3)sockets.push_back(&s23);for(Socket* sock:sockets){sent+=sock->bytesSent();received+=sock->bytesReceived();}
  struct rusage usage;getrusage(RUSAGE_SELF,&usage);
  std::ofstream f(dir+"/P"+std::to_string(role)+".json");f<<std::setprecision(12)<<"{\"role\":"<<role<<",\"mode\":\""<<mode<<"\",\"core_seconds\":"<<std::chrono::duration<double>(Clock::now()-core).count()<<",\"total_seconds\":"<<std::chrono::duration<double>(Clock::now()-total).count()<<",\"sent_bytes\":"<<sent<<",\"received_bytes\":"<<received<<",\"peak_rss_kib\":"<<usage.ru_maxrss<<",\"program_entries\":"<<stats.entries<<",\"opprf_calls\":"<<stats.calls<<",\"phases\":{";
  for(u64 j=0;j<stats.phases.size();++j){if(j)f<<',';f<<'\"'<<stats.phases[j].first<<"\":"<<stats.phases[j].second;}f<<"}";if(role==1)f<<",\"output_count\":"<<outputs;f<<"}\n";
  return 0;
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
