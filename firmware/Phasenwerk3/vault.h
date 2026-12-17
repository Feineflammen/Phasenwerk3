#pragma once
#include <dirent.h>
#include <sys/stat.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <unistd.h>
#include "sysex.h"

namespace vault {
// One validated SysEx dump per file. No in-memory array of bank names.
constexpr size_t nameBytes=56;
inline bool valid(const uint8_t* s,size_t n){
  if(!n||n>nameBytes||s[0]=='.'||s[0]==' '||s[n-1]==' ')return false;
  for(size_t i=0;i<n;++i)if(s[i]<32||s[i]==127||s[i]=='/'||s[i]=='\\')return false;
  return true;
}
inline bool valid(const char *s){return s&&valid((const uint8_t*)s,strlen(s));}
struct Store {
  const char* dir;
  explicit Store(const char* root):dir(root){}
  bool init(){
    struct stat st{};
    if(stat(dir,&st)==0)return S_ISDIR(st.st_mode);
    return mkdir(dir,0755)==0;
  }
  bool path(const char* name,char* out){
    if(!valid(name))return false;
    int n=snprintf(out,100,"%s/%s.syx",dir,name);
    return n>0&&n<100;
  }
  size_t get(const char* name,uint8_t* out){
    char file[100];if(!path(name,file))return 0;
    FILE* fp=fopen(file,"rb");if(!fp)return 0;
    size_t n=fread(out,1,fm::bankBytes,fp);
    bool ok=(n==fm::singleBytes||n==fm::bankBytes)&&fgetc(fp)==EOF&&!ferror(fp);
    fclose(fp);return ok?n:0;
  }
  // 0 stored, 1 occupied, 2 invalid, 3 write/space error, 4 wrong type.
  int put(const char* name,const uint8_t* data,size_t n,bool replace){
    char file[100],tmp[100];struct stat st{};
    if(!path(name,file)||(n!=fm::singleBytes&&n!=fm::bankBytes))return 2;
    if(stat(file,&st)==0){
      if(!replace)return 1;
      if(size_t(st.st_size)!=n||!S_ISREG(st.st_mode))return 4;
    }else if(errno!=ENOENT)return 3;
    snprintf(tmp,sizeof tmp,"%s/.pending",dir);
    FILE* fp=fopen(tmp,"wb");if(!fp)return 3;
    bool ok=fwrite(data,1,n,fp)==n&&fflush(fp)==0;
    if(fclose(fp))ok=false;
    // Verify the closed temporary file before committing by atomic rename.
    if(ok){
      fp=fopen(tmp,"rb");ok=fp!=nullptr;
      if(fp){
        uint8_t part[256];
        for(size_t i=0;i<n&&ok;){
          size_t take=n-i>sizeof part?sizeof part:n-i;
          ok=fread(part,1,take,fp)==take&&memcmp(data+i,part,take)==0;
          i+=take;
        }
        ok=ok&&fgetc(fp)==EOF&&!ferror(fp);fclose(fp);
      }
    }
    if(ok&&::rename(tmp,file)==0)return 0;
    unlink(tmp);return 3;
  }
  bool erase(const char* name){
    char file[100];return path(name,file)&&unlink(file)==0;
  }
  template<class Emit> bool list(Emit emit){
    DIR* d=opendir(dir);if(!d)return false;
    bool ok=true;
    while(auto *entry=readdir(d)){
      size_t len=strlen(entry->d_name);
      if(len<=4||len>nameBytes+4||strcmp(entry->d_name+len-4,".syx"))continue;
      char name[nameBytes+1]={};memcpy(name,entry->d_name,len-4);
      char file[100];struct stat st{};
      if(!path(name,file)||stat(file,&st)||!S_ISREG(st.st_mode))continue;
      if(!emit(name,size_t(st.st_size))){ok=false;break;}
    }
    closedir(d);return ok;
  }
};
}
