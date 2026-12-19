#pragma once
#include <stdint.h>
#include <string.h>

namespace display {
struct Name {
    char text[40]{};
    bool read(const uint8_t *bytes,size_t n) {
        size_t i=0;
        while(i<n && bytes[i] && bytes[i]!='\n' && bytes[i]!='\r'){
            if(bytes[i]<32 || bytes[i]>126 || i>=sizeof(text)-1) return false;
            text[i]=char(bytes[i]);
            i++;
        }
        while(i && text[i-1]==' ') --i;
        text[i]=0;
        return i>0;
    }
    bool eld(const uint8_t *p,size_t n) {
        if(!p || n<20 || (p[0]>>3)!=2) return false;
        const size_t length=p[4]&31, end=4+size_t(p[2])*4;
        return length<=16 && end<=n && end>=20+length && read(p+20,length);
    }
    bool edid(const uint8_t *p,size_t n) {
        const uint8_t magic[]={0,255,255,255,255,255,255,0};
        if(!p || n<128 || memcmp(p,magic,8)) return false;
        uint8_t sum=0;
        for(unsigned i=0;i<128;++i) sum+=p[i];
        if(sum) return false;
        for(unsigned i=54;i<=108;i+=18)
            if(!p[i] && !p[i+1] && !p[i+2] && p[i+3]==0xfc)
                return read(p+i+5,13);
        return false;
    }
};
inline int port(const char *uid) {
    constexpr char nv[]="NMXAudio:01:00.1/0.0.", amd[]="NMXAudio:10:00.1/0.0.";
    constexpr size_t n=sizeof(nv)-1;
    if(!uid) return -1;
    const int base=!strncmp(uid,nv,n)?0:!strncmp(uid,amd,n)?4:-1;
    if(base<0 || uid[n]<'0' || uid[n]>'3' || strcmp(uid+n+1,":out")) return -1;
    return base+uid[n]-'0';
}
struct Map {
    Name names[4]{};
    unsigned mask=0;
    bool uncertain=false;
    bool confirmedEmpty=false;
    void add(unsigned index, const Name &name) {
        if(index>=4 || (mask&(1U<<index))) {uncertain=true; return;}
        mask|=1U<<index;
        names[index]=name;
    }
    bool hide(int i,bool active) const {
        return i>=0 && i<8 && !active && !uncertain && (mask || confirmedEmpty) && !(mask&(1U<<i));
    }
    Name label(int i) const {
        Name label{};
        if(i<0 || i>=4 || uncertain || !names[i].text[0]) return label;
        label=names[i];
        for(int j=0;j<4;++j) if(i!=j && !strcmp(names[j].text,label.text)) {
            size_t n=strlen(label.text);
            if(n+4<sizeof(label.text)){
                label.text[n++]=' ';label.text[n++]='#';label.text[n++]=char('1'+i);label.text[n]=0;
            }
            break;
        }
        return label;
    }
};
}
