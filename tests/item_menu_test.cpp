#include "item_menu.h"
#include <iostream>
void cartridge_set_rumble(unsigned){}
struct Input:gambatte::InputGetter{unsigned operator()()override{return 0;}};
void require(bool ok,const char* text){if(!ok)throw std::runtime_error(text);}
int wmain(int argc,wchar_t** argv)try{
    if(argc!=3)return 2;auto rom=read(argv[1]);Input input;auto core=loadCoreBytes(rom,&input);auto state=read(argv[2]);require(core->loadState(state.data(),state.size()),"fixture");
    SpellSupport spells;spells.attach(rom);ItemMenu menu;menu.attach(rom);require(menu.show(*core,spells),"camp rejected");
    auto lines=menu.lines(*core);require(lines.size()>=6&&lines[3].text.find(u8"ほ\u3099う")!=std::string::npos,"native item name");
    require(lines[4].text.find(u8"ー")!=std::string::npos,"long vowel glyph");
    auto r=static_cast<unsigned char*>(core->rambank0_ptr());unsigned first=r[0x950]&31,second=r[0x951]&31;auto a=r+0x1186+first*128;auto b=r+0x1186+second*128;
    unsigned weapon=a[29],armor=a[31],otherArmor=b[31];require(a[30]==2,"equipped fixture");unsigned oldAc=a[0x51];
    menu.key(*core,spells,1);menu.key(*core,spells,1);require(a[30]==0,"unequip");
    menu.key(*core,spells,1);menu.key(*core,spells,128);menu.key(*core,spells,1);require(a[29]==armor&&b[33]==weapon&&b[34]==0,"move pair");
    menu.key(*core,spells,16);menu.key(*core,spells,128);menu.key(*core,spells,128);menu.key(*core,spells,1);menu.key(*core,spells,128);menu.key(*core,spells,128);menu.key(*core,spells,128);menu.key(*core,spells,1);
    require(b[31]==weapon&&b[33]==otherArmor&&b[34]==2,"reorder with flags");
    menu.key(*core,spells,1);menu.key(*core,spells,1);require(b[32]==2&&b[30]==0,"equip replaces same category");
    menu.key(*core,spells,1);menu.key(*core,spells,128);menu.key(*core,spells,128);menu.key(*core,spells,1);menu.key(*core,spells,1);require(b[31]==weapon,"delete default no");
    auto saved=static_cast<const unsigned char*>(core->savedata_ptr());for(unsigned slot:{first,second}){
        auto rec=saved+0x17+slot*128;require(!std::memcmp(rec,rec+0xe4a,128),"mirror");unsigned sum=0;for(unsigned i=0;i<127;i++)sum+=rec[i]|(unsigned(rec[i+1])<<8);require((sum&65535)==unsigned(saved[0xe07+slot*2]|(saved[0xe08+slot*2]<<8)),"checksum");
    }
    menu.key(*core,spells,2);require(!menu.open,"cancel closes");
    require(core->loadState(state.data(),state.size()),"restore");spells.resync(*core);
    auto seed=[&](unsigned member,std::initializer_list<std::pair<unsigned,unsigned>> items){
        unsigned slot=r[0x950+member]&31;auto live=r+0x1186+slot*128;std::array<unsigned char,128> before{},after{};
        std::copy(live,live+128,before.begin());after=before;for(unsigned i=0;i<8;i++){after[29+i*2]=255;after[30+i*2]=0;}
        unsigned n=0;for(auto item:items){after[29+n*2]=static_cast<unsigned char>(item.first);after[30+n*2]=static_cast<unsigned char>(item.second);++n;}
        require(spells.replaceItemRecord(*core,slot,before.data(),after.data()),"seed");
    };
    for(unsigned i=0;i<r[0x94f];i++)seed(i,{});
    seed(1,{{33,1}});seed(2,{{33,5},{33,1}});
    require(menu.show(*core,spells),"bulk open");menu.tap(*core,spells,10,105);
    require(a[29]==33&&a[30]==1&&a[31]==33&&a[32]==1&&a[33]==255&&b[29]==255,"collect unidentified");
    unsigned third=r[0x952]&31;require(r[0x1186+third*128+30]==5,"cursed preserved");
    menu.tap(*core,spells,10,118);require(a[29]==255&&b[29]==33&&b[30]==1&&b[31]==33&&b[32]==1,"bulk transfer flags");
    menu.tap(*core,spells,85,18);menu.tap(*core,spells,35,65);menu.tap(*core,spells,30,70);
    require(b[29]==33&&b[31]==255,"confirmed deletion");
    auto bank=r[0x10ae];r[0x10ae]=4;require(menu.show(*core,spells),"party blocked by old bank allowlist");r[0x10ae]=bank;menu.open=false;
    auto mode=r[0x588];r[0x588]=0x14;require(!menu.show(*core,spells),"battle context accepted");r[0x588]=mode;
    auto party=r[0x94f];r[0x94f]=0;require(!menu.show(*core,spells),"empty party accepted");r[0x94f]=party;
    std::cout<<"items: native equip, transfer, reorder, delete cancellation, mirror/checksum OK; AC "<<oldAc<<"\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
