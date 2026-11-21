#include "item_menu.h"
#include <iostream>
void cartridge_set_rumble(unsigned){}
struct Input:gambatte::InputGetter{unsigned value=0;unsigned operator()()override{return value;}};
void require(bool value,const char* message){if(!value)throw std::runtime_error(message);}
int wmain(int argc,wchar_t** argv)try{
    if(argc!=2)return 2;fs::path root=argv[1];
    struct Case{const char* rom;const char* fixture;unsigned roster,party,save,mirror,sum;bool color;};
    const Case cases[]={
        {"wizardrygaiden2.gb","gaiden2/play/core.bin",0x1095,0xd28,0x18,0xe5e,0xe1c,false},
        {"wizardrygaiden3.gb","gaiden3/battle/core.bin",0xba1,0x9ae,0xa,0xe52,0xe04,false},
        {"WIZA1.gbc","wiza1/advance/core.bin",0x10a,0x109,0x2b,0,0xbfe,true},
        {"wiza2.gbc","wiza2/play/core.bin",0x10a,0x109,0x2b,0,0xbfe,true},
        {"wiza3.gbc","wiza3/play/core.bin",0x10a,0x109,0x2b,0,0xbfe,true}
    };
    for(const auto& c:cases){
        std::cout<<c.rom<<std::endl;auto rom=read(root/".rom"/c.rom);Input input;auto core=loadCoreBytes(rom,&input);auto state=read(root/"build"/c.fixture);
        require(core->loadState(state.data(),state.size()),"fixture");SpellSupport spells;spells.attach(rom);ItemMenu menu;menu.attach(rom);
        require(menu.show(*core,spells),"party walking rejected");menu.open=false;
        std::array<gambatte::video_pixel_t,160*144> pixels{};std::array<gambatte::uint_least32_t,40000> sound{};
        for(unsigned f=0;f<188;f++){input.value=f<8?(c.color?4:2):0;unsigned samples=35112;core->runFor(pixels.data(),160,sound.data(),sound.size(),samples);}
        if(!menu.show(*core,spells)){auto r=static_cast<const unsigned char*>(core->rambank0_ptr());std::cerr<<"bank="<<unsigned(r[c.color?0x49:c.roster==0x1095?0xfbd:0xac7])<<" mode="<<unsigned(r[0xa11])<<" scene="<<unsigned(r[0xf1])<<"\n";throw std::runtime_error("camp rejected");}
        auto r=static_cast<unsigned char*>(core->rambank0_ptr());unsigned stride=c.color?110:128,party=c.color?0x103:c.party+1;
        unsigned first=r[party]&31,second=r[party+1]&31;auto a=r+c.roster+first*stride;auto b=r+c.roster+second*stride;
        unsigned ids=c.color?0x4a:0x1d,flags=c.color?0x42:0x1e,step=c.color?1:2,equip=c.color?128:2;
        auto count=[&](const unsigned char* rec){unsigned n=0;while(n<8&&rec[ids+n*step]!=255)++n;return n;};
        unsigned id=a[ids],next=a[ids+step],dest=count(b);require(dest<8&&(a[flags]&equip),"initial inventory");
        auto lines=menu.lines(*core);require(lines[3].text.find("未確認")==std::string::npos,"item name");
        menu.key(*core,spells,1);menu.key(*core,spells,1);require(!(a[flags]&equip),"native unequip");
        menu.key(*core,spells,1);menu.key(*core,spells,1);require(a[flags]&equip,"reequip validation");
        menu.key(*core,spells,1);menu.key(*core,spells,1);require(!(a[flags]&equip),"second unequip");
        menu.key(*core,spells,1);menu.key(*core,spells,128);menu.key(*core,spells,1);
        require(a[ids]==next&&b[ids+dest*step]==id&&!(b[flags+dest*step]&equip),"transfer format");
        std::array<unsigned char,128> before{},after{};std::copy(a,a+stride,before.begin());after=before;
        after[flags]=static_cast<unsigned char>(c.color?0x33:1);unsigned movedId=a[ids],destination=count(b);
        require(spells.replaceItemRecord(*core,first,before.data(),after.data()),"metadata seed");
        menu.tap(*core,spells,10,118);
        require(b[ids+destination*step]==movedId&&b[flags+destination*step]==after[flags],"bulk metadata preserved");
        auto save=static_cast<const unsigned char*>(core->savedata_ptr());
        if(c.color){unsigned sum=0;for(unsigned i=0;i<0xbfe;i++)sum+=save[i];require(save[0xbfe]==(sum&255)&&save[0xbff]==static_cast<unsigned char>(~sum),"GBC checksum");require(a[0x52]==count(a)&&b[0x52]==count(b),"GBC count");}
        else for(unsigned slot:{first,second}){auto saved=save+c.save+slot*128;unsigned sum=0;for(unsigned i=0;i<127;i++)sum+=saved[i]|(unsigned(saved[i+1])<<8);require(!std::memcmp(saved,saved+c.mirror,128),"mirror");require((sum&65535)==unsigned(save[c.sum+slot*2]|(save[c.sum+slot*2+1]<<8)),"Gaiden checksum");}
        menu.key(*core,spells,2);require(!menu.open,"close");std::cout<<"  camp / names / native equip / transfer / persistence OK\n";
        if(c.color){
            unsigned number=c.rom[4]=='1'?1:c.rom[4]=='2'?2:3;
            // WIZA1 is uppercase; the numeric byte remains the same.
            auto tavern=read(root/"build"/("w"+std::to_string(number)+"-tavern")/"core.bin");
            require(core->loadState(tavern.data(),tavern.size()),"tavern fixture");spells.resync(*core);
            auto press=[&](unsigned bits,unsigned wait=90){for(unsigned f=0;f<8+wait;f++){input.value=f<8?bits:0;unsigned samples=35112;core->runFor(pixels.data(),160,sound.data(),sound.size(),samples);}spells.resync(*core);};
            press(1);press(1);press(2);require(menu.show(*core,spells),"native tavern rejected");menu.open=false;
            press(2);press(128,20);press(128,20);press(1);require(menu.show(*core,spells),"native shop picker rejected");menu.open=false;
            press(1);require(menu.show(*core,spells),"native shop menu rejected");menu.open=false;
            std::cout<<"  native tavern / shop picker / shop menu OK\n";
        }
    }return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
