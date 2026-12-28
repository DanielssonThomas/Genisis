#pragma once
#include <string>
#include <string_view>

namespace Clearing::English {
struct Lines {
    std::string reason,speech,impression;
    bool fallback=false,rewritten=false;
};

// A conservative local screen for common switches in camp conversation.
// Preserve the original bytes, including names, contractions and typography.
inline bool readable(std::string_view text){
    constexpr std::string_view markers=
        " hola gracias adios amigo amiga necesito necesitamos quiero vamos tengo tienes estoy "
        " agua comida madera recoger buscar refugio ayuda ayudame aqui ahora pero porque para "
        " por esto muy tambien conmigo contigo estamos puedes bueno "
        " bonjour merci salut nous vous avec dans pour bois suis eau besoin allons chercher "
        " oui beaucoup voulez aider peux veux faire bien "
        " hallo danke bitte ich wir haben brauchen wasser holz und nicht sammeln "
        " ciao grazie buongiorno voglio sono obrigado ola preciso voce "
        " konnichiwa arigato nihao xiexie privet spasibo ";
    bool letters=false;
    std::string word;
    auto finish=[&]{
        if(word.empty()) return true;
        bool accepted=markers.find(" "+word+" ")==std::string_view::npos;
        word.clear();
        return accepted;
    };
    for(size_t i=0;i<text.size();++i){
        auto ch=static_cast<unsigned char>(text[i]);
        if((ch>='a' && ch<='z') || (ch>='A' && ch<='Z')){
            word+=char(ch>='a'?ch:ch+32);
            letters=true;
            continue;
        }
        if(!finish()) return false;
        if(ch<128){
            if(ch<32 || ch==127 || std::string_view("{}[]<>|\\`").find(char(ch))!=std::string_view::npos) return false;
            continue;
        }
        // Latin accents and ordinary English punctuation only. Exclude
        // controls, bidi overrides, replacement characters and broken UTF-8.
        if(ch>=0xC3 && ch<=0xC5 && i+1<text.size()){
            auto next=static_cast<unsigned char>(text[++i]);
            if(next<0x80 || next>0xBF || (ch==0xC3 && (next==0x97 || next==0xB7))) return false;
            continue;
        }
        if(ch==0xE2 && text.substr(i+1,1)=="\x80" && i+2<text.size()){
            auto mark=static_cast<unsigned char>(text[i+2]);
            if((mark>=0x90 && mark<=0x94) || (mark>=0x98 && mark<=0x9D) || mark==0xA6){
                i+=2;
                continue;
            }
        }
        return false;
    }
    return letters && finish();
}

// A missing provider price makes the combined charge unknown.
inline double combinedPrice(double first,double second){
    return first<0 || second<0?-1:first+second;
}

template<class Rewrite,class Clock>
Lines repair(Lines lines,bool speaking,Rewrite rewrite,double deadline,Clock now){
    bool thought=!readable(lines.reason);
    bool dialogue=speaking && !readable(lines.speech);
    bool impression=!lines.impression.empty() && (!readable(lines.impression) || lines.impression.size()<8);
    if(!speaking) lines.speech.clear();
    if(thought || dialogue || impression){
        Lines revision;
        if(now()<deadline){
            revision=rewrite();
            if(now()>=deadline) revision={};
        }
        if(thought) lines.reason=readable(revision.reason)?revision.reason:"I need to think this through.";
        if(dialogue){
            lines.fallback=!readable(revision.speech);
            lines.rewritten=!lines.fallback;
            lines.speech=lines.fallback?"Sorry, give me a moment.":revision.speech;
        }
        if(impression) lines.impression=readable(revision.impression) && revision.impression.size()>=8?revision.impression:"";
    }
    return lines;
}
}
