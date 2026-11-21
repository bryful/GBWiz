#include "wizardry_item_text.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
namespace fs=std::filesystem;
void require(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
std::vector<char> read(const fs::path& path){std::ifstream in(path,std::ios::binary);return {std::istreambuf_iterator<char>(in),{}};}
int wmain(int argc,wchar_t** argv)try{
    if(argc!=2)return 2;fs::path root=argv[1];
    for(auto game:{std::pair<const char*,unsigned>{"WIZA1.gbc",191},{"wiza2.gbc",192},{"wiza3.gbc",226}}){
        auto rom=read(root/".rom"/game.first);require(rom.size()>=0x42000,"ROM missing");
        for(unsigned id=0;id<game.second;id++)for(bool unknown:{false,true}){
            auto name=WizardryItemText::decode(rom,id,unknown);
            if(!WizardryItemText::raster(name)){std::cerr<<game.first<<" item="<<id<<" unidentified="<<unknown<<"\n";throw std::runtime_error("Japanese label not decoded");}
            require(name.size()>5&&name.size()<=5+32*16,"Label bounds");
            auto marked=WizardryItemText::marked(rom,name,true);require(marked.substr(21)==name.substr(5),"Equipment marker changed label");
        }
        // Native shop: LONG SWORD is 剣, SHORT SWORD is 短剣.
        // These begin with 00 03 and were previously mistaken for empty text.
        if(std::string(game.first)=="WIZA1.gbc"){
            auto sword=WizardryItemText::decode(rom,1,false),shortSword=WizardryItemText::decode(rom,2,false);
            require(sword.size()==21&&shortSword.size()==37&&shortSword.substr(21)==sword.substr(5),"Native kanji labels");
            require(WizardryItemText::row(sword,0,0)==0x20&&WizardryItemText::row(sword,0,1)==0x56,"Native 剣 glyph");
            require(WizardryItemText::decode(rom,1,true)!=sword,"Unidentified label leaked identified name");
        }
        std::cout<<game.first<<": "<<game.second*2<<" Japanese labels OK\n";
    }
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
