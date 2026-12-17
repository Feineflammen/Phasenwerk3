#include "control.h"
#include "vault.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <set>
#include <string>
#include <vector>
using namespace live;
static Controller c;
static int events;
static std::vector<uint8_t> readAll(const char* file){
 std::ifstream f(file,std::ios::binary);
 assert(f);return std::vector<uint8_t>(std::istreambuf_iterator<char>(f),{});
}
int main(int argc,char** argv){
 assert(argc==4);
 const auto a=readAll(argv[1]),s=readAll(argv[2]);assert(a.size()==4104&&s.size()==163);
 vault::Store store(argv[3]);assert(store.init());
 assert(!vault::valid("..")&&!vault::valid("aa/b")&&!vault::valid("x\\y")&&!vault::valid("\t"));
 assert(!vault::valid(std::string(57,'x').c_str()));
 c.enqueue=[](const Event&){events++;};
 c.select(0);
 uint8_t bytes[fm::bankBytes];
 assert(c.importAt(a.data(),a.size(),31)==fm::Status::Ok&&c.slot==47);
 auto old=c.patch.v.name();auto bad=a;bad[12]^=1;
 assert(c.importAt(bad.data(),bad.size(),0)==fm::Status::Checksum&&c.patch.v.name()==old);
 assert(c.importAt(a.data(),a.size(),32)==fm::Status::Range&&c.slot==47);
 assert(c.dump(true,bytes)==a.size()&&!memcmp(bytes,a.data(),a.size()));
 assert(!store.get("../no",bytes));
 std::set<std::string> keys;
 for(int i=0;i<80;i++){
  std::string name="Bank "+std::to_string(i+1);
  assert(store.put(name.c_str(),a.data(),a.size(),false)==0);keys.insert(name);
  name="Fläche "+std::to_string(i+1);
  assert(store.put(name.c_str(),s.data(),s.size(),false)==0);keys.insert(name);
 }
 vault::Store reboot(argv[3]);assert(reboot.init());int count=0;
 assert(reboot.list([&](const char* name,size_t n){
   const auto &orig=n==4104?a:s;
   assert(keys.erase(name)&&reboot.get(name,bytes)==n&&!memcmp(bytes,orig.data(),n));
   assert(c.importAt(bytes,n,n==4104?16:0)==fm::Status::Ok);
   count++;return true;
 }));
 assert(count==160&&keys.empty());
 assert(store.put("Bank 1",a.data(),a.size(),false)==1);
 assert(store.put("Bank 1",s.data(),s.size(),true)==4);
 assert(store.put("Bank 1",a.data(),a.size(),true)==0);
 assert(store.erase("Bank 1")&&!store.erase("Bank 1"));
 assert(store.get("Bank 2",bytes)==4104);
 puts("80 banks + 80 single voices, reload, checksum, names, selection, overwrite, deletion passed");
}
