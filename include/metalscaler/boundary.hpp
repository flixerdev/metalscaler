#pragma once
#include <vector>
#include <cstdint>
namespace metalscaler {
struct Boundary {
 bool retrieved,desc,swapDevice,referenceOwner,context,ordered,current,rawDevice,rawResource,comResource;
 bool oldSame()const{return retrieved && desc && rawDevice && rawResource;}
 bool canRead()const{return retrieved && desc && swapDevice && referenceOwner && context && ordered && current &&
      (!rawResource || comResource);}
};
struct Op {
 const char* kind;
 uint64_t src,dst,epoch;
 unsigned shader{},slot{},count{};
 uint64_t generation{};
};
struct Journal {
 static constexpr unsigned limit=4096;
 std::vector<Op> ops;
 bool lost{};
 uint64_t receiver{};
 void receive(uint64_t ctx){
    if(!ctx || (receiver && receiver!=ctx))lost=true;
    receiver=ctx;
 }
 void close(uint64_t ctx,uint64_t epoch){
    receive(ctx);
    for(const auto &op:ops) if(op.epoch!=epoch) lost=true;
 }
 void add(Op op){if(ops.size()==limit)lost=true; else ops.push_back(op);}
 void merge(const Journal &j){lost |= j.lost; for(auto op:j.ops)add(op);}
 int last(uint64_t dst,uint64_t epoch)const{
    if(!lost && dst && epoch)for(int i=int(ops.size())-1;i>=0;--i)
       if(ops[i].dst==dst && ops[i].epoch==epoch)return i;
    return -1;
 }
};
}
