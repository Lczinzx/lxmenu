#include <iostream>
#include <stdexcept>
#include <thread>
#include <condition_variable>
#include <vector>
#include "../../src/core/backend/OrderedCallbacks.hpp"
#include "core/backend/FiberPool.hpp"
void check(bool ok,const char* name){if(!ok)throw std::runtime_error(name);std::cout<<"PASS "<<name<<'\n';}
int main(){
 using namespace YimMenu;OrderedCallbacks queue;std::vector<int> edits;
 auto add=[&](std::function<void()> job){if(queue.Push(std::move(job)))FiberPool::Push([&]{queue.Drain();});};
 add([&]{edits.push_back(1);});add([&]{edits.push_back(2);});add([&]{edits.push_back(3);});
 check(FiberPool::jobs.size()==1,"outfit actions schedule a single worker");
 FiberPool::RunNext();check(edits==std::vector<int>{1,2,3},"rapid outfit edits and save keep click order with a LIFO pool");
 add([&]{edits.push_back(4);add([&]{edits.push_back(6);});});add([&]{edits.push_back(5);});FiberPool::RunNext();
 check(edits==std::vector<int>{1,2,3,4,5,6}&&FiberPool::jobs.empty(),"reentrant action runs after already queued actions without a second worker");
 std::mutex gate;std::condition_variable signal;bool entered=false,resume=false;
 add([&]{std::unique_lock lock(gate);entered=true;signal.notify_one();signal.wait(lock,[&]{return resume;});edits.push_back(7);});
 std::thread worker([]{FiberPool::RunNext();});
 {std::unique_lock lock(gate);signal.wait(lock,[&]{return entered;});}
 add([&]{edits.push_back(8);});bool single=FiberPool::jobs.empty();
 {std::lock_guard lock(gate);resume=true;}signal.notify_one();worker.join();
 check(single&&edits[6]==7&&edits[7]==8,"input during a running action waits for that action to complete");
 add([]{throw std::runtime_error("fixture");});add([&]{edits.push_back(99);});bool failed=false;
 try{FiberPool::RunNext();}catch(const std::runtime_error&){failed=true;}
 add([&]{edits.push_back(9);});FiberPool::RunNext();
 check(failed&&edits.back()==9&&edits.size()==9,"failed action discards stale edits and allows a new worker");
}
