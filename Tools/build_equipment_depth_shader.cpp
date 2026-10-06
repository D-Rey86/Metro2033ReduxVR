// Offline, private replay variant; never replace the game's original shader.
#include "../ThirdParty/3Dmigoto/D3D_Shaders/stdafx.h"
#include <fstream>
#include <iterator>
#include <stdexcept>
int main(int argc,char**argv) {
    if(argc!=3)return 2;
    try {
        std::ifstream f(argv[1],std::ios::binary);
        std::vector<byte> code((std::istreambuf_iterator<char>(f)),{});
        if(!f||code.size()<32)throw std::runtime_error("Missing input");
        ID3DBlob* blob=nullptr;
        if(FAILED(D3DDisassemble(code.data(),code.size(),0,nullptr,&blob)))return 3;
        std::string text(static_cast<const char*>(blob->GetBufferPointer()),blob->GetBufferSize());blob->Release();
        auto replace=[&](const std::string& needle,const std::string& replacement){
            const auto p=text.find(needle);
            if(p==std::string::npos||text.find(needle,p+1)!=std::string::npos)
                throw std::runtime_error("Unexpected native shader; refusing patch");
            text.replace(p,needle.size(),replacement);
        };
        // CB13 is unused by this exact native shader. One additional MAD_SAT
        // unmaps foreground depths; world depths beyond that range become far.
        if(text.find("CB13[")!=std::string::npos||text.find("cb13[")!=std::string::npos)return 4;
        replace("dcl_constantbuffer CB12[2], immediateIndexed",
            "dcl_constantbuffer CB12[2], immediateIndexed\ndcl_constantbuffer CB13[1], immediateIndexed");
        replace("mad r1.w, cb2[1].x, r1.w, cb2[1].y",
            "mad_sat r1.w, r1.w, cb13[0].x, cb13[0].y\nmad r1.w, cb2[1].x, r1.w, cb2[1].y");
        std::vector<char> assembly(text.begin(),text.end());
        auto result=assembler(&assembly,code);
        std::ofstream out(argv[2],std::ios::binary);
        out.write(reinterpret_cast<const char*>(result.data()),result.size());
        if(!out)return 5;
        std::printf("Private depth shader: %zu bytes, one added instruction\n",result.size());
    }catch(const std::exception&e){std::fprintf(stderr,"%s\n",e.what());return 1;}
}
