#include <algorithm>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

struct Spool { std::string id, material, color; int lo, hi; };
struct Job { std::string id, material, color; int need; };
constexpr int MaxCases=250000;
using Vec=std::vector<int>;
enum class State { no, yes, incomplete };

State solve(const std::vector<Job>& jobs,const std::vector<Spool>& spools,Vec& remaining,Vec& plan,
            std::size_t at,int& budget) {
    if(at==jobs.size()) return State::yes;
    if(!budget) return State::incomplete;
    --budget;
    const auto& j=jobs[at];
    std::vector<int> seen;
    for(std::size_t k=0;k<spools.size();++k) {
        const auto& s=spools[k];
        if(s.material!=j.material || s.color!=j.color || remaining[k]<j.need) continue;
        if(std::find(seen.begin(),seen.end(),remaining[k])!=seen.end()) continue;
        seen.push_back(remaining[k]);
        remaining[k]-=j.need;
        plan[at]=static_cast<int>(k);
        const auto state=solve(jobs,spools,remaining,plan,at+1,budget);
        if(state==State::yes) return state;
        remaining[k]+=j.need;
        if(state==State::incomplete) return state;
    }
    return State::no;
}

int value(const std::string& s) {
    if(s.empty() || s.size()>7 || s.find_first_not_of("0123456789")!=std::string::npos)
        throw std::runtime_error("expected bounded nonnegative integer grams");
    const int n=std::stoi(s);
    if(n>1000000) throw std::runtime_error("gram value exceeds 1000000");
    return n;
}
bool idOK(const std::string& s) {
    return !s.empty()&&s.size()<=48&&s.find_first_not_of(
      "0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_-")==std::string::npos;
}
int main(int argc,char** argv) {
    try {
        if(argc!=2) throw std::runtime_error("usage: spool-estimate-check PLAN");
        std::ifstream in(argv[1]); if(!in) throw std::runtime_error("could not open plan");
        std::vector<Job> jobs; std::vector<Spool> spools;
        std::map<std::string,bool> spoolIds,jobIds;
        std::string line; int row=0;
        while(std::getline(in,line)) {
            if(++row>1000 || line.size()>1024) throw std::runtime_error("input limit exceeded");
            if(line.find_first_not_of(" \t\r")==std::string::npos) continue;
            auto first=line.find_first_not_of(" \t\r"); if(line[first]=='#') continue;
            std::istringstream fields(line);
            std::vector<std::string> t; std::string w;
            while(fields>>w) t.push_back(w);
            try {
                if(t.size()<4||!idOK(t[1])||!idOK(t[2])||!idOK(t[3]))
                    throw std::runtime_error("invalid ID, material, or color");
                if(t[0]=="spool"&&t.size()==8) {
                    int g0=value(t[4]),g1=value(t[5]),w0=value(t[6]),w1=value(t[7]);
                    if(g0>g1||w0>w1||g1<w0) throw std::runtime_error("inconsistent weight bounds");
                    if(!spoolIds.emplace(t[1],true).second) throw std::runtime_error("duplicate spool");
                    spools.push_back({t[1],t[2],t[3],std::max(0,g0-w1),g1-w0});
                } else if(t[0]=="job"&&t.size()==7) {
                    int need=value(t[4])+value(t[5])+value(t[6]);
                    if(need==0) throw std::runtime_error("zero mass job");
                    if(!jobIds.emplace(t[1],true).second) throw std::runtime_error("duplicate job");
                    jobs.push_back({t[1],t[2],t[3],need});
                } else throw std::runtime_error("unrecognized record or wrong field count");
            } catch(const std::exception& e) {
                throw std::runtime_error("line "+std::to_string(row)+": "+e.what());
            }
        }
        if(!in.eof()) throw std::runtime_error("could not fully read plan");
        if(jobs.empty()||spools.empty()||jobs.size()>40||spools.size()>32)
            throw std::runtime_error("requires 1–40 jobs and 1–32 spools");
        std::sort(spools.begin(),spools.end(),[](const auto& a,const auto& b){return a.id<b.id;});
        std::sort(jobs.begin(),jobs.end(),[](const auto& a,const auto& b) {
            return a.need!=b.need ? a.need>b.need : a.id<b.id;
        });
        Vec lo,hi; for(const auto& s:spools){lo.push_back(s.lo);hi.push_back(s.hi);}
        Vec plan(jobs.size()); int budget=MaxCases;
        const auto lower=solve(jobs,spools,lo,plan,0,budget);
        auto upper=State::yes;
        if(lower!=State::yes){budget=MaxCases;upper=solve(jobs,spools,hi,plan,0,budget);}
        const char* status=lower==State::yes ? "FITS_CONSERVATIVELY" :
            upper==State::no ? "NO_FIT_EVEN_OPTIMISTIC" :
            upper==State::incomplete || lower==State::incomplete ? "SEARCH_INCOMPLETE" : "WEIGH_TO_CONFIRM";
        std::cout<<"status\t"<<status<<"\nspool\tid\tlower_g\tupper_g\n";
        for(const auto& s:spools) std::cout<<"spool\t"<<s.id<<"\t"<<s.lo<<"\t"<<s.hi<<"\n";
        if(lower==State::yes||upper==State::yes) {
            for(std::size_t i=0;i<jobs.size();++i)
                std::cout<<"assign\t"<<jobs[i].id<<"\t"<<spools[plan[i]].id<<"\t"<<jobs[i].need<<"\n";
            for(std::size_t i=0;i<spools.size();++i)
                std::cout<<"left\t"<<spools[i].id<<"\t"<<(lower==State::yes?lo[i]:hi[i])<<"\n";
        }
        return lower==State::yes ? 0 : 1;
    } catch(const std::exception& e) { std::cerr<<"spool-estimate-check: "<<e.what()<<"\n";return 2; }
}
